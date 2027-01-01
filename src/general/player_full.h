#pragma once
// Player interactive profile. Disable the extra idle-only frame hold. Keep initial checks, sampled comparisons,
// session invalidation and per-feature fallback active.
struct PlayerFullSpeed {
    static constexpr const char* label="player-balanced-" HEAF_PLAYER_REVISION;
    static constexpr unsigned renderGap=0, scorePeriod=512, templatePeriod=256,
        routePeriod=512, deliveryPeriod=2048, frontierPeriod=2048, speedPeriod=2048, radiusPeriod=512;
    static constexpr bool extendPresent=true, continuousRailAudit=true;
};
#define HEAF_BUILD_POLICY ::PlayerFullSpeed
#define HEAF_TICK_SPEED 1
#define HEAF_TICK_PLACEMENT 1
#define HEAF_DELIVERY_REUSE 1
#define HEAF_COMPACT_RADIUS 1
#define HEAF_SUPPLY_PREP 1
