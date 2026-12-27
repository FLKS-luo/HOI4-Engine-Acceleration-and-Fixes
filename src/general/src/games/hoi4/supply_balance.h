#pragma once
#include "heaf_core.h"
#include "os_tune.h"
#include <windows.h>
#include <chrono>
#include <intrin.h>

// Work is never transferred between threads. The only change to placement
// is a temporary Windows CPU-set preference on an engine-owned normal worker.
namespace heaf::balance {
using U=uint64_t;
using B=uint8_t;
using Address=uintptr_t;
struct Counts {
    Count country{},heavy{},restores{},placementErrors{},hints{},hintChecks{},hintErrors{},
        trials{},verified{},checks{},saved{},errors{},batches{},rows{};
};
inline Counts totals;
inline thread_local bool normal{},efficient{};
inline thread_local unsigned depth{};
inline std::atomic_flag occupied=ATOMIC_FLAG_INIT;
inline std::atomic_flag reader=ATOMIC_FLAG_INIT;
struct Preference {
    bool active{},changed{};
    void acquire(bool country) noexcept {
        if(!efficient || changed || totals.placementErrors || occupied.test_and_set())return;
        if(!eng::os::CanBorrowPerformance() ||
           !eng::os::SteerThreadHandleToPerfCores(GetCurrentThread(),false)){
            occupied.clear();
            return;
        }
        active=changed=true;
        (country?totals.country:totals.heavy)++;
        if(eng::os::CurrentWorkerPreference()!=1){++totals.placementErrors;release();}
    }
    void release() noexcept {
        if(!active)return;
        active=false;
        // Never overwrite another owner's intervening selection.
        if(eng::os::CurrentWorkerPreference()==1 &&
           eng::os::SteerThreadHandleToEfficiencyCores(GetCurrentThread()) &&
           eng::os::CurrentWorkerPreference()==2)++totals.restores;
        else ++totals.placementErrors;
        occupied.clear();
    }
};
inline std::atomic<int> remaining{};
struct Countries {
    explicit Countries(unsigned n){remaining.store(int(n));}
    ~Countries(){if(remaining.exchange(0)!=0)++totals.placementErrors;}
};
struct Country;
inline thread_local Country* tail{};
struct Country {
    using Clock=std::chrono::steady_clock;
    Country* previous=tail;
    Clock::time_point start{};
    Preference preference;
    unsigned searches{};
    explicit Country(bool low) {
        tail=low && efficient && depth==1 && !previous ? this : nullptr;
        if(tail)start=Clock::now();
    }
    void search() noexcept {
        if(!preference.changed && !(++searches%4) && remaining.load()==1 &&
            Clock::now()-start>=std::chrono::milliseconds(10))preference.acquire(true);
    }
    ~Country(){preference.release();tail=previous;--remaining;}
};

// A single live wait, identified by the current tick, token and an odd
// sequence. Revocation precedes every known score writer or delivery.
inline std::atomic<Address> token{};
inline Count sequence{};
inline thread_local U settled{};
inline thread_local unsigned sweeping{};
inline void revoke() noexcept {if(token.load())token.store(0);}
struct Sweep {
    Sweep(){++sweeping;revoke();}
    ~Sweep(){revoke();--sweeping;}
};
inline void publish() noexcept {
    if(tickDepth && sweeping)settled=currentTick.load();
    revoke();
}
struct Wait {
    bool owner=false;
    explicit Wait(const void* task) noexcept {
        if(!tickDepth || !sweeping)return;
        if(tickDepth!=1 || sweeping!=1 || settled==currentTick.load() || !task || (sequence.load()&1)){
            revoke();return;
        }
        token=Address(task);++sequence;owner=true;
    }
    ~Wait(){if(owner){++sequence;revoke();}}
};
inline Address caller{};
inline bool bound{};
inline bool bodies(Address image) noexcept {
    return checkBody(image,0x12b8400,1235,0xf5443cb3u) &&
           checkBody(image,0xf52f50,134,0x4475ddfcu) &&
           checkBody(image,0xf5183d,44,0x3600c554u) &&
           checkBody(image,0xf3d4b8,9,0x4b7bf57fu);
}
__declspec(noinline) inline bool directPath() noexcept {
    void* frames[24];
    unsigned n=CaptureStackBackTrace(0,24,frames,nullptr);
    auto base=caller-0x12b8680;
    for(unsigned i=0;i+2<n;++i)if(Address(frames[i])==caller)
        return Address(frames[i+1])==base+0x12bb023 && Address(frames[i+2])==base+0xf52fbe;
    return false;
}
struct Job {
    Address task{};
    U tick{},version{},calls{},hits{},audits{},comparisons{},fast{},paired{};
    int position=-1;
    unsigned misses{},cooldown{};
    const B *country{},*first{},*last{};
    uint32_t key{},offset{};
    bool pending{},ready{},testing{},certifiable{};
    bool ownsRead{};
    Preference preference;
    bool valid() const noexcept {
        return version && token.load()==task && sequence.load()==version && currentTick.load()==tick;
    }
    void stop() noexcept {
        version=0;pending=ready=false;first=last=country=nullptr;
    }
    void complete() noexcept {
        preference.release();
        totals.hints+=hits;totals.hintChecks+=audits;
        totals.checks+=comparisons;totals.saved+=fast;
        if(testing && certifiable && comparisons>=16384 && !totals.errors){
            totals.verified+=comparisons;++totals.trials;
        }
        if(ownsRead)reader.clear();
        *this=Job{};
    }
    void row(const B* header) noexcept {
        ++calls;
        if(version){
            if(country!=header)stop();
            else {ready=pending;pending=false;}
        }
        if(calls!=131072 || !bound || !task || !header || depth || tick!=currentTick.load() ||
           totals.hintErrors || !directPath())return;
        preference.acquire(false);
        auto v=sequence.load();
        if(!(v&1) || token.load()!=task || totals.errors)return;
        if(reader.test_and_set())return;
        ownsRead=true;
        version=v;country=header;
        testing=stats.ticks.load()<24 || totals.trials<8 || totals.verified<1000000;
        certifiable=true;
    }
    // Hold just a position in the previous lookup, never the returned
    // value. Require an intervening native row consumer on the same table.
    template<class Search>
    const B* score(uint32_t a,const B* begin,const B* end,uint32_t b,Search native) noexcept {
        auto full=[&]{return native(a,begin,end,b);};
        if(!version)return full();
        if(!valid() || totals.errors || totals.hintErrors){
            certifiable=false;stop();return full();
        }
        const auto k=a|(b<<16);
        bool same=ready && begin==first && end==last && (a|b)<=65535 && key==k;
        ready=pending=false;
        if(!same){
            auto match=full();
            if(match && (a|b)<=65535 && Address(end)-Address(begin)<=1048576){
                first=begin;last=end;key=k;offset=uint32_t(match-begin);pending=true;
            }
            return match;
        }
        auto at=begin+offset;
        ++paired;
        if(read<uint32_t>(at)!=k){
            ++totals.errors;stop();return full();
        }
        if(testing || paired<=256 || (paired%256)==0){
            auto actual=full();++comparisons;
            if(actual!=at){++totals.errors;stop();return actual;}
        }else ++fast;
        pending=true;
        return at;
    }
};
inline thread_local Job job;
inline void finish() noexcept {if(job.task)job.complete();}
inline void take(const void* task) noexcept {
    if(normal && !depth && task && caller){
        U h=currentTick.load();
        if(h){job.task=Address(task);job.tick=h;}
    }
}
struct WorkerExit {
    ~WorkerExit(){finish();efficient=normal=false;}
};
struct Nested {
    Nested(){
        ++depth;
        finish();
        if(tail){tail->preference.release();tail->preference.changed=true;}
    }
    ~Nested(){--depth;}
};
}
