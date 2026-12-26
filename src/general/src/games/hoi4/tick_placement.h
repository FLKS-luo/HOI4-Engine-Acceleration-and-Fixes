#pragma once
#include <windows.h>
#include <bit>
#include <atomic>

namespace heaf::placement {
using Mask = DWORD_PTR;
struct Policy {
    Mask expected{}, perf{};
    std::atomic<unsigned> moved{}, restored{}, faults{};

    void configure(bool enabled, unsigned groups, unsigned cpus, Mask fast) {
        if (!enabled || groups != 1 || !cpus || cpus > 64 || !fast) return;
        Mask p{}, system{};
        if (!GetProcessAffinityMask(GetCurrentProcess(), &p, &system) ||
            p != system || std::popcount(p) != int(cpus) || (fast & p) != fast) return;
        // Supported game builds select the middle allowed logical CPU (zero based).
        Mask tail = p;
        for (unsigned i = 0; i < cpus / 2; ++i) tail &= tail - 1;
        Mask middle = tail & (~tail + 1);
        if (middle & fast) return;
        expected = middle;
        perf = fast;
    }
};
inline Policy policy;

inline Mask current() {
    GROUP_AFFINITY a{};
    return GetThreadGroupAffinity(GetCurrentThread(), &a) && !a.Group ? a.Mask : 0;
}

class Scope {
    Policy& p;
    Mask prior{};
public:
    Scope(const Scope&) = delete;
    Scope& operator=(const Scope&) = delete;
    explicit Scope(Policy& state = policy) : p(state) {
        if (!p.expected || p.faults.load() || current() != p.expected) return;
        Mask allowed{}, system{};
        if (!GetProcessAffinityMask(GetCurrentProcess(), &allowed, &system) ||
            allowed != system || (p.perf & allowed) != p.perf) return;
        prior = SetThreadAffinityMask(GetCurrentThread(), p.perf);
        if (prior && prior == p.expected && current() == p.perf) {
            ++p.moved;
        } else {
            ++p.faults;
            restore();
        }
    }
    ~Scope() { restore(); }
private:
    void restore() {
        if (!prior) return;
        Mask now = current();
        if ((!now || now == p.perf) && SetThreadAffinityMask(GetCurrentThread(), prior)
            && current() == prior) ++p.restored;
        else ++p.faults;
        prior = 0;
    }
};
}
