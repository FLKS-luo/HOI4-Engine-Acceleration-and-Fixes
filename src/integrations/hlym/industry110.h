#pragma once
#include "hlym95.h"
#include "hlym92.h"
#include <cstdint>
#include <atomic>
// Decisions are applied only through the game's own non-naval decrement
// pass. Do not change production lines, progress, equipment or targets here.
namespace industry110 {
using U=hlym95::U;
using P=hlym95::Ptr;
using hlym95::field;
using Step=uintptr_t (__fastcall*)(P,int*,P,unsigned char);
inline std::atomic<U> backlog{};
inline bool recycle=false;
inline Step original=nullptr;
inline bool enabled=false,bound=false;
inline std::atomic<bool> fault{};
inline std::atomic<U> calls{},spent{},extra{},limited{},checks{},stalled{},over{},inactive{};
constexpr unsigned maxTypes=4096;
inline std::atomic<U> prior[maxTypes]{};
struct Job { unsigned index{},elapsed{},lines{},unfilled{};int gap{}; };
inline void clear() noexcept { for(auto& t:prior)t.store(0,std::memory_order_relaxed); }
inline unsigned rate(int gap) noexcept {
    return gap>=200?20:gap>=100?15:gap>=40?10:gap>=10?5:1;
}
inline unsigned reserve(unsigned id,U now) noexcept {
    auto old=prior[id].load(std::memory_order_relaxed);
    if(!now||(old&&now>=old&&now-old<24))return 0;
    if(!prior[id].compare_exchange_strong(old,now))return 0;
    return old&&now>=old&&now-old>=48?2:1;
}
inline bool prepare(P closure,int* remaining,P key,P gs,U now,Job& j) noexcept {
    if(!closure||!key||!gs||!remaining||*remaining>=0||*remaining< -200000)return false;
    const auto a=field<P>(closure,0);
    const auto m=field<P>(closure,16);
    if(!m||!a)return false;
    const auto prod=a-0x58;
    const auto owner=field<P>(prod,0x2a8);
    if(!owner||field<P>(owner,0xf68)!=prod||!hlym92::german(gs,field<unsigned>(owner,8)))return false;
    ++checks;
    const auto first=field<uintptr_t>(m,0x2e8),pos=reinterpret_cast<uintptr_t>(remaining);
    const auto size=field<unsigned>(m,0x2f4);
    const auto n=field<unsigned>(a,12);
    if(!first||pos<first||(pos-first)%4||size>maxTypes||(pos-first)/4>=size||
       !n||n>2048||n>field<unsigned>(a,8))return false;
    auto arch=field<P>(key,0);
    auto data=field<const P*>(a,0);
    if(!arch||!data)return false;
    j.index=unsigned((pos-first)/4);
    const auto prev=prior[j.index].load(std::memory_order_relaxed);
    if(prev&&now>=prev&&now-prev<24)return false;
    const auto wanted=field<const int*>(m,0x2b8);
    if(!wanted||j.index>=field<unsigned>(m,0x2c4)||wanted[j.index]<0)return false;
    j.gap=-*remaining;
    if(j.gap<10)return false;
    for(unsigned k=0;k<n;++k){
        auto p=data[k]; if(!p)return false;
        auto eq=field<P>(p,0x88); if(!eq)return false;
        auto model=field<P>(eq,0x3f8);if(!model)return false;
        if(field<P>(model,0x540)!=arch)continue;
        int request=field<int>(p,0xe8),running=field<int>(p,0x18);
        if(request<0||request>500)return false;
        if(request>0)++j.lines;
        if(running>=0&&request>running)j.unfilled+=unsigned(request-running);
    }
    if(!j.lines)return false;
    j.elapsed=reserve(j.index,now);
    return j.elapsed>0;
}
// The native pass subtracts at most one per eligible line in reverse order,
// clamps to the remaining deficit and accounts for deltas already queued.
// The first pass is never skipped. A second callback in a day stays vanilla.
inline uintptr_t run(Step step,P obj,int* gap,P key,unsigned char naval,Job j) noexcept {
    unsigned passes=j.elapsed*rate(j.gap);
    if(recycle&&j.elapsed&&j.unfilled>=40&&j.gap>=40){
        const auto room=40*j.elapsed-passes;
        unsigned spare=j.unfilled/4;
        if(spare>room)spare=room;
        if(spare>0&&j.lines){passes+=spare/j.lines;if(spare>=j.lines)++backlog;}
    }
    int before=*gap;
    auto result=step(obj,gap,key,naval);
    ++calls;over+=j.gap;inactive+=j.unfilled;
    for(unsigned i=1;i<passes&&*gap<0;++i){
        if(*gap<=before||*gap-before>int(j.lines)){++stalled;break;}
        if(!enabled||fault)break;
        before=*gap;
        result=step(obj,gap,key,naval);
        if(*gap>before)extra+=unsigned(*gap-before);
    }
    if(*gap<0)++limited;
    return result;
}
}
