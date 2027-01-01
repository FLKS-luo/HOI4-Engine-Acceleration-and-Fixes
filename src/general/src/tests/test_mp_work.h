#pragma once
#include "dual_end_lpt.h"
#include "fpu_guard.h"
#include <array>
#include <atomic>
#include <memory>
#include <thread>
#include <vector>

namespace mp_work {
// Compare complete per-request records, not just cost or a completion count.
// Topology is an input to the real dispatcher, not a claim about the test CPU.
struct Route {
    int32_t nodes[8]{}, length=0;
    int64_t cost=0;
    unsigned result=0;
    bool operator==(const Route&) const =default;
};
template<class Trial> bool replay(const char* label, Trial run) {
    constexpr unsigned count=257;
    using Result=decltype(run(0u));
    using namespace ckit::sched;
    std::array<Result,count> reference{};
    uintptr_t keys[count]{};
    eng::fpu::ScopedDeterministicMxcsr mainControl;
    for (unsigned i=0;i<count;++i) {
        keys[i]=0x300000u+64u*i;
        reference[i]=run(i);
    }
    unsigned rounds=0, different=0;
    struct Split { unsigned p,e; };
    for (auto split: {Split{1,0}, Split{2,2}, Split{4,4}}) {
        for (auto mode: {DispatchMode::DynamicDualEnd,DispatchMode::StaticShadowSteal}) {
            auto d=std::make_unique<DualEndLptDispatcher<4096u,9u,8192u>>();
            d->SetHeteroConfig(split.p,split.e,159);
            d->SetDispatchMode(mode);
            for (unsigned round=0;round<3;++round) {
                std::atomic<unsigned> hits[count]{}, finished{}, errors{}, ready{};
                std::atomic<bool> go{};
                std::atomic<bool> changed{};
                if (!d->BeginDispatch(count,0x400000u,keys)) return false;
                std::vector<std::thread> pool;
                for (unsigned w=0;w<split.p+split.e;++w) {
                    pool.emplace_back([&,w] {
                        const bool little=w>=split.p;
                        // Inject disagreement in local rounding/flush settings.
                        _mm_setcsr(_mm_getcsr() | (little ? 0x8040u : 0x6000u));
                        eng::fpu::EnsureDeterministicMxcsr();
                        if (!eng::fpu::IsDeterministicMxcsr(_mm_getcsr())) ++errors;
                        ++ready;
                        while (!go.load()) std::this_thread::yield();
                        for (;;) {
                            auto slot=d->PopForWorker(w,little);
                            if (slot<0) break;
                            auto i=d->OriginalIndex(slot);
                            if (i>=count || hits[i].fetch_add(1)) { ++errors; continue; }
                            if ((i+round)%7==0) std::this_thread::yield();
                            const auto actual=run(i);
                            if (!(reference[i]==actual)) ++errors;
                            if (finished.fetch_add(1)!=i) changed=true;
                            // Opposite cost history in successive batches.
                            d->RecordSlotCycles(slot,10000ull*(1+(round%2 ? i : count-i)),little?159u:256u);
                        }
                    });
                }
                while (ready.load()!=pool.size()) std::this_thread::yield();
                go=true;
                for (auto& t:pool) t.join();
                d->EndDispatch();
                if (errors || finished!=count) {
                    std::printf("[FAIL] %s p=%u e=%u round=%u done=%u errors=%u\n",
                                label,split.p,split.e,round,finished.load(),errors.load());
                    return false;
                }
                ++rounds;
                if (changed) ++different;
            }
        }
    }
    std::printf("[%s] MP order %s: records=%u rounds=%u reordered=%u splits=1+0,2+2,4+4 dynamic/static\n",
                different?"PASS":"FAIL",label,count*rounds,rounds,different);
    return different>0;
}
}
