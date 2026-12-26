#pragma once
#include "heaf_core.h"
#include <emmintrin.h>

namespace heaf {
// The validator can change on every role and the template list can change in
// place. Cache only within the same thread and tick, with a full owner context.
struct Context {
    uint64_t tick, session;
    uintptr_t owner, list, check, caller;
    int count;
    bool operator==(const Context&) const=default;
};
struct Templates {
    struct Cell { uintptr_t object; uint64_t code; };
    static_assert(sizeof(Cell)==16);
    Cell cells[2048]{};
    Context key{};
    uint64_t epoch{},hits{},tests{},visits{};
    bool active{};
    void enter(Context ctx) noexcept {
        if(key!=ctx || !ctx.tick) {
            key=ctx;
            if (epoch==UINT64_MAX>>8) {
                std::memset(cells,0,sizeof cells);
                epoch=0;
            }
            ++epoch;
        }
        active=ctx.tick && !stats.roleFaults.load(std::memory_order_relaxed);
    }
    void leave() noexcept {
        active=false;
        add(stats.roleHits,hits);add(stats.roleChecks,tests);hits=tests=0;
    }
    template<class Check> uint8_t lookup(uintptr_t object,Check check) noexcept {
        if(!active || !object || stats.roleFaults.load(std::memory_order_relaxed))return check();
        Cell& e=cells[((object>>4)^(object>>15))&2047];
        const bool same=e.object==object && (e.code>>8)==epoch;
        if (same && (++visits%Policy::templatePeriod)!=0) {++hits;return uint8_t(e.code);}
        uint8_t v=check();
        if(same){
            ++tests;
            if(v!=uint8_t(e.code)){active=false;++stats.roleFaults;}
        }
        e={object,(epoch<<8)|v};
        return v;
    }
};
inline thread_local Templates roles;

// A second way is useful for alternating collisions, not for a different
// scoring task. Never cache the per-delivery bonus.
template<class Entry> struct Secondary {
    Entry slots[4096]{};
    unsigned serial{};
    template<class Eval> void replace(Entry& primary,uint32_t generation,uint32_t key,unsigned slot,Eval calculate,
                                     int64_t& base,int64_t& factor,uint64_t& hits) noexcept {
        Entry& victim=slots[slot];
        const bool hit=primary.gen==generation && victim.gen==generation && victim.key==key &&
                       !stats.scoreFaults.load(std::memory_order_relaxed);
        const auto saved=victim;
        victim=primary;
        if(hit && (++serial%Policy::scorePeriod)!=0) {
            base=saved.base_score;factor=saved.factor;
            ++hits;
        } else {
            calculate();
            if(hit){
                ++stats.scoreChecks;
                if(base!=saved.base_score || factor!=saved.factor) ++stats.scoreFaults;
            }
        }
        primary.gen=generation;primary.key=key;primary.base_score=base;primary.factor=factor;
    }
};
struct Gauss {
    int64_t a{},b{},c{},val{};
    uint8_t ok{};
};
inline thread_local Gauss gauss{};
inline const int64_t *ga{},*gb{},*gc{};
inline bool warm() noexcept {
    return gauss.ok && ga && gb && gc && *ga==gauss.a && *gb==gauss.b && *gc==gauss.c;
}
inline int64_t scaleHub(const uint8_t* self,const uint8_t* item,int64_t bias) noexcept {
    const auto table=read<const uint8_t*>(self,16);
    const auto index=read<int32_t>(item);
    const uint64_t delta=read<uint64_t>(item,8)-uint64_t(bias);
    const int64_t product=int64_t(delta*read<uint64_t>(table+ptrdiff_t(index)*32));
    const int64_t total=int64_t(uint64_t(product/100000)+uint64_t(bias));
    return total>0 ? total : 0;
}
inline bool samePairs(const void* a,const void* b,size_t count) noexcept {
    if(count<5 || count>8)return std::memcmp(a,b,count*8)==0;
    auto match=[&](size_t at){
        auto v=[](const void* x,size_t i){
            return _mm_loadu_si128(reinterpret_cast<const __m128i*>(static_cast<const uint8_t*>(x)+i));
        };
        return _mm_cmpeq_epi8(v(a,at),v(b,at));
    };
    const size_t tail=count*8-32;
    return _mm_movemask_epi8(_mm_and_si128(_mm_and_si128(match(0),match(16)),
                                           _mm_and_si128(match(tail),match(tail+16))))==65535;
}
}
