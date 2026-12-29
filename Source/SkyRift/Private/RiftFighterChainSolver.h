#pragma once

#include "SkyDuel.h"
#include <span>

// World-space metres in the duel basis (Y up). All history belongs to one anim proxy.
namespace rift::chain {

struct Capsule {
    V a,b,oldA,oldB;
    float radius;
};

struct Stream {
    V wind;               // Relative air velocity, m/s.
    V surface, normal;    // Clothed back plane, zero normal disables it.
    bool extended=false;
    float waist=0.f;      // Shield the top of the garment under the belt.
    bool hem=false;       // Long panels reaching the floor on a deep crouch.
};

struct Fabric {
    float stiffness, damping, gravity, drag, thickness, minCos;
    float travel;  // seconds for the motion impulse to propagate to the tip
    float carry;   // fraction of anchor translation carried by the weave
};
inline constexpr Fabric Hair   {275, 9.5f, 5.2f, 1.42f, .009f, .20f, .290f, .80f};
inline constexpr Fabric Sleeve {440, 12, 7.8f,  .65f, .012f, .52f, .150f, .64f};
inline constexpr Fabric Panel  {320, 10, 7.0f, 1.05f, .016f, .58f, .155f, .55f};
inline constexpr Fabric Train  {242,  9, 6.5f, 1.30f, .016f, .44f, .205f, .62f};
inline constexpr Fabric Cape   {235, 10, 7.3f, 1.22f, .018f, .48f, .275f, .66f};
inline constexpr Fabric Ribbon {260,  9, 6.0f, 1.22f, .010f, .28f, .240f, .74f};

inline V direction(V delta,V fallback)
{
    const float d2 = dot(delta,delta);
    return d2 > 1.e-12f ? delta*(1.f/sqrtf(d2)) : fallback;
}

// Project a unit direction onto a cone. This preserves bone length even at contact.
inline V limit(V d,V axis,float minCos,V preferred)
{
    const float c = dot(axis,d);
    if(c >= minCos) return d;
    if(minCos >= 1.f) return axis;
    V tangent = d-axis*c;
    if(dot(tangent,tangent)<1.e-10f) tangent = preferred-axis*dot(preferred,axis);
    if(dot(tangent,tangent)<1.e-10f) tangent = cross(axis,fabsf(axis.x)<.8f ? X : Y);
    return axis*minCos + unit(tangent)*sqrtf(1.f-minCos*minCos);
}

inline V collide(V origin,V d,V rest,float length,float thickness,
                 std::span<const Capsule> body,float alpha,bool extended=false,bool hem=false)
{
    // At the nearest point of each capsule the contact surface is a sphere.
    // Intersect it with the fixed-length sphere about the joint using the cosine rule.
    for(int pass=0; pass<(extended?5:3); ++pass)
    {
        bool contact=false;
        for(const auto& shape : body)
        {
            const V a=mix(shape.oldA,shape.a,alpha);
            const V ab=mix(shape.oldB,shape.b,alpha)-a;
            // The lower panels span links longer than a calf radius. A tip
            // outside the capsule can still leave the middle inside the knee.
            const int samples=hem?6:3;
            for(int sample=extended?1:samples;sample<=samples;++sample)
            {
            const float reach=sample==samples?length:length*(float(sample)/samples);
            const V tip=origin+d*reach;
            const V centre=a+ab*sat(dot(tip-a,ab)/std::max(1.e-9f,dot(ab,ab)));
            const float radius=shape.radius+thickness;
            if(dot(tip-centre,tip-centre)>=radius*radius) continue;
            const V outward=origin-centre;
            const float distance=len(outward);
            if(distance<1.e-5f) continue;
            const float cosine=(radius*radius-distance*distance-reach*reach)/(2.f*reach*distance);
            d=limit(d,outward*(1.f/distance),cosine,rest);
            contact=true;
            }
        }
        d=limit(d,Y,(thickness-origin.y)/length,rest);
        if(!contact) break;
    }
    return d;
}

struct Point {
    V target, oldTarget; // Animated endpoint before simulation, current and previous frame.
    V p, old;            // Verlet endpoints, one substep apart.
    V flow;              // Relative wind reaching this link.
};

struct Strand {
    Fabric fabric=Ribbon;
    std::vector<Point> points;
    V base;
    V oldSurface, oldNormal;
    float lastStep=0;
    bool ready=false;

