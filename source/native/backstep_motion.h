#pragma once
#include <algorithm>
#include <cmath>
namespace manualdodging {
struct Vec2 final { float x{},y{}; };
inline constexpr float backstepTargetDistance(int right,int left) noexcept {
    if(right==7||left==7||right==8||left==8)return 1.2f;
    if(right==4||left==4)return 1.5f;
    if((right==1||right==2||right==3||right==5||right==6)&&(left==12||left==0||left==11))return 1.8f;
    return 0.0f;
}
inline float smooth(float x) noexcept {x=std::clamp(x,0.f,1.f);return x*x*(3.f-2.f*x);}
// Integrate a smooth velocity envelope approximately to targetDistance if
// the actor can move freely. Retain the native lateral and vertical path.
inline Vec2 scaleBackstepMotion(Vec2 native,Vec2 backwards,float baseline,float targetDistance,float elapsed,float duration) noexcept {
    if(!std::isfinite(native.x)||!std::isfinite(native.y)||elapsed<0||elapsed>=duration||duration<=0||targetDistance<=0)return native;
    const float ramp=std::min(.15f,duration*.3f);
    const float weight=smooth(elapsed/ramp)*smooth((duration-elapsed)/ramp);
    const float component=native.x*backwards.x+native.y*backwards.y;
    const float desired=std::clamp((targetDistance-baseline*ramp)/(duration-ramp),0.f,4.5f);
    const float change=(desired-component)*weight;
    return {native.x+backwards.x*change,native.y+backwards.y*change};
}
} // namespace manualdodging
