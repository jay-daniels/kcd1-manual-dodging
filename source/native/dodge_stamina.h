#pragma once
#include <algorithm>
#include <cmath>

namespace manualdodging {
enum class DodgeKind { FreeBackstep, PerfectDodge };

inline constexpr float dodgeCost(DodgeKind kind) noexcept {
    return kind==DodgeKind::FreeBackstep?8.f:4.f;
}
inline bool validStamina(float value) noexcept {
    return std::isfinite(value)&&value>=0.f;
}
inline bool canAffordDodge(DodgeKind kind,float value) noexcept {
    return validStamina(value)&&value>=dodgeCost(kind);
}
// Cover only the remaining cost when the engine already spent stamina synchronously.
// A native charge greater than our target is never refunded.
inline float remainingDodgeCost(DodgeKind kind,float before,float now) noexcept {
    if(!validStamina(before)||!validStamina(now))return 0.f;
    const float nativeSpent=kind==DodgeKind::PerfectDodge?std::max(0.f,before-now):0.f;
    return std::min(now,std::max(0.f,dodgeCost(kind)-nativeSpent));
}
} // namespace manualdodging
