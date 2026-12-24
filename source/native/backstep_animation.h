#pragma once
#include <array>
#include <cstdio>
#include <cmath>
#include <cstdint>
namespace manualdodging {
// Native FullBody scope covers layers 0-2. Stock CombatIdle and
// CombatMovement use only the base layer, which must stay alive.
inline constexpr int backstepOverlayLayer=2;
inline constexpr unsigned backstepOverlayFlags(unsigned original) noexcept {
    constexpr unsigned loop=0x2u,repeatLastKey=0x4u,restart=0x100u,fadeOut=0x40000000u;
    return (original&~loop)|repeatLastKey|restart|fadeOut;
}
struct BackstepAnimation final {
    char name[64]{};
    float speed = 1.25f;
    float duration = 0.0f;
    static constexpr float blend = 0.16f;
    unsigned playbackDurationMs() const noexcept {
        return static_cast<unsigned>(std::ceil(static_cast<double>(duration)/speed*1000.0));
    }
    bool valid() const noexcept { return name[0]!=0; }
};
// A successfully started free clip owns its complete authored playback time.
// This is a finite input-edge gate, not a queued action or polling timer.
class BackstepPlayback final {
public:
    void start(std::uintptr_t actor, std::uint64_t now, const BackstepAnimation& clip) noexcept {
        actor_=actor; until_=now+clip.playbackDurationMs();
    }
    bool active(std::uintptr_t actor,std::uint64_t now) const noexcept {
        return actor!=0&&actor==actor_&&now<until_;
    }
    void reset() noexcept {actor_=0;until_=0;}
private:
    std::uintptr_t actor_{};
    std::uint64_t until_{};
};
// Original KCD1 CombatDodge ADB variants only. Missing combinations fail closed.
inline BackstepAnimation selectBackstep(int right, int left, int stance, int zone) noexcept {
    BackstepAnimation a;
    if(stance<0||stance>1) return a;
    // Stock type25 move_back clip durations, indexed by stance*6+zone.
    constexpr std::array<float,12> longDur{1.4f,1.133333f,1.4f,1.2f,1.2f,.866667f,1.133333f,1.3f,1.5f,1.3f,1.133333f,1.5f};
    constexpr std::array<float,12> shortDur{1.1f,1.3f,1.f,1.233333f,1.066667f,1.f,1.133333f,1.133333f,1.233333f,1.166667f,1.066667f,1.166667f};
    constexpr std::array<float,12> shieldDur{1.466667f,0,1.533333f,0,1.5f,1.566667f,1.366667f,1.266667f,1.3f,1.566667f,1.366667f,1.433333f};
    constexpr std::array<float,12> poleDur{0,0,1.233333f,0,1.3f,0,0,1.233333f,0,1.2f,0,0};
    const char* family=nullptr;
    const std::array<float,12>* durations=nullptr;
    if(right==4){family="lngsw";durations=&longDur;a.speed=1.38f;}
    else if(right==7||left==7) {
        if(!((stance==1&&(zone==1||zone==3))||(stance==0&&(zone==2||zone==4)))) return a;
        family="hlbrd";durations=&poleDur;a.speed=1.50f;
    } else if(left==8 && (right==1||right==2||right==3||right==5||right==6)) {
        if(stance==0&&(zone==1||zone==3))return a;
        family="shld";durations=&shieldDur;a.speed=1.50f;
    } else if ((right==1||right==2||right==3||right==5||right==6) && (left==12||left==0||left==11)) {family="shsw";durations=&shortDur;}
    else if(right==12&&left==12) {
        a.duration=stance?1.166667f:1.133333f;
        std::snprintf(a.name,sizeof(a.name),"combat_%cg_dodge_back_nw",stance?'r':'l');
        return a;
    }
    if(!family||!durations||zone<0||zone>5)return a;
    a.duration=(*durations)[static_cast<std::size_t>(stance*6+zone)];
    if(a.duration<=0)return a;
    std::snprintf(a.name,sizeof(a.name),"combat_%cg_z%d_dodge_back_%s",stance?'r':'l',zone,family);
    return a;
}
} // namespace manualdodging
