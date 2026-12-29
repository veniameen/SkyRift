#pragma once
#include <algorithm>
#include <cmath>
#include <string>

// Right-handed Y-up bind space. Intrinsic YXZ rotations are in radians.
// Include after rift::V. The rig pivots and lengths are authored in Art/Warriors/forge.mjs.
namespace rift {

// World-space landmarks from the current evaluated mesh. Metres, same axes as the duel.
struct FighterSockets {
    V right, left, head, eyes;
    Basis axes;
    bool valid=false;
};

struct Pose {
    float time, attack, dash, guard, hurt, charge, release, drift;
    int combo;
    bool enemy;
    float gait=0, motion=0, travel=0, crouch=0, sink=0, yaw=0, down=0, strain=0, airborne=0, channel=0, lift=0;
};

namespace pose_detail {
inline float curve(float t, float lo, float hi) {
    const float x = std::clamp((t-lo)/(hi-lo), 0.f, 1.f);
    return x*x*(3.f-2.f*x);
}
inline V blend(V a, V b, float w) {
    return {a.x+(b.x-a.x)*w, a.y+(b.y-a.y)*w, a.z+(b.z-a.z)*w};
}

// Wind up slowly, accelerate into contact, then let the wrist and fabric finish the arc.
// Lead with the pelvis. Contact coincides with the gameplay event at 47% of a strike.
inline V bladeArc(V neutral, V ready, V hit, V follow, float progress, float delay) {
    const float t = progress - delay;
    V pose = blend(neutral, ready, curve(t, -delay, .255f));
    // Cubic Hermite with a shared tangent at contact: the fist does not ease to a halt on the hit.
    if (t >= .255f) {
        const bool entering = t < .47f;
        const float span = entering ? .215f : .185f;
        const float u = std::clamp((t-(entering?.255f:.47f))/span,0.f,1.f);
        pose = blend(entering?ready:hit, entering?hit:follow, u*u*(3.f-2.f*u));
        const float correction = 2.8f * span * u * (1.f-u) * (entering?-u:(1.f-u));
        pose.x += correction*(follow.x-ready.x);
        pose.y += correction*(follow.y-ready.y);
        pose.z += correction*(follow.z-ready.z);
    }
    // The next queued attack may enter at 87%, so most of the recovery must
    // have happened before that point. Let the cloth continue its own motion.
    return blend(pose, neutral, curve(progress, .625f+.5f*delay, .917f));
}
}

inline V rotation(const std::string& bone, const Pose& a) {
    using namespace pose_detail;
    const bool boss = a.enemy;
    const float t = a.time + (boss ? 1.83f : 0.f);
    const float breath = std::sin(t*(boss ? 1.85f : 2.24f));
    const float floatCycle = std::sin(2.78f*t + .86f);
    const float drift = std::clamp(a.drift, -1.f, 1.f);
    const bool left = !bone.empty() && bone.back() == 'L';
    const float s = left ? 1.f : -1.f;
    const float p = a.attack;
    const bool striking = p > 0.f && p < 1.f;
    const bool middle = a.combo == 1;
    const bool heavy = a.combo == 2;
    const float dir = middle ? -1.f : 1.f;
    const bool attackingSide = left == middle;
    const float stride = s*cosf(a.gait)*a.motion;
    const float k = boss ? 1.f : 0.f;

    // Priority is explicit so overlapping hit, dash and ultimate states fade cleanly.
    auto finish = [&](V base, V dash, V parry, V recoil, V overhead, V cut) {
        V v = blend(base, dash, a.dash);
        if(!boss&&a.channel>0){
            if(bone.starts_with("upperArm"))v=blend(v,left?V{-1.14f,.2f,.37f}:V{-.64f,-.21f,-.53f},a.channel);
            if(bone.starts_with("forearm"))v=blend(v,left?V{-.47f,.2f,.19f}:V{-1.78f,-.21f,.31f},a.channel);
            if(bone=="chest")v=blend(v,{.035f,-.31f,-.11f},a.channel);
        }
        // For the enemy the ward weight drives the summoning gesture before a volley.
        const float raised = boss ? curve(a.guard,0.f,.7f) : a.guard;
        const float ward = raised*(striking ? 1.f-curve(p,0.f,.36f)+curve(p,.69f,1.f) : 1.f);
        v = blend(v, parry, ward);
        v = blend(v, recoil, a.hurt);
        const float total = a.charge + a.release;
        if (total <= 0.f) return v;
        // Keep both wrists aligned during the handover from charge to cut.
        const float arc = a.release/total;
        V twoHands = blend(overhead, cut, arc);
        if (bone == "upperArmL" || bone == "upperArmR")
            twoHands.z += s*(.22f*arc*(1.f-arc) + .61f*total*(1.f-std::min(total,1.f)));
        return blend(v, twoHands, std::min(1.f,total));
    };

    if (bone == "hips") {
        return {0.f, .085f*cosf(a.gait)*a.motion-.087f*a.crouch,0.f};
    }
    if (bone == "chest") {
        V q{.015f+.09f*a.crouch+.1f*a.travel+.026f*breath+.51f*a.down,-.18f*a.crouch+.13f*k+.09f*a.motion*sinf(a.gait)+.024f*floatCycle,-.14f*drift-.12f*a.down};
        if (striking) q = bladeArc(q,
            {heavy?-.28f:-.07f, -.48f*dir, -.18f*dir},
            {.312f, .565f*dir+.087f*a.crouch, .075f*dir},
            {heavy?.42f:(middle?-.09f:.21f), .71f*dir, .2f*dir}, p, -.018f);
        return finish(q, {.41f,-.35f,-.25f*drift}, {.17f-.22f*k,.13f-.26f*k,.065f}, {-.34f,.23f,-.045f},
                         {-.28f,-.05f,.04f}, {.42f,.08f,.075f});
    }
    if (bone == "head") {
        V q{-.015f-.08f*a.crouch-.12f*a.travel-.028f*breath+.41f*a.down, a.yaw+.235f*a.crouch-.13f*k-.027f*floatCycle, .025f+.09f*drift};
        if (striking) q = bladeArc(q,
            {heavy?-.04f:.18f, .64f*dir, .12f*dir},
            {-.331f,-.688f*dir,-.07f*dir},
            {heavy?-.42f:-.2f,-.81f*dir,-.17f*dir}, p, -.035f);
        return finish(q, {-.85f,.48f,.19f*drift}, {.04f+.13f*k,.05f,.01f}, {-.29f,-.32f,.11f},
                         {-.24f,.03f,-.03f}, {-.46f,-.2f,-.11f});
    }

    if (bone == "upperArmL" || bone == "upperArmR") {
        V q = left ? V{-.44f+.65f*k,.17f-.31f*k,.42f+.18f*k}
                   : V{.36f,-.16f,-.37f-.25f*k};
        q.x += .093f*stride;
        q.z += s*(.08f*breath + .08f*std::abs(drift));
        // Take off from the actual locomotion pose and return to it. Replacing
        // the arm only outside the strike would pop the hand at both endpoints.
        q=blend({.085f-.39f*stride,.04f*s,.19f*s},q,a.crouch*.79f);
        q.x+=a.motion*.26f*stride;
        if (striking && attackingSide) {
            if (heavy) q = bladeArc(q, {-2.29f,-.03f,-.43f}, {-2.005f,-.32f,-.09f},
                                    {-.81f,.08f,-.14f}, p, 0.f);
            else q = bladeArc(q,
                {middle?-.39f:-1.55f,.08f*dir,.97f*s},
                {middle?-1.865f:-1.995f,-.25f*dir,.13f*s},
                {middle?-2.11f:-1.13f,.49f*dir,.095f*s}, p, 0.f);
        } else if (striking) {
            q = bladeArc(q, {-.97f,-.17f*s,.28f*s}, {.58f,-.16f*s,.7f*s},
                         {.91f,-.16f*s,.85f*s}, p, -.018f);
        }
        return finish(q,
            left ? V{-.7f,.28f,.42f} : V{.59f,-.32f,-.49f},
            boss ? V{(left?-1.65f:-2.09f)+.1f*stride,.18f*s,(left?1.18f:-.94f)}
                 : V{(left?-1.23f:-1.04f)+.065f*stride,-.48f*s,.42f*s},
            {.02f+.62f*s,-.2f*s,1.05f*s},
            {-2.61f,-.54f*s,.098f*s},
            {-1.91f,-.455f*s,.16f*s});
    }
    if (bone == "forearmL" || bone == "forearmR") {
        V q{left?-1.06f+.54f*k:-1.39f+.83f*k,-s*.14f,-s*(.22f-.13f*k)};
        q.x += .095f*floatCycle;
        q=blend({-.16f-.38f*a.motion,0,0},q,a.crouch*.77f);
        if (striking && attackingSide)
            q = bladeArc(q,
                {heavy?-.61f:(middle?-.34f:-.65f), .03f, .15f*s},
                {-.08f,-.09f*s,-.075f*s},
                {heavy?-.18f:-.47f,-.19f*s,-.16f*s}, p, .006f);
        else if (striking)
            q = bladeArc(q, {-.84f,-.2f*s,-.31f*s}, {-1.47f,-.33f*s,-.37f*s},
                         {-1.09f,-.25f*s,-.24f*s}, p, -.016f);
        return finish(q, {left?-1.38f:-.35f,-.08f*s,-.17f*s}, boss ? V{-.32f-.08f*stride,-.09f*s,-.12f*s}
                                                             : V{-.97f-.04f*breath,-.15f*s,-.19f*s},
                         {-.51f,-.3f*s,-.06f*s}, {-.29f,-.17f*s,-.24f*s},
                         {-.17f,-.07f*s,-.07f*s});
    }
    if (bone == "handL" || bone == "handR") {
        V q{-.056f+.05f*breath,-.31f*s,-.03f*s};
        if (striking && attackingSide)
            q = bladeArc(q, {-.28f,.2f*s,.33f*s}, {.08f,-.19f*s,-.11f*s},
                         {.41f,-.5f*s,-.33f*s}, p, .024f);
        return finish(q, {.02f,.03f,-.11f*s}, {-.22f,-.82f*s,.25f*s-.46f*s*k},
                         {.28f,-.16f*s,-.03f*s}, {-.24f,-.16f*s,-.23f*s},
                         {.25f,-.37f*s,-.04f*s});
    }
    if(bone.starts_with("thigh")||bone.starts_with("shin")||bone.starts_with("foot")){
        // Solve the two link leg for a planted boot. The swing foot lifts on the return only.
        const float pulse=std::max(0.f,s*sinf(a.gait));
        const float lift=pulse*pulse*(.101f+.102f*a.motion)*a.motion;
        const float z=(.048f+.073f*a.crouch)*(1-a.motion)*s-.292f*s*cosf(a.gait)*a.travel-.075f*s*a.down;
        const float x=s*(.034f+.04f*a.crouch+.12f*a.dash)-.236f*s*cosf(a.gait)*a.drift;
        const float y=.90f-a.sink-lift;
        const float r=std::clamp(sqrtf(y*y+z*z+x*x),.12f,.89998f);
        const float bend=acosf(std::clamp((r*r-.46f*.46f-.44f*.44f)/(.92f*.44f),-1.f,1.f));
        const float tilt=atan2f(x,y);
        const float forward=-atan2f(z,sqrtf(x*x+y*y))-atan2f(.44f*sinf(bend),.46f+.44f*cosf(bend));
        if(bone.starts_with("thigh"))return blend({forward,0,tilt},{left?-.79f:.18f,.12f*s,.24f*s},a.airborne);
        if(bone.starts_with("shin"))return blend({bend,0,0},{left?1.18f:.52f,0,0},a.airborne);
        return blend({-forward-bend+lift*.84f,s*.103f,-tilt},{.48f,.1f*s,0},a.airborne);
    }

    // Follow-through. Each attachment moves out of phase with its driver.
    // These are analytic waves, so pausing or seeking does not accumulate a simulation error.
    const float wake = striking ? curve(p,.25f,.63f)*(1.f-curve(p,.68f,1.f)) : 0.f;
    const float prep = striking ? curve(p,0.f,.29f)*(1.f-curve(p,.31f,.57f)) : 0.f;
    const float whorl = (prep-wake)*dir;
    const float flow = std::sin(4.09f*t+1.03f*s);
    const float surge = a.dash+.69f*a.motion+.58f*wake+.5f*a.charge+.68f*a.release+.55f*a.guard*k;
    if (bone == "robeL" || bone == "robeR") {
        return {.26f+.093f*flow+.21f*surge+.185f*a.hurt+.11f*k,
                -.093f*s-.09f*stride-.25f*drift+.24f*whorl,
                .184f*s+.087f*stride+.08f*drift+.075f*s*surge};
    }
    if (bone == "sashL" || bone == "sashR") {
        return {.145f+.137f*flow+.15f*prep-.33f*a.dash+.34f*a.hurt+.43f*a.charge-.16f*a.release,
                -.12f*s-.15f*floatCycle-.24f*drift+.42f*whorl,
                .088f*s+.17f*stride+.13f*drift-.13f*whorl};
    }
    if (bone == "hair") {
        return {std::lerp(.14f+.060f*std::sin(3.79f*t)+.26f*surge-.085f*a.motion+.53f*a.hurt+.29f*a.charge,.035f+.042f*std::sin(4.09f*t),a.lift),
                -.11f*floatCycle-.29f*drift+.21f*whorl, .063f*breath+.085f*whorl};
    }
    if (bone == "hairTip") {
        return {std::lerp(.087f+.117f*std::sin(4.48f*t-1.42f)+.14f*surge+.17f*a.hurt,-.065f+.08f*std::sin(3.8f*t),a.lift),
                -.13f*breath-.18f*drift+.27f*whorl, .13f*floatCycle+.13f*drift+.18f*whorl};
    }
    return {0.f,0.f,0.f};
}

inline Pose bodyPose(const Duel& g,bool enemy) {
    bool intro=g.state==State::Title;
    float power=enemy?(g.ai==Intent::Spears?sstep(1.33f,.34f,g.untill()):sstep(0,.28f,g.guardUntil-g.t)*.61f):g.guard();
    float clip=enemy?g.enemyAction():g.swing()<1?g.swing():-1;
    float pain=enemy?sstep(.32f,0,g.t-g.hitAt):g.hurt();
    float down=enemy?(g.ai==Intent::Yield?sstep(0,.68f,g.t-g.aiAt):g.ai==Intent::Wounded?sstep(0,.34f,g.t-g.aiAt)*sstep(0,.4f,g.aiEnd-g.t):0):g.hp<=0?sstep(0,.85f,g.elapsed):0;
    float motion=sat((enemy?g.bossSpeed:g.speed)*.32f);
    float crouch=g.engaged?sstep(0,.45f,g.t-g.engageAt):0;
    Pose a{intro?g.clock:g.t+g.elapsed,clip,enemy?0.f:g.dash(),power,pain,enemy?0.f:g.charge(),enemy?0.f:g.release(),std::clamp(enemy?g.bossLean:g.lean,-1.f,1.f),enemy?g.ai==Intent::Crush?2:g.attack%2:g.heavy?2:g.combo,enemy};
    a.gait=enemy?g.rivalClock:g.stepClock;
    a.motion=motion;a.travel=std::clamp(enemy?g.bossAdvance:g.advance,-1.f,1.f);
    a.channel=enemy?0:sat(g.drawStrength()+sstep(.51f,.31f,g.t-g.castTime));
    a.airborne=enemy?sstep(0,1.3f,g.enemy.y):sstep(0,1.3f,g.player.y);
    a.lift=enemy?g.phase2?sstep(1.7f,.19f,g.t-g.ascentTime):0:
        std::max(sstep(.33f,6.f,g.altitudeVelocity),g.engaged?sstep(-.22f,-.79f,g.pitch)*.86f:0.f);
    a.crouch=crouch;a.down=down;
    a.sink=.023f+.047f*crouch+.036f*motion+.035f*motion*cosf(a.gait*2)+a.dash*.184f+.042f*pain+.32f*down;
    if(!enemy&&!g.locked)a.yaw=std::clamp(deltaAngle(heading(g.pf),g.yaw)*-.68f,-.41f,.41f);
    return a;
}
} // namespace rift
