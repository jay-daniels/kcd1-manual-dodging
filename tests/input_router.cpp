#include "../source/native/dodge_input.h"
#include "../source/native/backstep_animation.h"
#include "../source/native/dodge_timing.h"
#include "../source/native/backstep_motion.h"
#include "../source/native/dodge_stamina.h"
#include <limits>
#include <cstring>
#include <cassert>
#include <cstdio>
using namespace manualdodging;
int main() {
    InputRouter r;
    assert(r.route(Action::Left, Edge::Press, false).forwardOriginal);
    assert(r.route(Action::Jump, Edge::Press, false).reactive == Action::Other);
    assert(!r.route(Action::Left, Edge::Press, true).forwardOriginal);
    assert(r.route(Action::Left, Edge::Other, true).reactive == Action::Other);
    auto press = r.route(Action::Jump, Edge::Press, true);
    assert(press.forwardOriginal && press.reactive == Action::Left && press.reactiveEdge == Edge::Press);
    assert(r.route(Action::Jump, Edge::Press, true).reactive == Action::Other);
    assert(!r.route(Action::Left, Edge::Release, true).forwardOriginal);
    auto release = r.route(Action::Jump, Edge::Release, true);
    assert(release.reactive == Action::Left && release.reactiveEdge == Edge::Release);
    r.route(Action::Right, Edge::Press, true);
    assert(r.route(Action::Jump, Edge::Press, true).reactive == Action::Right);
    r.route(Action::Jump, Edge::Release, true);
    r.route(Action::Left, Edge::Press, true);
    assert(r.route(Action::Jump, Edge::Press, true).reactive == Action::Other);
    r.route(Action::Jump, Edge::Release, true);
    r.route(Action::Left, Edge::Release, true);
    r.route(Action::Back, Edge::Press, true);
    assert(r.route(Action::Jump, Edge::Press, true).reactive == Action::Other);
    r.route(Action::Jump, Edge::Release, true);
    assert(r.route(Action::Back, Edge::Release, true).forwardOriginal);
    assert(r.route(Action::Jump, Edge::Press, true).reactive == Action::Right);
    assert(r.route(Action::Jump, Edge::Release, false).reactive == Action::Other);
    assert(r.route(Action::Jump, Edge::Press, true).reactive == Action::Other);
    r.reset();
    assert(r.route(Action::Other, Edge::Press, true).forwardOriginal);
    assert(r.route(Action::Jump, Edge::Press, true).reactive == Action::Other);
    r.reset();
    assert(!r.route(Action::Back, Edge::Press, true, true).forwardOriginal);
    auto back=r.route(Action::Jump, Edge::Press, true, true);assert(back.freeBackstep && back.reactive==Action::Back);
    assert(!r.route(Action::Jump, Edge::Press, true, true).freeBackstep);
    r.route(Action::Jump, Edge::Release, true, true);
    r.route(Action::Left, Edge::Press, true, true);
    assert(r.route(Action::Jump, Edge::Press, true, true).freeBackstep); // Back takes priority over lateral intent.
    r.route(Action::Jump, Edge::Release, true, true);
    r.route(Action::Back, Edge::Release, true, true);
    assert(r.route(Action::Jump, Edge::Press, true, true).reactive == Action::Left);
    r.reset();
    assert(!r.route(Action::Jump, Edge::Press, false, true).freeBackstep);
    for(int st=0;st<2;++st)for(int z=0;z<6;++z){assert(selectBackstep(4,4,st,z).valid());assert(selectBackstep(1,12,st,z).valid());}
    assert(std::strcmp(selectBackstep(4,4,1,5).name,"combat_rg_z5_dodge_back_lngsw")==0);
    assert(std::strcmp(selectBackstep(1,8,0,2).name,"combat_lg_z2_dodge_back_shld")==0);
    assert(!selectBackstep(7,7,0,1).valid());assert(!selectBackstep(9,12,0,1).valid());
    // Keeping Back held and tapping Jump again must remain a new request.
    r.reset(); r.route(Action::Back,Edge::Press,true,true);
    assert(r.route(Action::Jump,Edge::Press,true,true).freeBackstep);
    r.route(Action::Jump,Edge::Release,true,true);
    assert(r.route(Action::Jump,Edge::Press,true,true).freeBackstep);
    const auto shortClip=selectBackstep(1,12,0,5);
    assert(shortClip.valid()&&shortClip.playbackDurationMs()==800);
    static_assert(backstepOverlayLayer==2);
    static_assert(backstepOverlayFlags(0x2u)==0x40000104u);
    static_assert(backstepOverlayFlags(0x800u)==0x40000904u);
    BackstepPlayback playback;
    assert(!playback.active(1,1000));
    playback.start(1,1000,shortClip);
    assert(playback.active(1,1000)&&playback.active(1,1799));
    assert(!playback.active(1,1800)&&!playback.active(2,1200));
    r.cancelPendingReactive(); // Early Space press did not dispatch native Back.
    assert(r.route(Action::Jump,Edge::Release,true,true).reactive==Action::Other);
    assert(r.route(Action::Jump,Edge::Press,true,true).freeBackstep);
    playback.start(1,1800,shortClip);
    assert(playback.active(1,2599)&&!playback.active(1,2600));
    playback.reset(); assert(!playback.active(1,1801));
    const Vec2 originalMotion{0.f,-1.f};const Vec2 backDir{0.f,-1.f};
    assert(backstepTargetDistance(1,12)==1.8f);
    assert(backstepTargetDistance(1,0)==1.8f);
    assert(backstepTargetDistance(1,11)==1.8f);
    assert(backstepTargetDistance(4,4)==1.5f);
    assert(backstepTargetDistance(1,8)==1.2f);
    assert(backstepTargetDistance(7,7)==1.2f);
    assert(selectBackstep(4,4,0,2).speed==1.38f);
    assert(selectBackstep(1,8,0,2).speed==1.50f);
    assert(selectBackstep(7,7,0,2).speed==1.50f);
    assert(selectBackstep(1,12,0,2).speed==1.25f);
    BlockInterlock block;
    assert(block.route(Edge::Press,false)&&block.held());
    assert(block.route(Edge::Release,false)&&!block.held());
    assert(!block.route(Edge::Press,true)&&block.held());
    assert(!block.route(Edge::Hold,true));
    assert(!block.route(Edge::Hold,false)); // No late block without a new press.
    assert(!block.route(Edge::Release,false)&&!block.held());
    assert(block.route(Edge::Press,false)&&block.route(Edge::Release,false));
    NativeDodgePlayback native;
    native.start(1,2); assert(native.active(1,2));
    assert(!native.active(1,3)&&!native.active(1,2));
    assert(scaleBackstepMotion(originalMotion,backDir,1.f,1.8f,.5f,1.f).y<-1.8f);
    assert(scaleBackstepMotion(originalMotion,backDir,1.f,2.5f,1.f,1.f).y==-1.f);
    assert(scaleBackstepMotion(originalMotion,backDir,1.f,2.5f,0.f,1.f).y==-1.f);
    assert(dodgeWindowModifier(1,12)==0.80f);
    assert(dodgeWindowModifier(4,4)==0.72f);
    assert(dodgeWindowModifier(1,8)==0.65f);
    assert(dodgeWindowModifier(7,7)==0.65f);
    assert(dodgeWindowModifier(12,12)==0.0f);
    assert(adjustedDodgeWindow(0.325f,0.5f,6,1,12)==0.4f);
    assert(adjustedDodgeWindow(0.325f,0.5f,7,4,4)==0.36f);
    assert(adjustedDodgeWindow(0.325f,0.5f,4,1,12)==0.325f);
    assert(adjustedDodgeWindow(0.0f,0.5f,6,1,12)==0.0f);
    assert(dodgeCost(DodgeKind::FreeBackstep)==12.f&&dodgeCost(DodgeKind::PerfectDodge)==0.f);
    assert(!canAffordDodge(DodgeKind::FreeBackstep,11.99f));
    assert(canAffordDodge(DodgeKind::FreeBackstep,12.f));
    assert(canAffordDodge(DodgeKind::PerfectDodge,0.f));
    assert(canAffordDodge(DodgeKind::FreeBackstep,0.f,false));
    assert(!validStamina(std::numeric_limits<float>::quiet_NaN()));
    assert(!canAffordDodge(DodgeKind::FreeBackstep,std::numeric_limits<float>::quiet_NaN()));
    assert(canAffordDodge(DodgeKind::FreeBackstep,std::numeric_limits<float>::quiet_NaN(),false));
    assert(canAffordDodge(DodgeKind::PerfectDodge,std::numeric_limits<float>::quiet_NaN()));
    assert(remainingDodgeCost(DodgeKind::FreeBackstep,110.f,110.f)==12.f);
    assert(remainingDodgeCost(DodgeKind::FreeBackstep,110.f,110.f,false)==0.f);
    assert(remainingDodgeCost(DodgeKind::PerfectDodge,110.f,110.f)==0.f);
    assert(remainingDodgeCost(DodgeKind::PerfectDodge,110.f,108.f)==0.f);
    assert(remainingDodgeCost(DodgeKind::FreeBackstep,12.f,4.f)==4.f);
    std::puts("PASS: input routing, timing, movement, stamina affordability and native-cost accounting");
}
