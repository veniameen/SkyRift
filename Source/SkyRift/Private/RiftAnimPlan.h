#pragma once
#include "SkyDuel.h"
#include "RiftPresentation.h"

// No engine clock or UE state here. The pilot and the game can exercise the same selector.
namespace rift::anim {
enum Clip {
    None, Stance, Strike1, Strike2, Strike3, Heavy, Charge, Ward, Parry, Cast, Seal, Finisher,
    Victory, Defeat, Slash, Thrust, Crush, Spears, Horizon, Wounded, Recover, Yield,
    WalkFwd, WalkBwd, WalkLeft, WalkRight, RunFwd, RunBwd, RunLeft, RunRight,
    TurnLeft, TurnRight, DashFwd, DashBwd, DashLeft, DashRight, Takeoff, Hover, AirDash,
    Land, HitFront, HitBack, HitLeft, HitRight, Count
};
inline constexpr const char* Names[] = {
    "", "Stance","Strike1","Strike2","Strike3","Heavy","Charge","Ward","Parry","Cast","Seal","Finisher",
    "Victory","Defeat","Slash","Thrust","Crush","Spears","Horizon","Wounded","Recover","Yield",
    "WalkFwd","WalkBwd","WalkLeft","WalkRight","RunFwd","RunBwd","RunLeft","RunRight",
    "TurnLeft","TurnRight","DashFwd","DashBwd","DashLeft","DashRight","Takeoff","Hover","AirDash",
    "Land","HitFront","HitBack","HitLeft","HitRight"
};
static_assert(std::size(Names)==Count);
inline Clip cardinal(Clip first,float forward,float right){
    return Clip(first+(fabsf(forward)>=fabsf(right)?int(forward<0):(right<0?2:3)));
}
// A delayed Q waits in the combat stance too. Neither the gaze nor the
// squeeze depends on how long the player spent aiming at the yielded boss.
inline float awakeningAge(const Duel& g){return g.ult();}
inline constexpr float HeroLead=.108f, BossLead=.142f;
inline float irisLight(float age){
    return sstep(.04f,.19f,age)*sstep(.58f,.33f,age);
}
inline float browSet(float age){
    return sstep(.105f,.245f,age)*sstep(.60f,.37f,age);
}
// Use the pause-aware presentation clock for the parry, counting the
// duel's existing freeze toward the stop rather than freezing twice.
inline constexpr float ParryStop=HeroLead, ParryPeak=8.f/60.f, ParryEnd=ParryPeak+.250f;
inline float braceWeight(float age){
    return sstep(ParryStop,ParryPeak,age)*sstep(ParryEnd,ParryPeak,age);
}
struct Plan {
    bool boss=false, reset=true, air=false, ground=true;
    Clip action=None, hit=None;
    float phase=0, layer=0, recoil=0, hitPhase=0, blend=0;
    float time=0, previousClock=0, dt=0, launch=1, gait=0, motion=0, run=0, lateral=0, forward=0;
    float yaw=0, elevation=0, chestYaw=0, twist=0, pitch=0, bank=0, dip=0;
    float breath=0, exertion=0, sealTime=0;
    float actionClock=-99, actionMix=1, impactClock=-99;
    float intercept=0, compression=0, returnStroke=0;
    float parryStamp=-99, braceClock=-99, brace=0;
    // Presentation only. phase remains the simulation's normalized clip clock.
    float support=0, coil=0, drive=0, samplePhase=0, contempt=0;
    float releaseClock=-99, held=0, guardRelease=1;
    // Smoothed travel in the facing frame. Keep the signs on evasions:
    // velocity alone goes to zero during a dash, and the feet need to
    // follow the *previous* direction as the torso starts to turn.
    float surge=0, slide=0, climb=0, brake=0, landApproach=0, settle=0;
    float trailForward=0, trailRight=0, lastHeight=0;
    // Clip phase is measured from the left plant. The toe that pushes off
    // determines which knee leads a jump. Never swap knees at the apex.
    bool leap=false, leadLeft=true;
    float jumpStamp=-99, jumpAge=0, gather=0, tuck=0, reachDown=0, catchStep=0;
    float sprint=0, spring=0, swingArm=0, prepare=0, readiness=0;
    float previousDrive=0, follow=0, wake=0, sail=0;
    Clip turn=None, dash=None;
    float landingAt=-99, turnAt=-99, dashAt=-99, impact=-99, lastAngle=0;
    V velocity, lean;

