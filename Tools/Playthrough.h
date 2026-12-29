#pragma once
#include "SkyDuel.h"
namespace rift {
// Driver for offline comparison runs only. It samples the same input methods as a real player.
struct Playthrough {
    float release=-1,delay=-1,wardUntil=-1,dashAgain=-1,final=-1,castAgain=-1;
    int shots=0;
    bool rose=false;
    unsigned action(const Duel& g,int i,int hz,bool miss,float& dx,float& dy){
        if(i<0)return 0;
        if(!i)return Go;
        if(miss&&i==int(std::lround(30.47*hz)))return Retry;
        if(g.over()||g.ult()>=0||g.t<.85f)return 0;
        if(!g.engaged)return Up;
        if(miss)return 0;
        unsigned keys=0;
        V focus=g.enemy+Y*1.16f-g.eyeFocus;
        float range=len(flat(focus));
        focus+=g.foeVelocity*std::min(.21f,range/34.f);
        float lateral=(g.shoulder()+.12f*g.drawStrength())/std::max(.97f,range);
        float bias=asinf(std::clamp(lateral,0.f,.85f));
        float angle=heading(focus)-bias;
        float tilt=atan2f(-focus.y+.37f*g.nearby(),std::max(.55f,range*cosf(bias)));
        dx=deltaAngle(g.aimYaw,angle)/.00345f;
        dy=(tilt-g.aimPitch)/.00285f;
        if(g.revealing())return 0;
        if(g.ready()){
            if(final<0)final=g.t+.66f;
            return g.t>final&&g.targetError()<1.45f&&!(g.prev&Rift)?Rift:0;
        }
        if(g.phase2&&!rose&&g.enemy.y>2.42f){keys|=Fly;rose=true;}
        if(rose&&g.airborne){
            if(g.enemy.y-g.player.y>.88f)keys|=Rise;
            if(g.player.y-g.enemy.y>.88f)keys|=Fall;
        }
        if(g.ai==Intent::Horizon&&g.untill()<.76f&&g.untill()>-.06f){
            keys&=~(Rise|Fall);keys|=g.aim.y<8.f?Rise:Fall;
        }
        if(range>(g.phase2?8.23f:4.29f))keys|=Up;
        if(range<2.1f)keys|=Down;
        if(g.phase2&&g.t-g.ascentTime<2.2f)keys|=Right;
        float until=g.untill()+(g.ai==Intent::Spears?.58f:0);
        if(g.ai!=Intent::Horizon&&g.dangerous()&&until>0&&until<.58f){
            if(g.ai==Intent::Crush){
                if(until<.21f&&g.t>dashAgain){dashAgain=g.t+1;keys|=Step;}
                return keys|Left;
            }
            if(until<.159f)wardUntil=g.t+until+.13f;
            return g.t<wardUntil?keys|Ward:keys;
        }
        if(g.t<wardUntil)return keys|Ward;
        if(g.t<4.77f)return keys;
        if(g.t<release)return keys|Blade;
        if(g.spirit>.46f&&g.t-g.castTime>3.32f&&g.swing()>.92f&&g.targetError()<1.34f&&g.t>castAgain){
            castAgain=g.t+.75f;return keys|Magic;
        }
        if(g.t>delay&&g.swing()>.91f&&g.freeze<=0&&g.t-g.damageAt>.31f&&g.stamina>16){
            ++shots;delay=g.t+.68f;
            if(shots%5==1)return keys|Strong;
            release=g.t+(shots%5==4?.55f:.091f);
            if(shots%5==4)delay+=.54f;
            return keys|Blade;
        }
        return keys;
    }
};
}
