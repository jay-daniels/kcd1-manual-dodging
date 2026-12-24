#pragma once
#include <cstdint>

namespace manualdodging {
enum class Action { Other, Left, Right, Back, Jump, Block };
enum class Edge { Other, Press, Release, Hold };
// The physical block intent survives a target change. A suppressed press
// cannot become a late automatic block via OnHold; release re-arms it.
class BlockInterlock final {
public:
    bool route(Edge edge,bool dodgeActive) noexcept {
        if(edge==Edge::Release){const bool forward=!suppressed_;reset();return forward;}
        if(edge==Edge::Press || edge==Edge::Hold){
            down_=true;
            if(dodgeActive && !forwarded_)suppressed_=true;
            if(suppressed_ || dodgeActive)return false;
            forwarded_=true;
        }
        return true;
    }
    bool held() const noexcept {return down_;}
    void reset() noexcept {down_=forwarded_=suppressed_=false;}
private:
    bool down_{},forwarded_{},suppressed_{};
};
// A native dodge is identified by the action admitted by our own input,
// not by the PerfectBlock class alone (ordinary blocks share it).
class NativeDodgePlayback final {
public:
    void start(std::uintptr_t actor,std::uintptr_t action) noexcept {actor_=actor;action_=action;}
    bool active(std::uintptr_t actor,std::uintptr_t action) noexcept {
        if(!actor||!action||actor!=actor_||action!=action_){reset();return false;}return true;
    }
    void reset() noexcept {actor_=action_=0;}
private:
    std::uintptr_t actor_{},action_{};
};
struct Result {
    bool forwardOriginal = true;
    Action reactive = Action::Other;
    Edge reactiveEdge = Edge::Other;
    bool freeBackstep = false;
};

// Pure routing policy. The native adapter remains responsible for target validity,
// action-map identity, game thread, and the original reactive dodge timing.
class InputRouter final {
public:
    void reset() noexcept { left_ = right_ = back_ = jump_ = false; pending_ = Action::Other; }
    void cancelPendingReactive() noexcept { pending_=Action::Other; }
    Result route(Action action, Edge edge, bool eligible, bool freeBackstepEnabled = false) noexcept {
        if (!eligible) { reset(); return {}; }
        const bool press = edge == Edge::Press;
        const bool release = edge == Edge::Release;
        if (action == Action::Left || action == Action::Right) {
            if (press || release) (action == Action::Left ? left_ : right_) = press;
            // Do not invoke the native combat-only reactive callback on direction
            // changes. The independent ordinary movement listener is untouched.
            return {false, Action::Other, Edge::Other};
        }
        if (action == Action::Back) {
            if (press || release) back_ = press;
            return {!freeBackstepEnabled, Action::Other, Edge::Other};
        }
        if (action != Action::Jump) return {};
        if (press) {
            if (jump_) return {};
            jump_ = true;
            if (back_) {
                if (freeBackstepEnabled) { pending_=Action::Back; return {false, Action::Back, Edge::Press, true}; }
                return {};
            }
            if (left_ == right_) return {};
            pending_ = left_ ? Action::Left : Action::Right;
            return {true, pending_, Edge::Press};
        }
        if (release) {
            jump_ = false;
            const auto prior = pending_;
            pending_ = Action::Other;
            return {true, prior, prior == Action::Other ? Edge::Other : Edge::Release};
        }
        return {};
    }
private:
    bool left_ = false, right_ = false, back_ = false, jump_ = false;
    Action pending_ = Action::Other;
};
} // namespace manualdodging