    void solve(V anchor,std::span<const Capsule> body,float seconds,bool reset,V outward={},Stream stream={})
    {
        // Never integrate a discontinuity or catch up on time spent off screen.
        reset |= !ready || !std::isfinite(seconds) || seconds<0 || seconds>.15f ||
                 len(anchor-base) > .75f+seconds*15.f;
        if(!reset && seconds<1.e-6f) return;
        const int steps=reset ? 1 : std::max(1,int(ceilf(seconds*120.f-.0001f)));
        const float h=reset ? 0.f : seconds/steps;
        const V speed=reset ? V{} : (anchor-base)*(1.f/seconds);
        const V carry=speed*(h*fabric.carry);
        const float wind=std::min(12.f,len(speed-stream.wind));
        // The leg shields the windward panel, the opposite hem can stream freely.
        // A little outward pressure keeps a pair of flaps from folding into one plane.
        const V drift=unit(stream.wind-speed)*wind;
        const V air=drift+outward*(.12f*wind-.70f*std::min(0.f,dot(drift,outward)));
        // Cascade one low pass per link. The mean delay of (1-a) / a substeps
        // per filter adds up to fabric.travel independently of frame rate and rig density.
        const float linkDelay=fabric.travel/std::max<size_t>(1,points.size());
        const float a=h/(h+linkDelay);
        for(int step=1;step<=steps;++step)
        {
            const float alpha=float(step)/steps;
            const V surface=reset ? stream.surface : mix(oldSurface,stream.surface,alpha);
            const V normal=reset ? stream.normal : unit(mix(oldNormal,stream.normal,alpha));
            V origin=reset ? anchor : mix(base,anchor,alpha);
            V targetStart=origin, offset;
            V flow=air;
            size_t link=0;
            for(auto& q:points)
            {
                ++link;
                q.flow=reset ? V{} : mix(q.flow,flow,a);
                flow=q.flow;
                const V goal=reset ? q.target : mix(q.oldTarget,q.target,alpha);
                const V segment=goal-targetStart;
                const float length=len(segment);
                if(length<.0001f)
                {
                    q.old=q.p=origin;
                    targetStart=goal;
                    continue;
                }
                const V rest=segment*(1.f/length);
                V d=rest;
                if(!reset)
                {
                    // Advect both Verlet samples equally. A fast root change should not
                    // flatten all the leaves against their bend limits in a single frame.
                    q.old+=carry;
                    q.p+=carry;
                    // Shed pressure as soon as the root brakes. The stored strand
                    // momentum now carries the tip through the rest pose.
                    const float speedHere=std::min(wind,len(flow));
                    const float load=sat(speedHere*.12f);
                    const float decay=expf(-(fabric.damping+6.f*load)*h);
                    const float stiffness=fabric.stiffness*(1.f-.25f*load);
                    const float exposed=lerp(1.f,float(link)/points.size(),stream.waist);
                    const V force=-Y*fabric.gravity + flow*(fabric.drag*speedHere*exposed);
                    // Variable-step damped Verlet. Limit injected velocity from brisk body corrections.
                    const V displacement=q.p-q.old;
                    const float dt=std::max(lastStep,len(displacement)/16.f);
                    const V travel=dt>0 ? displacement*(decay*h/dt) : V{};
                    const V predicted=q.p+travel+((goal-q.p)*stiffness+force)*(h*h);
                    d=direction(predicted-origin,rest);
                    // A bend limit relative to the preceding link keeps long pieces from folding back.
                    d=limit(d,direction(rest+offset,rest),.72f,rest);
                    d=limit(d,rest,fabric.minCos,rest);
                }
                const float thickness=fabric.thickness+(stream.extended?.009f:0.f);
                const bool fine=stream.hem && step==steps;
                d=collide(origin,d,rest,length,thickness,body,alpha,stream.extended,fine);
                // In an impossible contact (e.g. pinned inside an elbow) do not flip the joint.
                if(dot(d,rest)<0.f)
                {
                    d=limit(d,rest,0.f,Y);
                    // This angular stop can push the hem back through the
                    // floor when the hips drop faster than the ankle. Keep
                    // the measured link length and solve the contacts last.
                    if(stream.hem)
                        d=collide(origin,d,rest,length,thickness,body,alpha,true,fine);
                }
                // Hair must stay behind the outer yoke and embroidery, not just
                // outside the narrow body capsule. Bound the exit angle when a
                // tilted head brings the root too far forward for a single link.
                if(dot(normal,normal)>.5f)
                {
                    const float gap=dot(surface-origin,normal);
                    d=limit(d,normal,std::min(.93f,gap/length),rest);
                }
                origin=origin+d*length;
                q.old=reset ? origin : q.p;
                q.p=origin;
                offset=d-rest;
                targetStart=goal;
            }
            lastStep=h;
        }
        base=anchor;
        oldSurface=stream.surface;
        oldNormal=stream.normal;
        for(auto& q:points) q.oldTarget=q.target;
        ready=true;
    }
};

} // namespace rift::chain
