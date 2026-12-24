#pragma once
#include <cmath>
namespace manualdodging {
// Return zero for unsupported weapon combinations: retain the native modifier.
inline constexpr float dodgeWindowModifier(int right,int left) noexcept {
    if(left==8||right==8||right==7||left==7)return 0.65f;
    if(right==4||left==4)return 0.72f;
    if((right==1||right==2||right==3||right==5||right==6)&&left==12)return 0.80f;
    return 0.0f;
}
inline float adjustedDodgeWindow(float original,float sourceWindow,int kind,int right,int left) noexcept {
    if((kind!=6&&kind!=7)||!std::isfinite(original)||original<=0||!std::isfinite(sourceWindow)||sourceWindow<=0)return original;
    const float modifier=dodgeWindowModifier(right,left);
    return modifier>0?sourceWindow*modifier:original;
}
} // namespace manualdodging
