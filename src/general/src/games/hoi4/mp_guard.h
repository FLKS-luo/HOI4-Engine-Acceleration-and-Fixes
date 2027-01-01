#pragma once
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>

// Counts are a local scheduling hint, never an input to simulation. The game
// owns transfer from process start, including lobbies with no active world.
namespace heaf::mp {
struct Anchor { const char* name; uint32_t rva, n; uint8_t bytes[13]; };
inline constexpr Anchor anchors[] = {
    {"world-load",0xf8aa93,7,{0x48,0x8b,0x2d,0x96,0x35,0x46,0x02}},
    {"hour-call",0xf8aab7,8,{0x48,0x8b,0xcd,0xe8,0xd1,0x8d,0x26,0xff}},
    {"multi-test",0xf8aad9,13,{0x83,0xbd,4,1,0,0,1,0x0f,0x8e,0x79,1,0,0}},
    {"count-read",0xf8ab10,9,{0x48,0x63,0x8d,4,1,0,0,0x85,0xc9}},
    {"list-read",0xf8ab40,7,{0x48,0x8b,0xb5,0xf8,0,0,0}},
    {"speed-read",0xf8abab,7,{0x83,0xbd,0xbc,4,0,0,0}}
};
inline constexpr uint32_t stamp=0x6b201de4, imageSize=0x38b5000,
    worldRva=0x33ee030, tickRva=0x1f3890, countOffset=0x104;
static_assert(anchors[2].bytes[2]+256*anchors[2].bytes[3]==countOffset &&
              anchors[3].bytes[3]+256*anchors[3].bytes[4]==countOffset);

struct Binding {
    const uint8_t* slot=nullptr;
    const char* reason="not-bound";
};
inline Binding inspect(const uint8_t* image, uint32_t timestamp, uint32_t size,
                       uint32_t world, uint32_t tick) noexcept {
    if (!image || timestamp!=stamp || size!=imageSize) return {nullptr,"image"};
    if (world!=worldRva) return {nullptr,"world-slot"};
    if (tick!=tickRva) return {nullptr,"hour-entry"};
    for (const auto& a:anchors)
        if (std::memcmp(image+a.rva,a.bytes,a.n)) return {nullptr,a.name};
    return {image+world,"ok"};
}
template<class S> inline Binding inspect(uintptr_t base,const S& s) noexcept {
    return inspect(reinterpret_cast<const uint8_t*>(base),s.pe_timestamp,s.pe_size_of_image,
                   s.rva_gamestate_ptr,s.rva_hourly_tick);
}

enum class Mode : uint64_t { unknown, one, multi };
inline constexpr const char* names[]={"unknown","one","multi"};

class Session {
    // Bits 0..1: mode, bit 2: teardown pending, bits 3..63: invalidation
    // epoch. A callback racing a tick must win over a stale one-player read.
    static constexpr uint64_t mask=3, teardown=4, nextEpoch=8;
    std::atomic<uint64_t> state{};
    const void* previous=nullptr; // tick owner only
    bool seenMulti=false;
    std::atomic<uint64_t> counts[3]{}, held{}, foreign{}, invalid{}, raced{}, changes{};
public:
    Mode mode() const noexcept { return Mode(state.load() & mask); }
    bool protect() const noexcept { return mode()!=Mode::one; }
    void invalidate(bool destroying=false) noexcept {
        auto v=state.load();
        while (!state.compare_exchange_weak(v,((v+nextEpoch)&~mask) | (destroying?teardown:0))) {}
    }

    // readWorld must not run on the file, network or render threads. Only the
    // hourly caller owns a live game_state. No borrowed player list is retained.
    template<class ReadWorld>
    Mode observe(const void* active, ReadWorld readWorld) noexcept {
        auto before=state.load();
        const auto* world=readWorld();
        const bool valid=active && world==active;
        bool multi=seenMulti;
        int32_t n=0;
        if (valid) {
            if ((before&teardown) || previous!=active) multi=false;
            std::memcpy(&n,world+countOffset,sizeof n);
            if (n>1) multi=true;
        }
        const Mode m=n<1 ? Mode::unknown : (multi ? Mode::multi : Mode::one);
        const auto after=(before & ~(mask | (valid?teardown:0))) | uint64_t(m);
        if (!state.compare_exchange_strong(before,after)) {
            ++raced;
            // Remember a verified multi observation across a read-only reset,
            // but never grant an obsolete single-player decision.
            if (valid && n>1 && !(before&teardown)) { previous=active; seenMulti=true; }
            return Mode::unknown;
        }
        if (valid) {
            previous=active;
            seenMulti=multi;
            if (n<1) ++invalid;
            if (n==1 && multi) ++held;
        } else ++foreign;
        if ((before&mask)!=uint64_t(m)) ++changes;
        ++counts[unsigned(m)];
        return m;
    }
    Mode sample(const Binding& b,const void* active) noexcept {
        return observe(active,[&]() {
            const uint8_t* current=nullptr;
            if (b.slot) std::memcpy(&current,b.slot,sizeof current);
            return current;
        });
    }
    // A join may follow a single-player save. Publish bypass first, then
    // settle submitted writes before simulating the first protected hour.
    // Unclosed handles retain their type. PHYSFS read/open barriers still apply.
    template<class Flush> void beginHour(const Binding& b,const void* active,Flush flush) noexcept {
        const bool wasOne=!protect();
        if (sample(b,active)!=Mode::one && wasOne) flush();
    }
    void report(FILE* f,const Binding& b) const noexcept {
        std::fprintf(f,"MPGuard: v=2 bound=%u reason=%s mode=%s one=%llu multi=%llu unknown=%llu held=%llu foreign=%llu invalid=%llu raced=%llu changes=%llu\n",
            unsigned(b.slot!=nullptr),b.reason,names[unsigned(mode())],
            counts[1].load(),counts[2].load(),counts[0].load(),held.load(),foreign.load(),
            invalid.load(),raced.load(),changes.load());
    }
};

inline Binding binding; // set once before hooks are enabled
inline Session session;
inline bool protect() noexcept { return session.protect(); }
} // namespace heaf::mp