    void transfer(const Duel& g,Clip previous){
        const bool duel=g.engaged && !g.over() && !g.revealing() && g.ult()<0;
        const bool planted=duel && (action==None || (action>=Strike1 && action<=Seal)
                                      || (action>=Slash && action<=Horizon));
        const float steady=planted ? (action==Parry ? sstep(1.f,.72f,motion) : sstep(.82f,.12f,motion)) : 0.f;
        if(air || (action>=DashFwd && action<=DashRight))support=0;
        else support=lerp(support,steady,reset ? 1.f : damp(steady>support?14.f:24.f,dt));
        contempt=boss && g.revealing() ? sstep(.10f,.34f,g.cutaway())*sstep(.74f,.46f,g.cutaway()) : 0.f;
        coil=drive=0;
        samplePhase=phase;
        const bool slash=action>=Strike1 && action<=Heavy;
        const bool counter=action>=Slash && action<=Horizon;
        if(slash || counter || action==Finisher){
            // Hold the original contact key for 76 ms on heavy releases. Count
            // existing hit stop toward that budget, never add it a second time.
            const float contact=action==Finisher ? 1.23f/5.88f : .47f;
            const float tail=action==Finisher ? 5.88f : counter ? .51f/.53f : g.strikeTime;
            const float age=action==Finisher ? g.ult()-1.23f : counter ? -g.untill() : (phase-contact)*tail;
            const float beat=action==Heavy || counter || action==Finisher ? .076f : .042f;
            if(age<0 || previous!=action || reset){
                releaseClock=-1;
                held=0;
            }
            // Start the elbow's arc sooner. The old catch-up squeezed most
            // of the reach into one sample at 30 Hz. This ramp stays monotone
            // and rejoins the hit key with zero offset and unit slope.
            if(age<0 && action>=Strike1 && action<=Strike3){
                // Short cuts have only five or six display frames to contact.
                // Let the elbow leave the ribs during the weight transfer.
                // Spend more of the draw on the extension than on the hold.
                samplePhase+=.079f*sstep(.062f,.281f,phase)*sstep(.437f,.281f,phase);
            }else if(age<0 && (slash || counter) && action!=Horizon){
                const float arc=action==Spears ? -.024f : action==Crush ? .017f :
                                  action==Heavy ? .029f : .042f;
                samplePhase+=arc*sstep(.167f,.325f,phase)*sstep(contact,.325f,phase);
            }
            if(age>=0){
                // Crossing the release between draws must not lose that fraction of a frame.
                if(releaseClock<0)releaseClock=g.clock-age;
                const float end=std::min(1.f,contact+.31f/tail);
                held=std::max(held,std::min(age,beat-std::max(0.f,g.clock-releaseClock-age)));
                if(phase<end)samplePhase=lerp(contact,end,sat((age-held)/((end-contact)*tail-held)));
            }
            const float thrust=sstep(-.101f,-.008f,age);
            coil=sstep(-.246f,-.101f,age)*(1.f-thrust);
            drive=thrust*sstep(slash && action!=Heavy ? .218f:.32f,.09f,age);
        }else if(action==Charge){
            coil=sstep(0,.15f,g.t-g.holdAt);
        }else if(action==Cast){
            const float age=g.t-g.castTime;
            coil=sstep(.11f,.27f,age)*sstep(.45f,.34f,age);
            drive=sstep(.34f,.47f,age);
        }else if(action==Ward || action==Parry){
            coil=boss ? sstep(0,.48f,phase) : std::max(sstep(0,.126f,g.t-g.wardAt)*intercept,compression);
            drive=returnStroke;
        }
    }

