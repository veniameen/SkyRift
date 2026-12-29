#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace rift {
constexpr float pi = 3.14159265f, tau = pi*2;
inline float sat(float x){ return std::clamp(x,0.f,1.f); }
inline float lerp(float a,float b,float t){return a+(b-a)*t;}
inline float sstep(float a,float b,float x){ x=sat((x-a)/(b-a));return x*x*(3-2*x); }
inline float sq(float x){return x*x;}
struct V {
    float x=0,y=0,z=0;
    V operator+(V v)const{return{x+v.x,y+v.y,z+v.z};}
    V operator-(V v)const{return{x-v.x,y-v.y,z-v.z};}
    V operator-()const{return{-x,-y,-z};}
    V operator*(float f)const{return{x*f,y*f,z*f};}
    V operator*(V v)const{return{x*v.x,y*v.y,z*v.z};}
    V& operator+=(V v){return *this=*this+v;}
};
constexpr V X{1,0,0}, Y{0,1,0}, Z{0,0,1};
inline float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline float len(V a){return sqrtf(dot(a,a));}
inline V unit(V a){return a*(1.f/std::max(.000001f,len(a)));}
inline V mix(V a,V b,float t){return a+(b-a)*t;}
inline V pair(float angle){return {cosf(angle),0,sinf(angle)};}
inline float rnd(uint32_t n){
    n+=1234567; n^=n>>16; n*=0x7feb352du; n^=n>>15; n*=0x846ca68bu; n^=n>>16;
    return (n & 0x00ffffff) / 16777216.f;
}
struct Basis {
    V x=X,y=Y,z=Z;
    V operator*(V p)const{return x*p.x+y*p.y+z*p.z;}
    Basis operator*(Basis b)const{return {*this*b.x,*this*b.y,*this*b.z};}
};
inline Basis rot(V a) {
    float u=cosf(a.x),v=sinf(a.x),c=cosf(a.y),s=sinf(a.y),l=cosf(a.z),r=sinf(a.z);
    return Basis{{c,0,-s},Y,{s,0,c}}*Basis{X,{0,u,v},{0,-v,u}}*Basis{{l,r,0},{-r,l,0},Z};
}
inline V flat(V v){return {v.x,0,v.z};}
inline float strideLength(float speed){return lerp(1.77f,2.52f+.65f*sstep(3.55f,5.7f,speed),sstep(1.95f,3.54f,speed));}
inline float damp(float rate,float dt){return 1.f-expf(-rate*dt);}
inline float heading(V d){return atan2f(d.x,-d.z);}
inline float deltaAngle(float a,float b){return remainderf(b-a,tau);}
inline V front(float yaw){return {sinf(yaw),0,-cosf(yaw)};}
inline V turn(V a,V b,float dt,float limit){
    return front(heading(a)+std::clamp(deltaAngle(heading(a),heading(b)),-limit*dt,limit*dt));
}
enum Key: unsigned { Up=1, Left=2, Down=4, Right=8, Step=16, Blade=32, Ward=64, Rift=128, Go=256, Pause=512, Retry=1024, Hide=2048, Strong=4096, Lock=8192, Sprint=16384, CamLeft=32768, CamRight=65536, CamUp=131072, CamDown=262144, Magic=524288, Fly=1048576, Rise=2097152, Fall=4194304 };
enum class State { Title,Fight,Won,Lost };
enum Cue { Wind,Dash,Hit1,Hit2,Cut,Cast,Shot,Hurt,Parry,Ready,Charge,Tear,Break,Win,Lose,FootL,FootR,Cloth,Draw,Swing,Heavy,Clash,Scrape,Sparks,Guard,Stagger,Finish,Land };
enum class Intent { Idle, Pursue, Circle, Slash, Thrust, Crush, Spears, Recover, Wounded, Yield, Horizon };
enum class FX { Slice,Bloodless,Guarded,Deflect,Dust,Ground,Arc,Storm,Foot,Exhaust,Muzzle,WaveCast };
struct Burst { V pos,dir; float at; FX kind; };
struct Bolt {V start,end;float at; bool resolved;};
struct Dart {V origin,dir,point;float at;bool empowered,reflected,done;};
struct Duel {
    State state=State::Title;
    Intent ai=Intent::Idle;
    bool paused=false,hide=false,engaged=false,locked=false,broken=false,phase2=false;
    bool airborne=false,charging=false;
    bool jumping=false;
    float jumpAt=-99,jumpVelocity=0,landAt=-99,jumpQueuedUntil=-99;
    bool guardHeld=false,blow=false,heavy=false;
    float t=0,clock=0,elapsed=0,hp=100,seal=100,poise=0,stamina=100,spirit=0;
    float hitAt=-99,parryAt=-99,damageAt=-99,blockAt=-99,dashAt=-99,wardAt=-99;
    float slashAt=-99,castTime=-99,ultAt=9999,denyAt=-99,evadeAt=-99,engageAt=-99;
    float guardWeight=0,comboWindow=-1,exhausted=-1,openUntil=-1,recovery=0,aiAt=0,aiEnd=0;
    float aiWind=0,aiHit=0,stepClock=0,rivalClock=0;
    float aimYaw=0,aimPitch=.043f,yaw=0,pitch=.043f,zoom=4.2f;
    float lean=0,bossLean=0,advance=0,bossAdvance=0,dashSign=0,speed=0,bossSpeed=0;
    float spentAt=-99,retort=-99,freeze=0,focusAt=-99,bossStab=-99,guardUntil=0,energyAt=-99;
    float strikeTime=.52f,queuedUntil=-1,switchAt=-99,guardEnd=-1,startClock=0,stepGate=-99;
    int attack=0,combo=-1,hits=0,parries=0,dodges=0,moons=0,defended=0,lastFoot=-1;
    unsigned prev=0,queued=0;
    V player{0,0,9.25f},enemy{0,0,-5.7f},pf{0,0,-1},ef{0,0,1};
    V move,enemyMove,velocity,foeVelocity,rollDir,force,foeForce,aim,blowDir;
    float altitude=0,altitudeVelocity=0,rivalHeight=0,ascentTime=-99,holdAt=-99,arrival=-99,lotusAt=-99,novaAt=-99,missAt=-99;
    float rallyAt=-99;
    // A real dodge allows a light attack to cut the recovery short.
    // The shot still goes through the reticle, never toward an auto-hit.
    bool counterShot=false;
    float returnAt=-99;
    bool sidestepped()const{return evadeAt>dashAt && evadeAt<dashAt+.37f && t<retort;}
    void bufferBlade(unsigned key){
        queued=key;
        // A release at the start of the dodge must survive its recovery.
        queuedUntil=std::max(t+.21f,dashAt+.51f);
    }
    int fired=0,misses=0,skyMoves=0;
    float waveDepth=0;
    V waveOrigin,waveFacing;
    float wavePosition()const{return waveDepth*(1-untill()/.28f);}
    bool inSweep()const{return ai==Intent::Horizon&&untill()<.28f&&untill()>-.43f;}
    V lotus,freeDir,shotOrigin,aimed,finalDir,heroHand;
    V eyeFocus{0,1.54f,9.25f};
    std::vector<Dart> darts;
    std::vector<Burst> bursts;
    std::vector<Bolt> bolts;
    std::vector<Cue> cues;
    float ult()const{return t-ultAt;}
    bool over()const{return state==State::Won||state==State::Lost;}
    bool ready()const{return ai==Intent::Yield&&ult()<0&&!over();}
    bool moonReady()const{return broken&&moons<2;}
    float swing()const{return (t-slashAt)/strikeTime;}
    float dash()const{return sstep(0,.084f,t-dashAt)*sstep(.57f,.36f,t-dashAt);}
    float guard()const{return guardWeight;}
    float hurt()const{return sstep(.41f,0,t-damageAt);}
    float charge()const{return sstep(0,.84f,ult())*sstep(1.33f,1.09f,ult());}
    float release()const{return sstep(1.12f,1.39f,ult())*sstep(2.45f,1.72f,ult());}
    float distance()const{return len(enemy-player);}
    V facing()const{return pf;}
    float flying()const{return sstep(0,.84f,player.y);}
    float cutaway()const{return clock-rallyAt;}
    bool revealing()const{return cutaway()<.94f&&!paused&&!over();}
    float drawStrength()const{return charging?sstep(0,.72f,t-holdAt):0;}
    V ray()const{return front(yaw)*cosf(pitch)-Y*sinf(pitch);}
    float nearby()const{return sstep(4.35f,1.52f,len(flat(enemy-player)));}
    float shoulder()const{return (.79f+.51f*nearby())*std::clamp(len(flat(enemy-player))/1.86f,.45f,1.f);}
    V camera()const{
        V side=cross(front(yaw),Y);
        V c=eyeFocus+side*(shoulder()+.12f*drawStrength())-ray()*zoom+Y*(.37f*nearby());
        c.y=std::max(.43f,c.y);
        return c;
    }
    V reticle()const{
        V c=camera(),v=ray();
        float depth=std::max(zoom+.27f,dot(enemy+Y*1.16f-c,v));
        return c+v*depth;
    }
    float targetError()const{return len(reticle()-enemy-Y*1.16f);}
    bool lined()const{return targetError()<1.07f;}
    void fire(bool power,bool reflect=false){
        V from=player+Y*1.32f+pf*.38f+cross(pf,Y)*.31f;
        V end=reflect?enemy+Y*1.16f:reticle();
        V d=unit(end-from);
        if(!reflect&&!engaged)beginDuel();
        darts.push_back({from,d,from,t,power,reflect,false});++fired;
        cues.push_back(reflect?Parry:power?Heavy:Shot);
        burst(from,FX::Muzzle,d);
    }
    void missiles(float dt){
        for(auto& dart:darts){
            if(dart.done)continue;
            V old=dart.point;
            V stride=dart.dir*(dt*(dart.empowered?29:37));
            dart.point+=stride;
            V goal=enemy+Y*1.12f;
            V closest=old+stride*sat(dot(goal-old,stride)/std::max(.000001f,dot(stride,stride)));
            V miss=goal-closest; miss.y*=.63f;
            if(len(miss)<(dart.empowered?.92f:.63f)){
                dart.done=true;
                wound(dart.reflected?8.f:dart.empowered?7.8f:4.3f,unit(flat(dart.dir)),dart.empowered);
            }else if(dart.point.y<.03f||t-dart.at>1.17f||len(flat(dart.point))>20){
                if(dart.point.y<.03f)burst(dart.point,FX::Dust,dart.dir);
                dart.done=true;++misses;
            }
        }
        std::erase_if(darts,[](auto& d){return d.done;});
    }
    void positions(){eyeFocus=player+Y*1.54f;}
    bool dangerous()const{return ai==Intent::Slash||ai==Intent::Crush||ai==Intent::Thrust||ai==Intent::Spears||ai==Intent::Horizon;}
    float untill()const{return dangerous()?aiHit-t:99;}
    float enemyAction()const{
        if(!dangerous())return -1;
        return sat((t-aiAt)/std::max(.1f,aiHit-aiAt))*.47f+.53f*sat((t-aiHit)/.51f);
    }
    void burst(V p,FX what,V dir=Y){bursts.push_back({p,dir,t,what});}
    void look(float dx,float dy){
        if(state!=State::Fight||paused||ult()>=0||revealing())return;
        if(locked&&(fabsf(dx)>1||fabsf(dy)>1))locked=false;
        if(!locked)aimYaw+=std::clamp(dx,-200.f,200.f)*.00345f;
        aimPitch=std::clamp(aimPitch+std::clamp(dy,-200.f,200.f)*.00285f,-1.10f,1.02f);
    }
    void spend(float n){stamina=std::max(0.f,stamina-n);spentAt=t;}
    void stance(Intent next,float duration){
        ai=next;aiAt=t;aiEnd=t+duration;blow=false;
        if(dangerous()){
            aiWind=duration;aiHit=t+duration;
            aiEnd=aiHit+(ai==Intent::Crush?1.32f:ai==Intent::Spears?1.04f:.79f);
            aim=player;blowDir=ef;
            cues.push_back(ai==Intent::Spears?Cast:(ai==Intent::Crush||ai==Intent::Horizon)?Scrape:Cloth);
        }
    }
    void wound(float amount,V direction,bool hard){
        if(ai==Intent::Yield||ult()>=0||!engaged)return;
        bool riposte=t<retort;
        bool blocks=!dangerous()&&ai!=Intent::Wounded&&ai!=Intent::Recover&&
                dot(ef,-direction)>.44f&&attack>0&&t-guardEnd>.28f;
        if(blocks&&!riposte&&!hard){
            guardUntil=t+.39f;guardEnd=t;poise+=17;defended++;
            cues.push_back(Clash);burst(enemy+Y*1.28f+ef*.49f,FX::Guarded,ef);
            force+=-direction*1.6f;
        }else{
            float bonus=riposte?1.66f:ai==Intent::Wounded?1.28f:1;
            seal=std::max(0.f,seal-amount*bonus*.57f);++hits;hitAt=t;retort=-1;
            poise+=hard?27:13;
            spirit=sat(spirit+(hard?.24f:.12f));
            burst(enemy+Y*(hard?1.32f:1.04f)-direction*.22f,hard?FX::Arc:FX::Slice,direction);
            cues.push_back(hard?Hit2:Hit1);foeForce+=direction*(hard?4.7f:1.7f);
            freeze=std::max(freeze,hard?.074f:.042f);
            if(hard)burst(enemy+Y*.1f,FX::Dust,direction);
        }
        if(seal<=0){
            stance(Intent::Yield,1e4f);bolts.clear();poise=100;cues.push_back(Ready);
            foeForce=direction*4.8f;return;
        }
        if(seal<55&&!phase2){
            phase2=true;switchAt=t;ascentTime=t;rallyAt=clock;stance(Intent::Recover,.88f);
            foeForce=direction*11;poise=0;cues.push_back(Charge);burst(enemy,FX::Storm,ef);
        }else if(poise>=100&&ai!=Intent::Wounded){
            poise=0;stance(Intent::Wounded,1.52f);cues.push_back(Stagger);burst(enemy+Y*.47f,FX::Ground,direction);
        }
    }
    void suffer(float amount,V direction,bool unblockable){
        if(over()||ready()||ult()>=0||t-damageAt<.43f||t-parryAt<.2f||t-blockAt<.21f)return;
        float age=t-dashAt;
        if(age>.032f&&age<.37f){
            if(t-evadeAt>.43f){++dodges;evadeAt=t;spirit=sat(spirit+.19f);retort=t+.79f;}
            return;
        }
        bool frontHit=dot(pf,-direction)>-.08f;
        if(!unblockable&&frontHit&&t-wardAt<.23f&&t>=exhausted&&stamina>0){
            ++parries;parryAt=t;retort=t+1.23f;poise+=36;spirit=sat(spirit+.42f);
            cues.push_back(Parry);cues.push_back(Sparks);freeze=.102f;
            burst(player+Y*1.27f+pf*.69f,FX::Deflect,pf);
            stamina=std::min(100.f,stamina+23);
            if(distance()<4){++attack;stance(Intent::Wounded,1.08f);foeForce=pf*3.47f;}else fire(true,true);
            return;
        }
        if(!unblockable&&frontHit&&guardHeld&&stamina>=18){
            spend(18);blockAt=t;force+=direction*2.7f;cues.push_back(Guard);++defended;
            burst(player+Y*1.12f+pf*.49f,FX::Guarded,pf);return;
        }
        if(guardHeld&&stamina<18){exhausted=t+.92f;cues.push_back(Stagger);}
        hp=std::max(0.f,hp-amount);damageAt=t;slashAt=-99;queued=0;focusAt=-99;retort=-1;counterShot=false;charging=false;
        cues.push_back(Hurt);burst(player+Y*.95f,FX::Bloodless,direction);
        force=direction*(unblockable?8.f:4.7f);freeze=.072f;
        if(hp<=0){state=State::Lost;cues.push_back(Lose);}
    }
    void startAttack(bool power,V axis){
        counterShot=!power&&sidestepped();
        if(counterShot)returnAt=t;
        strikeTime=counterShot?.32f:power?.68f:.43f;combo=power?2:t<comboWindow?(combo+1)%3:0;
        slashAt=t;heavy=power;comboWindow=t+strikeTime+.29f;
        if(locked||dot(pf,axis)>.36f)pf=turn(pf,axis,.14f,3.8f);
        spend(power?14:5);cues.push_back(Swing);
    }
    void beginDuel(){
        engaged=true;engageAt=t;
        stance(Intent::Pursue,.76f);cues.push_back(Draw);
        burst(enemy+Y*.04f,FX::Dust,ef);
    }
    void updateEnemy(float dt){
        V to=unit(flat(player-enemy));
        float range=distance();
        enemyMove={};
        if(!engaged||ult()>=0||ready()){ef=turn(ef,to,dt,2.4f);return;}
        if(phase2&&ai!=Intent::Yield){
            float height=6.15f+1.17f*sinf(t*1.27f);
            rivalHeight=lerp(rivalHeight,height,damp(1.47f,dt));
            enemy.y=rivalHeight;
        }
        if(!dangerous()||untill()>.32f)ef=turn(ef,to,dt,ai==Intent::Wounded?1.8f:4.36f);
        if(t>=aiEnd){
            if(dangerous()){
                ++attack;
                stance(Intent::Circle,phase2?.45f:.74f);
            }else if(ai==Intent::Wounded||ai==Intent::Circle||ai==Intent::Recover){
                stance(Intent::Pursue,.42f);
            }else if(ai==Intent::Pursue){
                if(fabsf(player.y-enemy.y)>2.18f||(phase2&&(switchAt>0||range>5.1f))){
                    switchAt=-1;
                    if(phase2&&(skyMoves++%2==1)){
                        stance(Intent::Horizon,1.25f);waveFacing=to;
                        waveOrigin=enemy;waveOrigin.y=player.y+1.02f;
                    }else stance(Intent::Spears,1.24f);
                }else if(range>6.1f){
                    if(attack%2==1||t-engageAt>5.f)stance(Intent::Spears,1.19f);
                    else stance(Intent::Pursue,.48f);
                }else if(range>3.32f)stance(Intent::Thrust,phase2?.62f:.78f);
                else if(attack%3==1||(guardHeld&&attack%2!=0))stance(Intent::Crush,1.04f);
                else stance(Intent::Slash,phase2?.49f:.66f);
            }
        }
        if(ai==Intent::Pursue)enemyMove=to*std::clamp((range-(phase2?6.4f:2.08f))*2.67f,-1.7f,phase2?5.8f:4.3f);
        if(ai==Intent::Circle)enemyMove=cross(to,Y)*((attack%2?.98f:-.98f)*1.62f)+to*std::clamp(range-3.1f,-2.f,2.f);
        if(ai==Intent::Recover&&range<3.8f)enemyMove=-to*2.95f;
        if(!dangerous())return;
        auto moveType=ai;
        float remaining=untill();
        if(moveType==Intent::Horizon){
            if(remaining>.81f)aim=player;
            if(remaining>.28f){
                waveFacing=to;waveOrigin=enemy;waveOrigin.y=aim.y+1.02f;
                waveDepth=std::max(2.f,len(flat(player-enemy)));
            }else{
                float depth=dot(player-waveOrigin,waveFacing);
                if(!blow&&remaining>.28f-dt-.0001f)cues.push_back(Cut);
                if(!blow&&wavePosition()>=depth-.16f){
                    blow=true;
                    if(fabsf(player.y-aim.y)<1.02f)suffer(23,waveFacing,true);
                    else{++dodges;evadeAt=t;spirit=sat(spirit+.19f);retort=t+.79f;}
                }
            }
            return;
        }
        if(remaining>.33f){aim=player;blowDir=ef;}
        if(moveType==Intent::Thrust&&remaining<.34f&&remaining>-.06f)enemyMove=blowDir*11.7f;
        if(moveType==Intent::Slash&&remaining<.35f&&remaining>0)enemyMove=blowDir*2.76f;
        if(moveType==Intent::Crush&&remaining<.47f&&remaining>.04f)enemyMove=blowDir*3.1f;
        if(remaining<=0&&!blow){
            blow=true;V hit=enemy+ef*1.08f;
            if(moveType==Intent::Spears){
                cues.push_back(Shot);V ortho=cross(to,Y);
                for(int j=-2;j<=2;j++){
                    V from=enemy+Y*(2.68f-.16f*abs(j))+ortho*(.79f*j);
                    bolts.push_back({from,aim+ortho*(j*1.06f)+Y*.08f,t+.58f+.062f*abs(j),false});
                }
            }else if(moveType==Intent::Crush){
                burst(hit,FX::Ground,ef);burst(hit,FX::Dust,ef);cues.push_back(Land);
                if(len(player-hit)<2.06f)suffer(24,ef,true);
            }else{
                cues.push_back(Cut);burst(enemy+Y*1.21f,FX::WaveCast,ef);
                if(fabsf(player.y-enemy.y)<1.76f&&range<(moveType==Intent::Thrust?2.45f:2.79f)&&dot(ef,to)>(moveType==Intent::Thrust?.69f:.02f))
                    suffer(moveType==Intent::Thrust?17:13,ef,false);
            }
        }
    }
    void tick(float dt,unsigned keys,unsigned tap){
        if(tap&Retry || ((tap&(Go|Blade))&&state==State::Title) || (tap&Go&&over())){
            unsigned old=prev;
            *this=Duel{};prev=old;state=State::Fight;positions();
            tap=0;cues.push_back(Cloth);
        }else if(tap&Pause && state==State::Fight)paused=!paused;
        if(tap&Hide)hide=!hide;
        if(paused)return;
        clock+=dt;
        if(state==State::Title)return;
        if(over()){elapsed+=dt;return;}
        if(revealing()){
            if(cutaway()>.23f&&(tap&(Blade|Ward|Step|Fly|Go)))rallyAt=-99;
            else return;
        }
        if(freeze>0){
            if(tap&(Strong|Blade))bufferBlade(tap&Strong?Strong:Blade);
            freeze-=dt;return;
        }
        float last=t; t+=dt;
        auto crossed=[&](float at){return last<at&&t>=at;};
        V axis=unit(flat(enemy-player));
        float lateral=float(!!(keys&Right))-float(!!(keys&Left));
        float along=float(!!(keys&Up))-float(!!(keys&Down));
        if(tap&Lock&&ult()<0)locked=!locked;
        if(keys&(CamRight|CamLeft))locked=false;
        if(locked){
            float nextAim=heading(axis);
            V toAim=enemy+Y*(1.16f-.37f*nearby())-eyeFocus;
            float parallax=asinf(std::clamp((shoulder()+.12f*drawStrength())/std::max(.66f,len(flat(toAim))),0.f,.85f));
            nextAim=heading(toAim)-parallax;
            aimYaw+=deltaAngle(aimYaw,nextAim)*damp(7.5f,dt);
            aimPitch=lerp(aimPitch,-atan2f(toAim.y,std::max(.44f,len(flat(toAim))*cosf(parallax))),damp(7.5f,dt));
        }
        aimYaw+=dt*(float(!!(keys&CamRight))-float(!!(keys&CamLeft)))*2.11f;
        aimPitch=std::clamp(aimPitch+(float(!!(keys&CamDown))-float(!!(keys&CamUp)))*dt*1.35f,-1.10f,1.02f);
        yaw+=deltaAngle(yaw,aimYaw)*damp(20,dt);
        pitch=lerp(pitch,aimPitch,damp(18,dt));
        V view=front(yaw);
        move=unit(view*along+cross(view,Y)*lateral);
        if(!engaged&&distance()<8.25f)beginDuel();
        bool freeToAct=t>=exhausted&&t-damageAt>.273f&&t-dashAt>.43f&&ult()<0&&t-castTime>.48f;
        if(tap&Rift && ult()<0){
            if(ready()&&targetError()<2.3f){
                ultAt=t;finalDir=unit(enemy-player);locked=true;charging=false;slashAt=-99;queued=0;pf=axis;force={};
                cues.push_back(Charge);cues.push_back(Finish);
            }else {denyAt=t;if(ready())missAt=t;}
        }
        if(tap&Fly&&ult()<0){
            airborne=!airborne;
            if(airborne){
                arrival=t;altitude=std::max(altitude,5.6f);
                if(jumping){altitudeVelocity=jumpVelocity;jumping=false;jumpVelocity=0;}
                else if(player.y<.3f)burst(player,FX::Ground);
                jumpQueuedUntil=-99;cues.push_back(Dash);
            }
            else {altitude=0;cues.push_back(Cloth);}
        }
        if(airborne&&ult()<0){
            altitude=std::clamp(altitude+dt*4.8f*(float(!!(keys&Rise))-float(!!(keys&Fall))),1.2f,11.4f);
        }
        float wasY=player.y;
        // Space on the ground is a ballistic jump. Buffer a tap just before
        // landing, but never turn a held flight climb into an automatic jump.
        if((tap&Rise)&&!airborne&&ult()<0&&!(tap&Fly))jumpQueuedUntil=t+.14f;
        if(!airborne&&!jumping&&wasY==0&&t<=jumpQueuedUntil&&freeToAct&&t-landAt>.045f){
            jumping=true;jumpAt=t;jumpQueuedUntil=-99;jumpVelocity=7.68f;
            burst(player,FX::Dust,pf);cues.push_back(Cloth);
        }
        if(jumping){
            // A short heel load, then a 1.36 m arc. Releasing early permits
            // a low hop. Integrate exactly at the boundary of the first step.
            const float h=std::clamp(t-jumpAt-.055f,0.f,dt);
            if(h>0){
                const float gravity=jumpVelocity>0&&!(keys&Rise)?32.f:21.6f;
                player.y+=(jumpVelocity-gravity*h*.5f)*h;
                jumpVelocity-=gravity*h;
                if(player.y<=0.f){
                    jumping=false;landAt=t;player.y=jumpVelocity=0;
                    burst(player,FX::Ground,pf);cues.push_back(Land);
                }
            }
        }else{
            float height=airborne?altitude+.085f*sinf(2.84f*t):0;
            altitudeVelocity=lerp(altitudeVelocity,std::clamp((height-player.y)*4.48f,-8.f,9.f),damp(11,dt));
            player.y=std::max(0.f,player.y+altitudeVelocity*dt);
            if(!airborne&&player.y<.045f){
                if(wasY>=.045f){landAt=t;burst(player,FX::Ground);cues.push_back(Land);}
                player.y=altitudeVelocity=0;
            }
        }
        if(tap&Step&&ult()<0&&t-dashAt>.66f&&stamina>=18&&t-damageAt>.15f&&(swing()>.53f||swing()<.16f)){
            dashAt=t;dashSign=lateral;rollDir=len(move)>.1f?move:-pf;
            cues.push_back(Dash);cues.push_back(Cloth);spend(18);
            freeToAct=false;queued=0;charging=false;counterShot=false;slashAt=-99;burst(player,FX::Dust,rollDir);
        }
        guardHeld=(keys&Ward)&&freeToAct&&swing()>.69f;
        if(tap&Ward){charging=false;queued=0;}
        if(tap&Ward&&guardHeld&&t-wardAt>.32f){wardAt=t;cues.push_back(Draw);}
        guardWeight=lerp(guardWeight,guardHeld?1:0,damp(22,dt));
        if((tap&Magic)&&freeToAct&&swing()>.72f){
            if(spirit>=.45f&&t-castTime>2.65f&&!ready()){
                castTime=t;lotus=reticle();lotusAt=t;charging=false;spirit-=.45f;pf=front(yaw);slashAt=-99;queued=0;
                cues.push_back(Cast);freeToAct=false;
            }else denyAt=t;
        }
        if(tap&Blade&&!(keys&Ward)&&!guardHeld&&!ready()&&ult()<0){charging=true;holdAt=t;}
        if((charging&&!(keys&Blade))||tap&Strong){
            bufferBlade((tap&Strong||t-holdAt>.44f)?Strong:Blade);
            charging=false;
        }
        // Only a timed sidestep earns the early cancel. It cannot cancel
        // a hit reaction, daze, or the execution of the finishing move.
        if(queued==Blade&&sidestepped()&&t-dashAt>.23f&&t>=exhausted&&t-damageAt>.273f&&t-castTime>.48f&&ult()<0)
            freeToAct=true;
        if(queued&&t<=queuedUntil&&freeToAct&&swing()>.87f&&!ready()&&!guardHeld){
            bool power=queued&Strong;
            if(stamina>=(power?14:5))startAttack(power,view);
            else {energyAt=t;burst(player,FX::Exhaust,pf);}
            queued=0;
        }
        if(ult()>=0)pf=turn(pf,axis,dt,10.5f);
        else if(locked||guardHeld||charging||engaged||swing()<1||airborne)pf=turn(pf,view,dt,12.5f);
        else if(len(move)>.1f&&swing()>.73f&&dash()<.05f)pf=turn(pf,move,dt,10.f);
        float run=(keys&Sprint)&&!guardHeld&&stamina>0?5.7f:3.58f;
        if(!engaged&&!(keys&Sprint))run=2.93f;
        if(guardHeld)run=1.86f;
        if(ult()>=0||t-damageAt<.18f||t<exhausted)run=0;
        if(swing()<.76f)run*=.74f;
        if(airborne)run*=1.24f;
        if(t-dashAt<.48f)run=0;
        if((keys&Sprint)&&run>5&&len(move)>.1f&&engaged)spend(dt*5);
        if(t-spentAt>.62f&&!guardHeld)stamina=std::min(100.f,stamina+dt*21.f);
        if(t-hitAt>2.5f&&ai!=Intent::Yield)poise=std::max(0.f,poise-dt*3.1f);
        velocity=mix(velocity,move*run,damp(jumping?(len(move)>.1f?4.7f:1.75f):(len(move)>.1f?11:14),dt));
        V push=velocity+rollDir*(dash()*8.62f);
        if(swing()>.21f&&swing()<.49f&&distance()>3.8f)push+=pf*(heavy?.65f:.33f);
        player+=(push+force)*dt;force=force*expf(-7*dt);
        if(crossed(slashAt+strikeTime*.47f)&&!ready()){
            fire(heavy||counterShot);
        }
        missiles(dt);
        if(crossed(castTime+.47f)){
            cues.push_back(Shot);if(len(lotus-enemy-Y*1.14f)<3.46f)wound(14.5f,axis,true);
            burst(lotus,FX::Storm,axis);
        }
        updateEnemy(dt);
        for(auto& bolt:bolts)if(!bolt.resolved&&bolt.at<=t){
            bolt.resolved=true;burst(bolt.end,FX::Ground,-Y);cues.push_back(Sparks);
            if(len(player-bolt.end)<1.07f)suffer(17,unit(flat(bolt.end-bolt.start)),false);
        }
        foeVelocity=mix(foeVelocity,enemyMove,damp(13,dt));
        enemy+=(foeVelocity+foeForce)*dt;foeForce=foeForce*expf(-6*dt);
        V normal=distance()>.01f?unit(flat(enemy-player)):axis;
        float shortfall=1.38f-distance();
        if(shortfall>0){player+=-normal*(shortfall*.53f);enemy+=normal*(shortfall*.47f);}
        auto bound=[](V& pos){float y=pos.y;if(len(flat(pos))>13.24f)pos=unit(flat(pos))*13.24f;pos.y=y;};bound(player);bound(enemy);
        speed=len(velocity);bossSpeed=len(foeVelocity);
        float oldPhase=stepClock;
        stepClock+=dt*speed*tau/strideLength(speed);rivalClock+=dt*bossSpeed*tau/strideLength(bossSpeed);
        if(!jumping&&int(oldPhase/pi)<int(stepClock/pi)&&dash()<.1f&&player.y<.06f){
            bool left=(int(stepClock/pi)&1)==0;
            cues.push_back(left?FootL:FootR);
            burst(player+cross(Y,pf)*(left?.15f:-.15f),FX::Foot,pf);
        }
        lean=dot(velocity,cross(Y,pf))*.23f;advance=dot(velocity,pf)*.24f;
        bossLean=dot(foeVelocity,cross(Y,ef))*.21f;bossAdvance=dot(foeVelocity,ef)*.23f;
        if(crossed(dashAt+.43f)){cues.push_back(Land);burst(player,FX::Dust,rollDir);}
        if(crossed(ultAt+1.23f)){cues.push_back(Tear);burst(enemy+Y*.93f,FX::Storm,axis);}
        if(crossed(ultAt+1.92f)){broken=true;cues.push_back(Break);}
        // The same shock front reaches the outer bodies at two different distances.
        if(crossed(ultAt+2.69f)||crossed(ultAt+3.39f)){++moons;cues.push_back(Break);}
        if(crossed(ultAt+5.88f)){state=State::Won;cues.push_back(Win);}
        zoom=lerp(zoom,locked?4.37f:run>5?4.25f:3.75f,damp(3,dt));
        eyeFocus=mix(eyeFocus,player+Y*(1.54f-(jumping?.38f*player.y:0)),damp(15,dt));
        std::erase_if(bursts,[&](auto& b){return t-b.at>1.55f;});
        std::erase_if(bolts,[&](auto& b){return t-b.at>.48f;});
    }
    void step(double delta,unsigned keys){
        cues.clear();float dt=std::clamp(float(delta),.00001f,.1f);
        int n=int(ceilf(dt*120));
        for(int i=0;i<n;++i){tick(dt/n,keys,keys&~prev);prev=keys;}
    }
};
}
