#pragma once
#include <atomic>
#include <cstdint>
#include <cstring>
// Single-player HQ92. Only the exact, transient five-value packet is special.
// No file I/O, engine writes, queued instructions or cached strategic decisions.
namespace hlym92 {
using U=unsigned long long;
inline bool tokenEnabled=false,landEnabled=false,requested=false;
inline bool tokenBound=false,landBound=false,busBound=false;
inline std::atomic<bool> tokenMismatch{};
inline std::atomic<U> tokenChecks{},routes{},queries{},answers{},grades{},approved{};
inline std::atomic<U> lastRoute[2048]{};
inline std::atomic<U> lastAny{};
inline constexpr int64_t scale=100000;
inline void remember(std::atomic<U>& last,U hour) noexcept {
    auto cur=last.load(std::memory_order_relaxed);
    while(cur<hour&&!last.compare_exchange_weak(cur,hour,std::memory_order_relaxed)){}
}
inline bool german(const uint8_t* gs,uint32_t tag) noexcept {
    if(!tag||!gs)return false;
    const int32_t n=*reinterpret_cast<const int32_t*>(gs+0x364);
    if(n<=0||tag>=static_cast<uint32_t>(n))return false;
    const auto names=*reinterpret_cast<const uint8_t* const*>(gs+0x358);
    if(!names)return false;
    const auto str=names+static_cast<size_t>(tag)*32;
    return *reinterpret_cast<const uint64_t*>(str+16)==3 &&
           *reinterpret_cast<const uint64_t*>(str+24)==15 &&
           (!std::memcmp(str,"GER",3)||!std::memcmp(str,"ger",3));
}
inline void route(unsigned state,U hour) noexcept {
    if(!hour)return;
    routes.fetch_add(1,std::memory_order_relaxed);
    remember(lastAny,hour);
    if(state&&state<2048)remember(lastRoute[state],hour);
}
inline bool recent(const std::atomic<U>& stamp,U now) noexcept {
    const auto prior=stamp.load(std::memory_order_relaxed);
    return prior && prior<=now && now-prior<24;
}
inline bool packet(const char* name,size_t len,int n,int64_t query) noexcept {
    return n==5 && len==9 && requested && query>=9201*scale && query<=9205*scale &&
        query%scale==0 && std::memcmp(name,"hlym92bus",9)==0;
}
// Fixed-point payload = version, effective local count, opponents, high readiness, state ID.
// 9201 receipt, 9202 day parity, 9203 tactical grade, 9204/5 pathfinding observations only.
inline bool answer(const int64_t* data,int64_t query,U hour) noexcept {
    queries.fetch_add(1,std::memory_order_relaxed);
    if(data[0]!=-92*scale||query%scale!=0)return false;
    for(int i=1;i<=3;++i)
        if(data[i]<0||data[i]>4096*scale||data[i]%scale)return false;
    const auto fit=data[1]/scale, enemy=data[2]/scale, strong=data[3]/scale;
    // THIS may carry a signed Clausewitz state scope, not a fixed-point ID.
    const auto raw=static_cast<uint64_t>(data[4]);
    const bool typed=(raw&0xFFFFFFFFF0000000ULL)==0xFFFFFFFFC0000000ULL;
    if(!typed && (data[4]<0 || data[4]%scale))return false;
    const auto sid=typed?int64_t(raw&0x0FFFFFFFu):data[4]/scale;
    if((typed && !sid)||sid>=2048)return false;
    if(strong>fit)return false;
    const auto cmd=query/scale;
    if(cmd==9201){answers.fetch_add(1,std::memory_order_relaxed);return true;}
    if(cmd==9202)return (hour/24)%2!=0;
    if(cmd==9205)return recent(lastAny,hour);
    if(!sid)return false;
    if(cmd==9204)return recent(lastRoute[sid],hour);
    if(cmd!=9203)return false;
    grades.fetch_add(1,std::memory_order_relaxed);
    // Preserve a two-unit reserve. Low readiness counts half. Never promote a large pocket.
    bool ok=enemy<=10 && fit>=3 && fit>enemy && strong>=2 && strong*2>=fit &&
            fit+strong>=2*enemy+4;
    if(ok)approved.fetch_add(1,std::memory_order_relaxed);
    return ok;
}
}

