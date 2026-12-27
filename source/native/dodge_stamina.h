#pragma once
#include <algorithm>
#include <cmath>

namespace manualdodging {
enum class DodgeKind { FreeBackstep, PerfectDodge };

inline constexpr float dodgeCost(DodgeKind kind,bool enabled=true) noexcept {
    return enabled&&kind==DodgeKind::FreeBackstep?12.f:0.f;
}
inline bool validStamina(float value) noexcept {
    return std::isfinite(value)&&value>=0.f;
}
inline bool canAffordDodge(DodgeKind kind,float value,bool enabled=true) noexcept {
    const auto cost=dodgeCost(kind,enabled);
    return cost==0.f||(validStamina(value)&&value>=cost);
}
// The free backstep is our only additional stamina transaction.
// Native perfect dodges remain entirely engine-owned; never refund engine costs.
inline float remainingDodgeCost(DodgeKind kind,float before,float now,bool enabled=true) noexcept {
    if(!validStamina(before)||!validStamina(now))return 0.f;
    return std::min(now,dodgeCost(kind,enabled));
}
} // namespace manualdodging
