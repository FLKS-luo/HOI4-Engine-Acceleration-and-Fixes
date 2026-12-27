#pragma once
#include "supply_balance.h"
#include "heaf_core.h"
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <memory>
#include <new>
#ifdef HEAF_DELIVERY_REUSE
#include <chrono>
#endif

// Delivery tables are owned by the hourly supply sweep. No pointer or
// computed result is reused across sweeps, countries or saved games.
namespace hoi4_accel::delivery {
using Byte = unsigned char;
using U64 = uint64_t;
using I64 = int64_t;
using Add = void(__fastcall*)(Byte*, int*, int, U64, U64, U64);
using Sweep = void(__fastcall*)(Byte*);
struct Request { Byte* table; U64 supply, cost, extra; int key; unsigned reserved; };
struct Record { int key; unsigned slot; Byte* owner; U64 supply, cost, extra; int id, tag; };
static_assert(sizeof(Request)==40 && offsetof(Request,key)==32);
static_assert(sizeof(Record)==48 && offsetof(Record,owner)==8 && offsetof(Record,tag)==44);
constexpr int maxRows = 1048576, maxTables = 8192;
inline thread_local unsigned updateDepth{};
inline thread_local bool busy{};
inline Sweep fallback{};
inline Add nativeAdd{};
inline bool installed{};
inline std::atomic<U64> accepted{}, residual{}, declined{}, checks{}, failures{};

template<class T> T read(const Byte* src) noexcept {
    T v;
    std::memcpy(&v,src,sizeof v);
    return v;
}
template<class T> void store(Byte* dst,T value) noexcept { std::memcpy(dst,&value,sizeof value); }
inline void assign(Record& dst, const Record& src) noexcept {
    // Slot-local padding must not move with a key.
    dst.key=src.key;
    std::memcpy(&dst.owner,&src.owner,40);
}
struct Range { uintptr_t lo, hi; };
struct Table {
    Byte* address;
    Record* data;
    I64 limit, after;
    int used, room, start, size, prefix;
    bool skip;
};
struct Index { int key, input; };
#ifdef HEAF_DELIVERY_REUSE
inline std::atomic<U64> sweepUs{},batchUs{},reusedRows{};
struct Meter {
    using Clock=std::chrono::steady_clock;
    std::atomic<U64>& sum;
    Clock::time_point start=Clock::now();
    ~Meter() {
        sum.fetch_add(std::chrono::duration_cast<std::chrono::microseconds>(
            Clock::now()-start).count(),std::memory_order_relaxed);
    }
};
#endif
// Scratch holds integer indices only. Every plan owns its buffers while
// active; nested calls cannot borrow live storage. Never cache world pointers.
template<class T> struct Buffer {
    std::unique_ptr<T[]> data;
    int capacity{};
    bool fit(int n) noexcept {
        if(n<=capacity) return true;
        const int next=std::min(maxRows, std::max(n,capacity+capacity/2));
        data.reset(new(std::nothrow) T[next]);
        capacity=data ? next : 0;
        return capacity!=0;
    }
    T* get() const noexcept {return data.get();}
    T& operator[](int i) const noexcept {return data[i];}
};
struct Scratch {
    Buffer<uint16_t> group;
    Buffer<Index> keys,temp;
};
struct Plan : Scratch {
    uint16_t buckets[2*maxTables];
    Table tables[maxTables];
    Range ranges[2*maxTables+1];
    int count, spans, selected;
    bool span(const void* p,size_t bytes) noexcept {
        if (!bytes) return true;
        const auto addr=reinterpret_cast<uintptr_t>(p);
        if (!p || bytes>UINTPTR_MAX-addr) return false;
        ranges[spans++]={addr,addr+bytes};
        return true;
    }
    int find(Byte* ptr) noexcept {
        auto h=unsigned((uintptr_t(ptr)>>4)*0xd6e8feb86659fd93ULL>>50);
        while (buckets[h]) {
            int id=buckets[h]-1;
            if (tables[id].address==ptr) return id;
            h=(h+1)%(2*maxTables);
        }
        if (count>=maxTables || !span(ptr,0x60)) return -1;
        auto* rows=read<Record*>(ptr+0x50);
        const int allocated=read<int>(ptr+0x58), used=read<int>(ptr+0x5c);
        if (used<0 || allocated<used || allocated>maxRows ||
            !span(rows,sizeof(Record)*allocated)) return -1;
        tables[count]={ptr,rows,read<I64>(ptr+0x28),read<I64>(ptr+0x40),
                       used,allocated-used,0,0,0,false};
        buckets[h]=uint16_t(count+1);
        return count++;
    }
    bool eligible(Table& t) noexcept {
        // Stable partitioning by destination exposes one or two sorted runs.
        Index* a=keys.get()+t.start;
        int split=0;
        bool reordered=false;
        for (int i=1;i<t.size;++i) {
            if (a[i-1].key>=a[i].key) {
                if (a[i-1].key==a[i].key) return false;
                reordered=true;
                if (split) {
                    // More than two runs: sort compact indices, not live records.
                    // Equal keys are still rejected before the first write.
                    std::sort(a,a+t.size,[](Index x,Index y){return x.key<y.key;});
                    split=0;
                    break;
                }
                split=i;
            }
        }
        if (split) {
            std::merge(a,a+split,a+split,a+t.size,temp.get(),
                       [](Index x,Index y){return x.key<y.key;});
            std::memcpy(a,temp.get(),t.size*sizeof(Index));
        }
        // A single run was already checked for strict increase. Recheck
        // adjacent keys after sorting or merging runs, including the tail.
        if (reordered) for (int i=1;i<t.size;++i) if (a[i-1].key==a[i].key) return false;
        // Check the live order as the collision scan advances. The pair
        // ending at j has already been checked on entry to each iteration.
        int j=0;
        for (int i=0;i<t.size;++i) {
            while (j<t.used && t.data[j].key<a[i].key) {
                ++j;
                if (j<t.used && t.data[j-1].key>=t.data[j].key) return false;
            }
            if (j==t.used) { t.prefix=i; break; }
            if (t.data[j].key==a[i].key) return false;
        }
        // A last input below the live maximum leaves an unchecked tail.
        for (++j;j<t.used;++j) if (t.data[j-1].key>=t.data[j].key) return false;
        return true;
    }
    bool prepare(const Request* items,int n) noexcept {
        if (!items || n<1 || n>maxRows) return false;
        count=spans=selected=0;
        if (!span(items,sizeof(Request)*n)) return false;
        std::memset(buckets,0,sizeof buckets);
#ifdef HEAF_DELIVERY_REUSE
        if (group.capacity>=n && keys.capacity>=n) reusedRows.fetch_add(n,std::memory_order_relaxed);
#endif
        if (!group.fit(n) || !keys.fit(n)) return false;
        int largest=0;
        for (int i=0;i<n;++i) {
            const auto& r=items[i];
            int id=find(r.table);
            if (id<0) return false;
            group[i]=uint16_t(id);
            auto& t=tables[id];
            largest=std::max(largest,++t.size);
            if (t.skip || t.size>t.room || t.after<0 || t.after>t.limit ||
                r.cost>U64(t.limit-t.after)) { t.skip=true; continue; }
            t.after+=I64(r.cost);
            if (t.after>INT64_MAX/100000) t.skip=true;
        }
        std::sort(ranges,ranges+spans,[](Range a,Range b){return a.lo<b.lo;});
        for (int j=1;j<spans;++j) if (ranges[j-1].hi>ranges[j].lo) return false;
        if (!temp.fit(largest)) return false;
        int offset=0;
        for (int i=0;i<count;++i) {
            tables[i].start=offset;
            offset+=tables[i].size;
        }
        // Grow each filled prefix in request order. Eligibility trims
        // it to the part that must be interleaved with existing records.
        for (int i=0;i<n;++i) {
            Table& t=tables[group[i]];
            keys[t.start+t.prefix++]={items[i].key,i};
        }
        for (int i=0;i<count;++i) {
            Table& t=tables[i];
            if (!t.skip && eligible(t)) selected+=t.size;
            else t.skip=true;
        }
        return selected>0;
    }
    void merge(const Table& t,const Request* items,int tag,Record* rows) const noexcept {
        // Keys above the last live record have known final
        // offsets. Stream that suffix forward, then merge the prefix
        // backwards below it. The two writes never overlap.
        const Index* a=keys.get()+t.start;
        for (int i=t.prefix;i<t.size;++i) {
            const Request& r=items[a[i].input];
            assign(rows[t.used+i],Record{a[i].key,0,t.address,r.supply,r.cost,r.extra,a[i].key,tag});
        }
        int old=t.used, add=t.prefix, dst=old+add;
        while (add) {
            const Index& last=keys[t.start+add-1];
            if (old && rows[old-1].key>last.key) {
                assign(rows[--dst],rows[--old]);
            } else {
                const Request& r=items[last.input];
                assign(rows[--dst],Record{r.key,0,t.address,r.supply,r.cost,r.extra,r.key,tag});
                --add;
            }
        }
    }
    static I64 ratio(const Table& t) noexcept {
        return t.limit==0 ? 100000 : t.after*100000/t.limit;
    }
    int publishRange(const Request* items,int tag,int start,int end) const noexcept {
        int written=0;
        for (int i=start;i<end;++i) {
            const Table& t=tables[i];
            if (t.skip) continue;
            merge(t,items,tag,t.data);
            written+=t.size;
            store(t.address+0x40,t.after);
            store(t.address+0x30,ratio(t));
            store(t.address+0x5c,t.used+t.size);
        }
        return written;
    }
    // prepare() proved full extents disjoint before any write. Workers own
    // whole tables. Only the calling thread can invoke a native callback.
    struct Batch {
        const Plan* plan;
        const Request* items;
        int tag;
        std::atomic<int> cursor{},helped{};
        int run() noexcept {
            int total=0;
            for(;;){
                int start=cursor.fetch_add(16,std::memory_order_relaxed);
                if(start>=plan->count)return total;
                total+=plan->publishRange(items,tag,start,(std::min)(start+16,plan->count));
            }
        }
        static void CALLBACK work(PTP_CALLBACK_INSTANCE,void* self,PTP_WORK) noexcept {
            auto& batch=*static_cast<Batch*>(self);
            batch.helped+=batch.run();
        }
    };
    void publish(const Request* items,int tag) const noexcept {
        if(count>=256 && selected>=65536 && updateDepth==1 && heaf::tickDepth==1 &&
           heaf::balance::sweeping==1 && !failures.load()){
            Batch batch{this,items,tag};
            if(auto work=CreateThreadpoolWork(&Batch::work,&batch,nullptr)){
                for(int i=0;i<3;++i)SubmitThreadpoolWork(work);
                int mine=batch.run();
                WaitForThreadpoolWorkCallbacks(work,TRUE);
                CloseThreadpoolWork(work);
                ++heaf::balance::totals.batches;
                heaf::balance::totals.rows+=batch.helped.load();
                if(mine+batch.helped.load()!=selected)++failures;
                return;
            }
        }
        publishRange(items,tag,0,count);
    }
    // Compare a bounded sample with the real sweep. The engine is the
    // only writer on these calls, including the mismatch case.
    bool observe(const Request* items,int tag,Byte* country,Sweep native) const {
        for (int i=0;i<count;++i) {
            const Table& t=tables[i];
            int size=t.used+t.size;
            if (t.skip || size>4096) continue;
            std::unique_ptr<Record[]> expected(new(std::nothrow) Record[size]);
            if (!expected) break;
            std::memcpy(expected.get(),t.data,sizeof(Record)*size);
            merge(t,items,tag,expected.get());
            native(country);
            bool ok=read<Record*>(t.address+0x50)==t.data && read<int>(t.address+0x5c)==size &&
                    read<I64>(t.address+0x40)==t.after && read<I64>(t.address+0x30)==ratio(t) &&
                    !std::memcmp(t.data,expected.get(),sizeof(Record)*size);
            checks.fetch_add(1,std::memory_order_relaxed);
            if (!ok) failures.fetch_add(1,std::memory_order_relaxed);
            return ok;
        }
        native(country);
        return true;
    }
    void deliver(const Request* items,int n,int tag,Add add) const {
        publish(items,tag);
        if (selected!=n) for (int i=0;i<n;++i) {
            if (!tables[group[i]].skip) continue;
            const Request& r=items[i];
            add(r.table,&tag,r.key,r.supply,r.cost,r.extra);
        }
    }
};
inline void __fastcall settle(Byte* country) {
    heaf::balance::publish();
    if (!heaf::tickDepth || !updateDepth || busy || !country || !nativeAdd ||
        failures.load(std::memory_order_relaxed)) return fallback(country);
    auto* owner=read<Byte*>(country+0x78);
    auto* input=read<Byte*>(country+0x80);
    if (!owner || !input) return fallback(country);
    const int n=read<int>(input+0x10c);
    if (n<256 || n>maxRows) return fallback(country);
    const auto* items=read<Request*>(input+0x100);
    std::unique_ptr<Plan> plan(new(std::nothrow) Plan);
    if (!plan) return fallback(country);
#ifdef HEAF_DELIVERY_REUSE
    Meter timer{batchUs};
    static thread_local Scratch cache;
    struct Lease {
        Scratch& buffers;
        explicit Lease(Scratch& b) noexcept : buffers(b) {std::swap(buffers,cache);}
        ~Lease(){std::swap(buffers,cache);}
    } lease(*plan);
#endif
    if (!plan->prepare(items,n) || plan->selected<n/4) {
        declined.fetch_add(1,std::memory_order_relaxed);
        return fallback(country);
    }
    const int tag=read<int>(owner+8);
    struct Guard { Guard(){busy=true;} ~Guard(){busy=false;} } guard;
    static std::atomic<U64> samples{};
    if (checks.load(std::memory_order_relaxed)<16 || (samples.fetch_add(1,std::memory_order_relaxed)%heaf::Policy::deliveryPeriod)==0) {
        plan->observe(items,tag,country,fallback);
        return;
    }
    plan->deliver(items,n,tag,nativeAdd);
    accepted.fetch_add(plan->selected,std::memory_order_relaxed);
    residual.fetch_add(n-plan->selected,std::memory_order_relaxed);
}
// Exact-build compatibility contracts. Decline if another plugin changed a dependency.
inline bool matches(const Byte* image,size_t size) noexcept {
    if (!image || size!=0x38b5000u) return false;
    auto intact=[&](unsigned start,unsigned bytes,unsigned expected) {
        unsigned rem=~0u;
        for (unsigned i=0;i<bytes;++i) {
            rem^=image[start+i];
            for (int b=0;b<8;++b) rem=(rem>>1)^((rem&1)?0xedb88320u:0u);
        }
        return ~rem==expected;
    };
    return intact(0x12bef60,123,0xf2deb5f5u) && intact(0x1aa5e60,697,0x46689cd9u)
        && intact(0x1aa56a0,1984,0xfbb85183u);
}
} // namespace hoi4_accel::delivery
