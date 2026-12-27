#pragma once
#include "heaf_core.h"
#include <memory>
#include <new>
#include <tuple>
#include <immintrin.h>
#include <intrin.h>

// A search is private until every row, predecessor and motor change fits.
// No pointers to host objects survive the invocation.
namespace heaf::radius {
using B=uint8_t;using P=B*;using I=int64_t;using Wide=uint64_t;using Key=uint32_t;
struct Candidate {
    I remaining;
    int province,from;
    I stride;
    Wide depth;
    bool beats(const Candidate& x) const noexcept {
        return std::tie(remaining,stride,province,from)>std::tie(x.remaining,x.stride,x.province,x.from);
    }
};
static_assert(sizeof(Candidate)==32);
inline void repair(Candidate* a,int n) noexcept {
    const Candidate root=a[0];
    int i=0;
    while(2*i+1<n){
        int k=2*i+1;
        if(k+1<n && !a[k].beats(a[k+1]))++k;
        if(root.beats(a[k]))break;
        a[i]=a[k];i=k;
    }
    a[i]=root;
}
struct Heap {Candidate* a;int capacity,n;};
using Repair=void(__fastcall*)(P,int);
inline Repair originalRepair{};
inline void __fastcall update(P obj,int pos) {
    if(pos || !obj || !workerDepth || stats.queueFaults.load() || !currentTick.load())return originalRepair(obj,pos);
    Heap q=read<Heap>(obj);
    if(!q.a || uintptr_t(q.a)%8 || q.n<2 || q.n>2048 || q.n>q.capacity)return originalRepair(obj,pos);
    static thread_local unsigned attempts{};
    if(++attempts>128 && attempts%Policy::frontierPeriod){
        repair(q.a,q.n);++workerPops;return;
    }
    static thread_local Candidate copy[2048];
    const size_t len=q.n*sizeof(Candidate);
    std::memcpy(copy,q.a,len);
    repair(copy,q.n);
    originalRepair(obj,pos);
    ++stats.queueChecks;
    if(std::memcmp(&q,obj,sizeof q) || std::memcmp(copy,q.a,len))++stats.queueFaults;
}
struct Output {int id,parent;I value;};
struct Motor {Key key;B level,pad[3];};
struct Change {B index,level;};
static_assert(sizeof(Output)==16 && sizeof(Motor)==8);
inline I product(I x,I y) noexcept {return I(Wide(x)*Wide(y))/100000;}
inline I charge(I base,I discount,I share) noexcept {
    if(base<=0)return base;
    I diff=I(Wide(product(base,discount))-Wide(base));
    return I(Wide(base)+Wide(product(diff,share)));
}
#ifdef HEAF_COMPACT_RADIUS
// Private queue only. Standalone operations use the full four-field order.
// Within expand(), all accepted strides fit int32 and consecutive depths
// differ by the same growth (two int32 values cannot differ by a wrapped
// int64 increment). Thus 256 + depth * sign(growth) exactly orders stride,
// including zero growth. A second enqueue for one province strictly improves
// remaining, so the predecessor can never break a tie in this queue.
struct Compact {
    Wide cost;
    Key data,level;
    template<bool ranked> static Compact pack(Candidate v,int direction) noexcept {
        const Wide high=Wide(v.remaining)<<32;
        if constexpr(ranked){
            const Key rank=Key(256+int(v.depth)*direction);
            return {high|(Wide(rank)<<16)|Key(v.province),Key(v.stride),(Key(v.from)<<16)|Key(v.depth)};
        }
        else return {high|(Key(v.stride)^0x80000000u),(Key(v.province)<<16)|Key(v.from),Key(v.depth)};
    }
    template<bool ranked> bool beats(Compact b) const noexcept {
        if constexpr(ranked)return cost>b.cost;
        else return (cost>b.cost) | ((cost==b.cost) & (data>b.data));
    }
    template<bool ranked> Candidate unpack() const noexcept {
        if constexpr(ranked)return {I(cost>>32),int(cost&65535),int(level>>16),I(int32_t(data)),level&65535u};
        else return {I(cost>>32),int(data>>16),int(data&65535),I(int32_t(Key(cost)^0x80000000u)),level};
    }
};
static_assert(sizeof(Compact)==16);
#endif
struct Search {
    Key status[65536]{},generation{};
    I peak[65536],falloff[256];
#ifdef HEAF_COMPACT_RADIUS
    Compact pending[4096];
#else
    Candidate pending[4096];
#endif
    Output output[8192];
    unsigned short stop[8192];
    Motor motors[64];
    Change edits[8192];
    int n,changes,keys,limit,size,levels;
    void clear(int capacity) noexcept {
        if((generation+=4)==0){std::memset(status,0,sizeof status);generation=4;}
        n=changes=keys=size=levels=0;limit=(std::min)(64,capacity);
    }
    bool raise(Key key,B level) noexcept {
        int at=0;while(at<keys && motors[at].key!=key)++at;
        if(at==keys){
            if(keys>=limit)return false;
            motors[keys++]={key,level,{}};
        }else if(level<=motors[at].level)return true;
        else motors[at].level=level;
        if(changes==8192)return false;
        edits[changes++]={B(at),level};
        return true;
    }
    bool offer(Candidate value) noexcept {return push<false>(value,0);}
    Candidate take() noexcept {return pop<false>();}
private:
#ifdef HEAF_COMPACT_RADIUS
    template<bool ranked> bool push(Candidate value,int direction) noexcept {
        if(size==4096 || Wide(value.remaining)>UINT32_MAX || value.stride<INT32_MIN || value.stride>INT32_MAX)return false;
        // Map::valid bounds both ids to 0..65535, expand bounds depth to
        // 255 before enqueue. Unrepresentable costs abort before publication.
        const Compact v=Compact::pack<ranked>(value,direction);
        int k=size++;
        while(k && !pending[(k-1)/2].beats<ranked>(v)){
            pending[k]=pending[(k-1)/2];k=(k-1)/2;
        }
        pending[k]=v;return true;
    }
    template<bool ranked> Candidate pop() noexcept {
        const Candidate best=pending[0].unpack<ranked>();
        const Compact v=pending[--size];
        // A missing right child occupies the vacated slot. Valid ranks
        // are 1..511, so even an initial remaining of zero beats this key.
        if constexpr(ranked)pending[size].cost=0;
        int i=0;
        // Sink the hole to a leaf first and move back only on strict
        // overshoot. This reproduces repair's right-child tie preference.
        while(2*i+1<size){
            int k=2*i+1;
            if constexpr(ranked) k+=int(pending[k].cost<pending[k+1].cost);
            else if(k+1<size) k+=int(!pending[k].beats<false>(pending[k+1]));
            pending[i]=pending[k];i=k;
        }
        while(i && v.beats<ranked>(pending[(i-1)/2])){
            pending[i]=pending[(i-1)/2];i=(i-1)/2;
        }
        pending[i]=v;
        return best;
    }
#else
    template<bool> bool push(Candidate v,int) noexcept {
        if(size==4096)return false;
        int k=size++;
        while(k && !pending[(k-1)/2].beats(v)){
            pending[k]=pending[(k-1)/2];k=(k-1)/2;
        }
        pending[k]=v;return true;
    }
    template<bool> Candidate pop() noexcept {
        Candidate best=pending[0];
        if(--size){pending[0]=pending[size];repair(pending,size);}
        return best;
    }
#endif
public:
    template<class Graph> bool expand(Graph& g,int start,I initial,I stride,I growth) noexcept {
        if(!g.valid(start) || !g.permit(start))return false;
        const int direction=(growth>0)-(growth<0);
        if(!push<true>({initial,start,start,stride,1},direction))return false;
        const Key closed=generation,open=generation+1,blocked=generation+2;
        while(size){
            Candidate v=pop<true>();
            int id=v.province;
            if(status[id]==closed)continue;
            if(n==8192 || !g.gather(id,*this) || v.depth>254 || v.depth>Wide(levels+1))return false;
            status[id]=closed;
            output[n]={id,v.from,v.remaining};
            stop[n++]=static_cast<unsigned short>(changes);
            if(v.depth>Wide(levels)){
                ++levels;
                if(!g.factor(levels,falloff[levels]))return false;
            }
            const auto links=g.links(id);
            if(!links.ok)return false;
            if(!links.count)continue;
            I raw=product(I(100000ull+Wide(product(falloff[v.depth],links.scale))),v.stride);
            I prices[]={charge(raw,g.discount,links.share),charge(I(Wide(raw)+Wide(g.extra)),g.discount,links.share)};
            for(int j=0;j<links.count;++j){
                const auto e=links.get(j);
                if(!g.valid(e.to))return false;
                Key& s=status[e.to];
                if(s==closed || s==blocked)continue;
                if(s!=open && !g.permit(e.to)){s=blocked;continue;}
                I value=I(Wide(v.remaining)-Wide(prices[e.surcharge]));
                if(s==open && peak[e.to]>=value)continue;
                s=open;peak[e.to]=value;
                if(value>0 && !push<true>({value,e.to,id,I(Wide(v.stride)+Wide(growth)),v.depth+1},direction))return false;
            }
        }
        return n>0;
    }
};
struct Replay {
    const Search& plan;
    int row{},cursor{},count{};
    Motor snapshot[64]{};
    bool mismatch{};
    bool compare(const B* rowData,const Motor* actual,int used) noexcept {
        if(!rowData || row>=plan.n || std::memcmp(rowData,plan.output+row,sizeof(Output)))return false;
        while(cursor<plan.stop[row]){
            Change e=plan.edits[cursor++];
            if(e.index==count){snapshot[count].key=plan.motors[count].key;++count;}
            snapshot[e.index].level=e.level;
        }
        if(count!=used || (count && !actual))return false;
        for(int i=0;i<count;++i)
            if(actual[i].key!=snapshot[i].key || actual[i].level!=snapshot[i].level)return false;
        ++row;return true;
    }
};
struct Lane {Count tests{},rows{},fast{},declines{},errors{},calls{};};
inline Lane lanes[5];
inline void report(FILE* f) {
    for(int i=0;i<5;++i){
        auto& l=lanes[i];
        fprintf(f,"Radius%d: calls=%llu fast=%llu native=%llu checks=%llu rows=%llu errors=%llu\n",
            i,l.calls.load(),l.fast.load(),l.declines.load(),l.tests.load(),l.rows.load(),l.errors.load());
    }
}
inline constexpr unsigned offsets[]={0x129fbc0,0x12a0930,0x12a16a0,0x129e0e0,0x129ee50};
inline bool compatible(uintptr_t base) noexcept {
    constexpr unsigned sites[]={0x12b6a7a,0x12b7e22,0x12b8373,0x12b57ca,0x12b5297};
    constexpr Key expected[]={0x857f1340,0xe1b79671,0xb5b022d6,0xacf1ed6b,0x1ca498e4};
    if(!base)return false;
    for(int i=0;i<5;++i){
        P call=P(base+sites[i]);
        if(*call!=0xe8 || sites[i]+5+read<Key>(call,1)!=offsets[i] ||
           !checkBody(base,offsets[i],0xd68,expected[i]))return false;
    }
    return true;
}
// Skip groups only when none of their keys match. Resolve the first
// matching row in normal order, including ties and the final short tail.
inline bool vectorCapable() noexcept {
    int cpu[4];__cpuid(cpu,0);
    if(cpu[0]<7)return false;
    __cpuidex(cpu,1,0);
    if((cpu[2]&0x18000000)!=0x18000000 || (_xgetbv(0)&6)!=6)return false;
    __cpuidex(cpu,7,0);return (cpu[1]&32)!=0;
}
inline const B* skipFour(const B* p,const B* end,Key both) noexcept {
    auto key=_mm_set1_epi32(both);
    for(;end-p>=64;p+=64){
        auto block=_mm_setr_epi32(read<int>(p),read<int>(p,16),read<int>(p,32),read<int>(p,48));
        if(_mm_movemask_epi8(_mm_cmpeq_epi32(block,key)))break;
    }
    return p;
}
#pragma warning(push)
#pragma warning(disable:4752)
__declspec(noinline) inline const B* skipEight(const B* p,const B* end,Key both) noexcept {
    auto key=_mm256_set1_epi32(both);
    for(;end-p>=128;p+=128){
        // Unpack per 128-bit half. The eight keys are intentionally
        // interleaved: only presence is needed, not the vector index.
        auto x=_mm256_unpacklo_epi32(_mm256_loadu_si256(reinterpret_cast<const __m256i*>(p)),
                                     _mm256_loadu_si256(reinterpret_cast<const __m256i*>(p+32)));
        auto y=_mm256_unpacklo_epi32(_mm256_loadu_si256(reinterpret_cast<const __m256i*>(p+64)),
                                     _mm256_loadu_si256(reinterpret_cast<const __m256i*>(p+96)));
        auto keys=_mm256_unpacklo_epi64(x,y);
        if(_mm256_movemask_epi8(_mm256_cmpeq_epi32(keys,key)))break;
    }
    _mm256_zeroupper();
    return p;
}
#pragma warning(pop)
inline const B* __fastcall find(Key first,const B* begin,const B* end,Key second) noexcept {
    if((first|second)>65535)return nullptr;
    const Key both=first|(second<<16);
    if(end-begin>=2048){
        static const bool wide=vectorCapable();
        begin=wide?skipEight(begin,end,both):skipFour(begin,end,both);
    }
    while(end-begin>=64){
        if(read<Key>(begin)==both)return begin;
        if(read<Key>(begin,16)==both)return begin+16;
        if(read<Key>(begin,32)==both)return begin+32;
        if(read<Key>(begin,48)==both)return begin+48;
        begin+=64;
    }
    for(;begin<end;begin+=16)if(read<Key>(begin)==both)return begin;
    return nullptr;
}
} // namespace heaf::radius
