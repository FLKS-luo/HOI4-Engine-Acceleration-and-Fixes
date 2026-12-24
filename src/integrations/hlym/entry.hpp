#pragma once
// Optional integration | 可选联动入口。只研究通用引擎加速？跳过本目录。
// General performance work: skip src/integrations/hlym/. See AGENTS.md.
// This module probes availability; it never grants gameplay permissions.
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace engine_accelerator::hlym {
// Acknowledge only the exact startup probe, never an ordinary array lookup.
// The adapter supplies readiness for this session, not an installation flag.
inline constexpr bool acknowledge(bool ready, std::string_view name,
                                  const std::int64_t* values, std::size_t count,
                                  std::int64_t query) noexcept {
    constexpr std::int64_t scale = 100000;
    constexpr std::int64_t probe[] = {-92, 6, 3, 5, 0};
    if (!ready || name != "hlym92bus" || !values || count != 5 || query != 9201 * scale)
        return false;
    for (std::size_t i = 0; i < count; ++i)
        if (values[i] != probe[i] * scale) return false;
    return true;
}

// Construct anew for each world, including reloads. The host supplies the
// effective mod state, never a subscription, folder or country selection.
class Session {
    std::uint64_t world_ = 0;
    bool active_ = false;
public:
    constexpr void begin(std::uint64_t world, bool loaded, bool bridge_ready) noexcept {
        world_ = world;
        active_ = world != 0 && loaded && bridge_ready;
    }
    constexpr void end() noexcept { *this = {}; }
    constexpr bool active(std::uint64_t world) const noexcept {
        return active_ && world == world_;
    }
    constexpr bool respond(std::uint64_t world, std::string_view name,
                           const std::int64_t* data, std::size_t size,
                           std::int64_t query) const noexcept {
        return acknowledge(active(world), name, data, size, query);
    }
};
}
