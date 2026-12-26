#pragma once
#include <atomic>
#include <cstdint>
#include <cstring>
#include <limits>
#include <algorithm>
#include <cstdio>

namespace heaf {
using Count=std::atomic<uint64_t>;
struct Defaults {
    static constexpr const char* label="player";
    static constexpr unsigned renderGap=135, scorePeriod=64, templatePeriod=32,
        routePeriod=64, deliveryPeriod=256, frontierPeriod=256, speedPeriod=256, radiusPeriod=64;
    static constexpr bool extendPresent=false,continuousRailAudit=false;
};
#ifndef HEAF_BUILD_POLICY
using Policy=Defaults;
#else
using Policy=HEAF_BUILD_POLICY;
#endif
// Counters are receipts, not eligibility gates. They never expire at a date or tick.
struct Stats {
    Count ticks{},routes{},eligible{},reused{},native{},routeChecks{},routeFaults{},extra{},access{},cuts{},
          speeds{},stateHits{},speedChecks{},speedFaults{},roleHits{},roleChecks{},roleFaults{},
          scoreHits{},scoreChecks{},scoreFaults{},baseHits{},queue{},queueChecks{},queueFaults{},
          ranges{},rangeChecks{},rangeFaults{},visuals{},unsynced{},session{},firstReuse{},lastReuse{};
    void report(FILE* f) const {
        fprintf(f,"HEAFCore: mode=%s ticks=%llu sessions=%llu duplicate_visuals=%llu idle_present=%llu\n",
            Policy::label,ticks.load(),session.load(),visuals.load(),unsynced.load());
        fprintf(f,"OrderRoute: entries=%llu eligible=%llu reused=%llu native=%llu checked=%llu faults=%llu first=%llu last=%llu\n",
            routes.load(),eligible.load(),reused.load(),native.load(),routeChecks.load(),routeFaults.load(),firstReuse.load(),lastReuse.load());
        fprintf(f,"LandWork: pass_hits=%llu access_hits=%llu cuts=%llu speed=%llu state_hits=%llu checked=%llu faults=%llu\n",
            extra.load(),access.load(),cuts.load(),speeds.load(),stateHits.load(),speedChecks.load(),speedFaults.load());
        fprintf(f,"Template: hits=%llu checked=%llu faults=%llu\nScore: hits=%llu checked=%llu faults=%llu base=%llu\n",
            roleHits.load(),roleChecks.load(),roleFaults.load(),scoreHits.load(),scoreChecks.load(),scoreFaults.load(),baseHits.load());
        fprintf(f,"Frontier: fast=%llu checked=%llu faults=%llu\nRange: fast=%llu checked=%llu faults=%llu\n",
            queue.load(),queueChecks.load(),queueFaults.load(),ranges.load(),rangeChecks.load(),rangeFaults.load());
    }
};
inline Stats stats;
// Changes since the previous hour. Each bit covers a 24-hour block, not a timer gate.
struct Activity { uint64_t prior{},blocks{},hours{},last{}; };
inline Activity progress[5];
inline void recordActivity(uint64_t delivered) noexcept {
    auto tick=stats.ticks.load();
    if(!tick)return;
    uint64_t counts[]={delivered,stats.ranges.load(),stats.reused.load(),stats.roleHits.load(),stats.speeds.load()-stats.speedChecks.load()};
    for(int i=0;i<5;++i){
        auto& v=progress[i];
        if(v.prior==counts[i])continue;
        v.prior=counts[i];++v.hours;v.last=tick;
        if(tick<=1536)v.blocks|=1ull<<((tick-1)/24);
    }
}
inline void printActivity(FILE* f) noexcept {
    const char* const labels[]={"delivery","radius","orders","templates","rail"};
    for(int i=0;i<5;++i){
        auto& v=progress[i];
        fprintf(f,"Activity %s: hours=%llu last=%llu blocks=%llx\n",labels[i],v.hours,v.last,v.blocks);
    }
}
inline Count currentTick{}, serial{};
inline thread_local unsigned tickDepth{};
inline thread_local unsigned workerDepth{},workerPops{};
struct Worker {
    explicit Worker(bool enable):on(enable){if(on)++workerDepth;}
    ~Worker(){if(on && !--workerDepth){addPops();}}
    bool on;
    static void addPops(){
        if(workerPops)stats.queue.fetch_add(workerPops,std::memory_order_relaxed);
        workerPops=0;
    }
};
inline bool firstScore{},frontier{},radiusBound{},actionBound{},speedBound{};
inline std::atomic<double> lastCompletion{};
inline void beginTick() noexcept {
    if(!tickDepth++)currentTick.store(++serial,std::memory_order_release);
}
inline void endTick() noexcept {
    if(!--tickDepth){currentTick.store(0,std::memory_order_release);++stats.ticks;}
}
inline void reset() noexcept { ++stats.session; ++serial; }
inline bool idle(bool pending,unsigned elapsed) noexcept {
    return !pending && elapsed>=1200 && elapsed!=UINT32_MAX;
}
template<typename T> inline T read(const void* p,size_t off=0) noexcept {
    T v;
    std::memcpy(&v,static_cast<const uint8_t*>(p)+off,sizeof v);
    return v;
}
inline void add(Count& dst,uint64_t n) noexcept {
    if(n)dst.fetch_add(n,std::memory_order_relaxed);
}
inline bool checkBody(uintptr_t base,uint32_t pos,size_t bytes,uint32_t want) noexcept {
    if(!base || pos>=0x38b5000 || bytes>0x38b5000-pos)return false;
    const uint8_t* p=reinterpret_cast<const uint8_t*>(base+pos);
    uint32_t state=~0u;
    while(bytes--) {
        state^=*p++;
        for(int j=0;j<8;++j)state=(state>>1)^(0xedb88320u & (0u-(state&1u)));
    }
    return ~state==want;
}
} // namespace heaf