    void update(const Duel& g,bool enemy,bool restart) {
        const auto dir=enemy?g.ef:g.pf;
        const auto side=cross(dir,Y);
        const auto pos=enemy?g.enemy:g.player;
        const auto target=(enemy?g.player:g.enemy)-pos;
        const auto vel=enemy?g.foeVelocity:g.velocity;
        const float speed=len(vel);
        const float clock=g.state==State::Title?g.clock:g.t+g.elapsed;
        if(restart)*this={};
        reset=restart;
        boss=enemy;
        dt=restart?0:std::clamp(clock-time,0.f,.1f);
        if(g.revealing()&&!restart)dt=std::clamp(g.clock-previousClock,0.f,.1f);
        previousClock=g.clock;
        time=clock;
        leap=!enemy && g.jumping;
        jumpAge=leap ? g.t-g.jumpAt : 0.f;
        if(air&&pos.y<=.01f&&!enemy&&!g.airborne&&!leap)
            landingAt=g.t-g.landAt<.12f ? g.landAt : g.t;
        air=pos.y>.01f||(!enemy&&g.airborne)||(leap && pos.y>0);
        ground=!air;
        launch=(!enemy&&g.airborne)?sat((g.t-g.arrival)/.36f):1.f;
        const float delta=restart?0:deltaAngle(lastAngle,heading(dir))*180/pi;
        lastAngle=heading(dir);
        twist=std::clamp((twist-delta)*expf(-dt*9.f),-38.f,38.f);
        if(speed<.35f&&fabsf(twist)>13&&time-turnAt>=.3f){
            turn=twist<0?TurnRight:TurnLeft;
            turnAt=time;
        }
        if(speed>.4f||air)turn=None;
        const float a=restart?1:damp(10,dt);
        bool reversal=false;
        if(speed>.04f){
            const float along=dot(vel,dir)/speed,across=dot(vel,side)/speed;
            reversal=motion>.10f && forward*along+lateral*across<-.10f;
            forward=along;
            lateral=across;
        }
        motion=lerp(motion,sstep(.1f,1.28f,speed),restart?1:damp(18,dt));
        // Keep the walk at exploration speed. On braking, let the last
        // running stride finish as the movement weight comes down.
        const float jog=!enemy&&!g.engaged ? sstep(2.64f,4.32f,speed) : sstep(1.95f,3.54f,speed);
        run=lerp(run,jog,restart||jog>=run?1.f:damp(15.f,dt));
        // The physics substeps also emit foot sounds and dust. Sampling their
        // clock keeps ankle contacts aligned through acceleration and hit stop.
        gait=fmodf((enemy?g.rivalClock:g.stepClock)/tau,1.f);
        sprint=lerp(sprint,sstep(2.94f,5.52f,speed),restart?1:damp(14,dt));
        swingArm=cosf(tau*(gait-.015f));
        spring=sq(sinf(tau*(gait-.115f)));
        if(leap && jumpStamp!=g.jumpAt){
            jumpStamp=g.jumpAt;
            leadLeft=motion<.25f || gait>=.50f;
        }
        gather=leap?sstep(0,.044f,jumpAge)*sstep(.124f,.055f,jumpAge):0.f;
        reachDown=leap && g.jumpVelocity<0 ? sstep(.77f,.04f,pos.y)*sstep(0,-2.5f,g.jumpVelocity):0.f;
        tuck=leap?sstep(.094f,.29f,jumpAge)*(1.f-.95f*reachDown):0.f;
        const float touch=g.t-landingAt;
        catchStep=!air ? sstep(0,.068f,touch)*sstep(.32f,.11f,touch):0.f;
        const float slow=len(velocity)-speed;
        const auto displacement=enemy ? vel : vel+g.rollDir*(g.dash()*8.62f);
        const float reach=restart?1.f:damp(16.f,dt);
        const float lag=restart?1.f:damp(7.5f,dt);
        surge=lerp(surge,std::clamp(dot(displacement,dir)*.22f,-1.f,1.f),reach);
        slide=lerp(slide,std::clamp(dot(displacement,side)*.22f,-1.f,1.f),reach);
        trailForward=lerp(trailForward,surge,lag);
        trailRight=lerp(trailRight,slide,lag);
        const float rise=enemy ? (dt>.0001f ? (pos.y-lastHeight)/dt : 0.f) : leap ? g.jumpVelocity : g.altitudeVelocity;
        lastHeight=pos.y;
        climb=lerp(climb,std::clamp(rise*.18f,-1.f,1.f),restart?1.f:damp(10.f,dt));
        brake=lerp(brake,sat((std::max(0.f,slow)+.35f*len(vel-velocity))*.30f),reach);
        landApproach=leap ? reachDown : (!enemy && air && !g.airborne) ? sstep(1.75f,.05f,pos.y) : 0.f;
        settle=(!enemy && air && !leap && !g.airborne && g.altitudeVelocity<0) ?
            sstep(.41f,.045f,pos.y)*(1.f-.7f*motion) : 0.f;
        dip=std::clamp(dip*expf(-dt*12)+std::max(0.f,slow)*5.75f*a,0.f,6.f);
        lean=mix(lean,vel-velocity,a);
        velocity=mix(velocity,vel,a);
        pitch=dot(lean,dir)*3.1f;
        bank=dot(lean,side)*3.5f;
        if(air){
            pitch+=dot(vel,dir)*(enemy?3.5f:5.1f);
            bank+=dot(vel,side)*3.3f;
        }
        float aim=deltaAngle(lastAngle,heading(target))*180/pi;
        if(fabsf(aim)>115||g.state==State::Title||g.revealing()||g.ult()>=0)aim=0;
        chestYaw=lerp(chestYaw,yaw*.27f,damp(5,dt));
        yaw=lerp(yaw,std::clamp(aim,-56.f,56.f),damp(11,dt));
        const float tilt=atan2f(target.y+(enemy?-.14f:.14f),std::max(.75f,len(flat(target))))*180/pi;
        elevation=lerp(elevation,std::clamp(tilt,-34.f,37.f),damp(10,dt));
        const float when=enemy?g.hitAt:g.damageAt;
        if(when!=impact){
            const auto from=enemy?-g.foeForce:-g.force;
            hit=cardinal(HitFront,dot(from,dir),dot(from,side));
            impact=when;
            impactClock=g.clock-(g.t-when);
        }
        // Hit stop counts towards the lead. Only the additive flinch waits,
        // never the simulation force, hit marker, particles or contact sound.
        const float lead=enemy?BossLead:HeroLead;
        const float flinch=g.clock-impactClock-lead;
        hitPhase=sat(flinch/.33f);
        recoil=(g.over()||g.revealing()||g.ult()>=0)?0:sstep(0,.026f,flinch)*sstep(1,.7f,hitPhase);
        const Clip previous=action;
        sealTime=.66f*sstep(.175f,presentation::Contact,g.ult());
        intercept=compression=returnStroke=0;
        action=None;phase=0;layer=0;
        if(!enemy && g.parryAt!=parryStamp){
            parryStamp=g.parryAt;
            braceClock=g.clock-(g.t-g.parryAt);
        }
        const float parryAge=g.clock-braceClock;
        // Layer is the fraction of the locomotion pelvis/legs preserved while the upper body acts.
        auto play=[&](Clip clip,float u,float keep=0.f){action=clip;phase=sat(u);layer=keep;};
        const float mobile=air?1.f:motion;
        if(enemy){
            const float age=g.t-g.aiAt;
            if(g.revealing()){
                // Lift out of the hit early enough to register the crooked smile.
                // Continue at the regular Recover key as the game clock resumes.
                play(Recover,.49f*sstep(0,.39f,g.cutaway())+.11f*sstep(.49f,.94f,g.cutaway()));
            }
            else if(g.state==State::Lost)play(Victory,g.elapsed/1.8f,mobile);
            else if(g.dangerous()){
                const Clip attack=g.ai==Intent::Slash?Slash:g.ai==Intent::Crush?Crush:
                    g.ai==Intent::Thrust?Thrust:g.ai==Intent::Spears?Spears:Horizon;
                // Slash and Crush cover ~1 m during wind-up. Keep the final
                // advancing step under the swing, then settle into the keyed hips.
                const float advance=attack==Slash||attack==Crush||attack==Thrust ? motion*.85f : 0.f;
                play(attack,g.enemyAction(),air?1.f:advance);
            }
            else if(g.ai==Intent::Yield)play(Yield,age/1.6f);
            else if(g.ai==Intent::Wounded)play(Wounded,age/std::max(.01f,g.aiEnd-g.aiAt),air?1.f:0.f);
            else if(g.ai==Intent::Recover)play(Recover,.6f+.4f*age/.88f,mobile);
            else if(g.guardUntil>g.t)play(Ward,(g.t-g.guardEnd)/.22f,mobile);
        }else{
            if(g.dashAt!=dashAt){
                dashAt=g.dashAt;
                dash=air?AirDash:cardinal(DashFwd,dot(g.rollDir,dir),dot(g.rollDir,side));
            }
            if(g.state==State::Lost)play(Defeat,g.elapsed/1.4f,air?1.f:0.f);
            else if(g.state==State::Won)play(Victory,g.elapsed/1.8f,mobile);
            else if(g.ult()>=0)play(Finisher,g.ult()/5.88f,mobile);
            else if(g.swing()<1)play(g.heavy?Heavy:Clip(Strike1+std::clamp(g.combo,0,2)),g.swing(),mobile);
            else if(g.t-g.castTime<.48f)play(Cast,(g.t-g.castTime)/.48f,mobile);
            else if(g.t-g.dashAt<.57f)play(dash,(g.t-g.dashAt)/.57f);
            else if(g.t-g.parryAt<.38f)play(Parry,(g.t-g.parryAt)/.38f,sstep(.72f,1.f,mobile));
            // A tap still opens the simulation's .23 s parry window.
            else if(g.guardHeld || g.t-g.wardAt<.23f)play(Ward,(g.t-g.wardAt)/.36f,mobile);
            else if(g.charging)play(Charge,(g.t-g.holdAt)/.72f,mobile);
            else if(leap)play(Takeoff,jumpAge/.36f);
            else if(g.airborne&&g.t-g.arrival<.36f)play(Takeoff,(g.t-g.arrival)/.36f);
            else if(!air&&g.t-landingAt<.46f)play(Land,(g.t-landingAt)/.46f,motion);
            if(action==Ward){
                // React on input. Waiting for Parry here loses the entire lead
                // and then holds a half-raised arm through hit stop.
                const float age=g.t-g.wardAt;
                intercept=sstep(0,.068f,age)*sstep(.36f,.225f,age);
            }else if(action==Parry){
                const float age=g.t-g.parryAt;
                intercept=sstep(.315f,.165f,age);
                // The wrist rebounds first. The rear leg is still carrying
                // weight when the counter starts.
                compression=sstep(ParryStop,ParryPeak,parryAge)*sstep(.235f,ParryPeak,parryAge);
                returnStroke=sstep(ParryPeak,.232f,parryAge)*sstep(ParryEnd,.245f,parryAge);
            }
        }
        if(action==None&&turn!=None&&time-turnAt<.30f)play(turn,(time-turnAt)/.30f);
        if(action==None&&air)play(Hover,fmodf(time/2.4f,1.f));
        transfer(g,previous);
        guardRelease=action==Ward ? 0.f : std::min(1.f,guardRelease+dt);
        const float combat=g.engaged && !g.over() && !g.revealing() && g.ult()<0 ? 1.f:0.f;
        readiness=lerp(readiness,combat,restart?1.f:damp(7.f,dt));
        // Propagate the snap through ribs and wrist on a slower clock.
        // These are driven by simulation time so a frozen hit remains frozen.
        previousDrive=lerp(previousDrive,drive,damp(19,dt));
        follow=lerp(follow,previousDrive,damp(13,dt));
        wake=lerp(wake,follow,damp(11,dt));
        sail=lerp(sail,sat(surge*.8f+fabsf(slide)*.36f+climb*.19f),restart?1.f:damp(9,dt));
        const bool dashMove=(action>=DashFwd&&action<=DashRight)||action==AirDash;
        if(dashMove || g.over() || g.revealing() || g.ult()>=0 || g.damageAt>parryStamp)braceClock=-99;
        brace=braceClock<0 ? 0.f : braceWeight(parryAge);
        blend=previous==action||restart?0.f:action==Parry||dashMove?.046f:
            (action>=Strike1&&action<=Heavy)||action==Ward?.069f:action==None?.145f:.105f;
        if(!boss && previous==Ward && action==Parry) blend=0;
        if(leap && previous!=action && action==Takeoff) blend=.052f;
        if(action==Land && previous!=action) blend=previous==Hover?.142f:.078f;
        if(!restart && dt>0 && ground && reversal && action==None && previous==None)
            blend=.11f;
        // Ease the whole incoming pose (including additives) out of the
        // previous one. Sample the live phase throughout so even the 202 ms
        // light contact arrives on its original key. Gait and root stay live.
        const bool attack=(action>=Strike1 && action<=Charge) || action==Cast ||
            (action>=Slash && action<=Horizon);
        const bool react=action==Wounded || action==Yield || action==Recover ||
            action==Defeat || (boss && action==Ward);
        actionMix=1;
        prepare=0;
        if(attack || react || action==Finisher){
            float age=g.t-g.aiAt;
            if(!boss)age=action==Cast?g.t-g.castTime:action==Charge?g.t-g.holdAt:
                action==Defeat?g.elapsed:action==Finisher?g.ult():g.t-g.slashAt;
            else if(action==Ward)age=g.t-g.guardEnd;
            if(previous!=action || restart)actionClock=g.clock-age;
            const float start=action==Finisher?.175f:lead;
            const float ramp=(!boss&&g.counterShot&&action>=Strike1&&action<=Strike3) ? .036f : boss?.095f:.069f;
            actionMix=sstep(start,start+ramp,g.clock-actionClock);
            // Lead with the eyes as before, but let the fighter shift weight
            // into the rear leg while the old upper-body pose is decaying.
            if(attack)
                prepare=sstep(0,start*.78f,g.clock-actionClock)*(1.f-actionMix);
        }
        if(action==Wounded||action==Yield||action==Defeat||dashMove)recoil*=.25f;
        exertion=std::max(exertion*expf(-dt*.63f),std::max(sat(speed*.17f),std::max(recoil,
            ((action>=Strike1&&action<=Heavy)||g.dangerous()||dashMove)?1.f:0.f)));
        breath+=dt*tau*((enemy?.27f:.225f)+.28f*exertion);
    }
};
}
