#pragma once
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace heaf::tick_speed {
#ifdef HEAF_TICK_SPEED
inline constexpr bool enabled=true;
#else
inline constexpr bool enabled=false;
#endif
// Verify both the command writer and the existing-speed reader. The console
// converts levels 1..5 into 0..4; pausing is a separate operation.
inline bool contract(const uint8_t* image,uint32_t stamp,uint32_t size,uint32_t slot) noexcept {
    if(!image || stamp!=0x6b201de4 || size!=0x38b5000 || slot!=0x33ee030)return false;
    return !std::memcmp(image+0x27528e,"\x8d\x56\xff\x41\xb8\x01\x00\x00\x00",9)
        && !std::memcmp(image+0xf8afa1,"\x8b\x57\x28\x48\x8b\x0d\x85\x30\x46\x02\x48\x83\xc4\x30\x5f\xe9\x5b\x93\x27\xff",20)
        && !std::memcmp(image+0x20431b,"\x85\xd2\x79\x04\x33\xd2\xeb\x0a\xb8\x04\x00\x00\x00\x3b\xd0\x0f\x4f\xd0\x89\x91\xbc\x04\x00\x00",24)
        && !std::memcmp(image+0x21a73b,"\x48\x8b\x3d\xee\x38\x1d\x03",7)
        && !std::memcmp(image+0x21a75a,"\x8b\x87\xbc\x04\x00\x00",6);
}
inline const uint8_t* slotAddress{};
inline thread_local const uint8_t* current{};
inline std::atomic<uint64_t> five{},lower{},unknown{},missed{},rescued{};
inline int level() noexcept {
    if constexpr(!enabled)return -1;
    else {
        if(!current || !slotAddress)return -1;
        const uint8_t* world{};
        std::memcpy(&world,slotAddress,sizeof world);
        if(current!=world)return -1;
        uint32_t v{};
        std::memcpy(&v,world+0x4bc,sizeof v);
        return v<=4?int(v):-1;
    }
}
struct Scope {
    const uint8_t* previous;
    explicit Scope(const void* world) noexcept:previous(current){
        current=static_cast<const uint8_t*>(world);
        const int v=level();
        (v<0?unknown:v==4?five:lower).fetch_add(1,std::memory_order_relaxed);
    }
    ~Scope(){current=previous;}
};
inline bool fast(int speed,bool estimated) noexcept {
    return speed<0?estimated:speed==4;
}
// The active tick is the only lifetime in which the speed reader is valid.
// Outside it, never rely on a previous fast streak to suppress a foreground frame.
inline constexpr bool allowVisualSkip(int speed,bool estimated) noexcept {
    if constexpr(enabled)return speed==4;
    else return speed<0?estimated:speed==4;
}
inline void report(FILE* f) noexcept {
    fprintf(f,"TickSpeed: bound=%d five=%llu lower=%llu unknown=%llu missed=%llu rescued=%llu\n",
        int(slotAddress!=nullptr),five.load(),lower.load(),unknown.load(),missed.load(),rescued.load());
}
}
