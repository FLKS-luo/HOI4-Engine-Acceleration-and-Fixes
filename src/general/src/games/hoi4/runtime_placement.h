#pragma once
#include "heaf_core.h"
#include "tick_placement.h"
#include <intrin.h>
#include <optional>

// The profile and the executable must both opt in. These sites are independent:
// a changed method disables only that method. Neither hook owns the simulation.
namespace heaf::runtime_placement {
constexpr uintptr_t commandEntry=0x22d0460, caller=0x1b4066, resume=caller+20;
constexpr uintptr_t restoreEntry=0xe4fff0, restoreSlot=0x29f20c0;
template<class Match> bool commandSites(Match match) {
    return match(commandEntry,"\x40\x55\x53\x56\x57\x41\x54\x41\x55\x41\x56\x41\x57\x48\x8d\xac\x24\x18\xff\xff\xff")
        && match(caller,"\x48\x8b\x03\x48\x8b\xcb\xff\x90\x88\x00\x00\x00\x48\x8b\xc8\xe8\xe6\xc3\x11\x02\x44\x38\x35\x50\xbf\x4e\x03")
        && match(0x22d0ce5,"\x48\x8b\x0e\x48\x8b\x01\xff\x50\x50\x41\xff\x86\xc8\x06\x00\x00")
        && match(0x22d1204,"\xb0\x01\x0f\x28\xb4\x24\xd0\x01\x00\x00\x48\x81\xc4\xe8\x01\x00\x00\x41\x5f\x41\x5e\x41\x5d\x41\x5c\x5f\x5e\x5b\x5d\xc3");
}
template<class Match> bool restoreSites(Match match) {
    return match(restoreEntry,"\x48\x89\x4c\x24\x08\x55\x53\x56\x57\x41\x54\x41\x55\x41\x56\x41\x57")
        && match(0xe5003c,"\x48\x8d\x15\x95\x2b\xba\x01")
        && match(0xe50e3b,"\x48\x8d\x15\xb6\x1d\xba\x01")
        && match(0xe50ea1,"\xe9\xba\x73\x46\xff")
        && match(0x29f2bd8,"Start RestoreDeviceObjects\0")
        && match(0x29f2bf8,"End RestoreDeviceObjects\0");
}
using Command=unsigned char(__fastcall*)(void*);
using Restore=void(__fastcall*)(void*);
inline void *originalCommand{}, *originalRestore{};
inline placement::Policy commandPolicy, restorePolicy;
inline uintptr_t accepted{};
inline DWORD attachThread{};
inline std::atomic<bool> started{},claimed{},invalid{};
inline bool commandBound{},restoreBound{};

inline void __fastcall restore(void* self) {
    auto call=reinterpret_cast<Restore>(originalRestore);
    if(!self || GetCurrentThreadId()!=attachThread || started.load() ||
       placement::policy.faults.load() || claimed.exchange(true))return call(self);
    placement::Scope move(restorePolicy);
    call(self);
}

// A command may enter multiple hourly ticks. Release the temporary placement
// before the first one. Never re-arm a resumed tail, even after another tick.
struct CommandScope;
inline thread_local CommandScope* outer{};
inline thread_local bool inTick{};
inline thread_local uint64_t lastTick{};
inline thread_local unsigned calls{};
struct CommandScope {
    std::optional<placement::Scope> move;
    CommandScope() {
        outer=this;
        move.emplace(commandPolicy);
        if(commandPolicy.moved.load()!=commandPolicy.restored.load() &&
           GetCurrentProcessorNumber()>=16)invalid=true;
    }
    ~CommandScope(){move.reset();outer=nullptr;}
    CommandScope(const CommandScope&)=delete;
};
struct TickBoundary {
    bool nested=inTick;
    TickBoundary() {
        started.store(true);
        inTick=true;
        if(outer)outer->move.reset();
        if(nested)invalid=true;
    }
    ~TickBoundary() {
        inTick=nested;
        if(!nested) {
            // TLS ensures only the owner of the latest completed tick qualifies.
            // A world reset bumps serial, invalidating any outstanding token.
            lastTick=serial.load();
            calls=0;
        }
    }
};
inline unsigned char dispatch(void* self,uintptr_t site) {
    auto call=reinterpret_cast<Command>(originalCommand);
    if(!self || site!=accepted || inTick || outer || !lastTick || lastTick!=serial.load() ||
       currentTick.load() || invalid.load() || commandPolicy.faults.load() ||
       placement::policy.faults.load() || calls>=24)return call(self);
    ++calls;
    if(placement::current()!=commandPolicy.expected)return call(self);
    CommandScope lead;
    return call(self);
}
__declspec(noinline) inline unsigned char __fastcall command(void* self) {
    return dispatch(self,reinterpret_cast<uintptr_t>(_ReturnAddress()));
}
inline void report(FILE* fp) {
    fprintf(fp,"CommandPlacement: bound=%d moved=%u restored=%u faults=%u disabled=%d\n",
            int(commandBound),commandPolicy.moved.load(),commandPolicy.restored.load(),
            commandPolicy.faults.load(),int(invalid.load()));
    fprintf(fp,"DevicePlacement: bound=%d moved=%u restored=%u faults=%u\n",
            int(restoreBound),restorePolicy.moved.load(),restorePolicy.restored.load(),restorePolicy.faults.load());
}
} // namespace heaf::runtime_placement
