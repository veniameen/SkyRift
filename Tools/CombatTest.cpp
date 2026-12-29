#include "Playthrough.h"
#include <cstdio>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
using namespace rift;
static void check(bool valid,const char* msg){if(!valid)throw std::runtime_error(msg);}
static void controls(int hz){
    Duel d;double dt=1./hz;
    d.step(dt,Go);
    for(int i=0;i<38*hz;i++)d.step(dt,0);
    check(d.player.y==0&&!d.engaged&&d.hp==100&&!d.over()&&!d.broken,"unsafe quiet start");
    V p=d.player;
    d.step(dt,Pause);float before=d.t;
    for(int i=0;i<hz;i++){d.look(3,5);d.step(dt,Up|Blade);}
    check(d.t==before&&len(d.player-p)==0&&d.aimYaw==0,"pause movement");
    d.step(dt,Pause);d.step(dt,0);
    d.step(dt,Rift);check(!d.ready()&&d.ult()<0&&!d.broken,"early finisher");
    d.step(dt,Hide);check(d.hide,"hide overlay");d.step(dt,0);
    d.step(dt,Hide);check(!d.hide,"restore overlay");
    d.step(dt,Fly);
    for(int i=0;i<2*hz;++i)d.step(dt,Rise);
    check(d.airborne && d.player.y>6,"takeoff");
    d.step(dt,Fly);
    for(int i=0;i<3*hz;++i)d.step(dt,0);
    check(!d.airborne && d.player.y==0,"landing");
    d.step(dt,Right|Step);float stamina=d.stamina;
    for(int i=0;i<hz*.48;i++)d.step(dt,0);
    check(len(d.player-p)>2&&stamina<100,"dash and stamina");
    for(int i=0;i<6*hz;i++)d.step(dt,Down);
    check(len(flat(d.player))<=13.241f,"arena bound");
    d.step(dt,Retry);d.step(dt,0);d.look(170,0);
    for(int i=0;i<hz;++i)d.step(dt,Blade);
    check(d.fired==0&&d.drawStrength()>.95f,"hold to charge");
    for(int i=0;i<2*hz;++i)d.step(dt,0);
    check(d.fired==1&&d.misses==1&&d.hits==0,"free aim must miss");
    d.step(dt,Retry);d.step(dt,0);d.step(dt,Lock);
    for(int i=0;i<hz;i++)d.step(dt,0);
    check(d.locked&&d.targetError()<.15f,"optional target lock");
    d.look(-15,0);check(!d.locked,"manual target override");
    d.step(dt,Retry);d.step(dt,0);
    for(int i=0;i<60*hz;i++)d.step(dt,Blade);
    check(!d.broken&&!d.engaged&&!d.fired,"hold cannot win");
    // The guard cannot absorb the horizontal wave. Moving vertically is a valid response.
    for(int response=0;response<3;++response){
        Duel test;test.step(dt,Go);
        test.beginDuel();test.phase2=true;test.rivalHeight=6;test.enemy.y=6;
        test.airborne=true;test.altitude=test.player.y=5;test.stance(Intent::Horizon,1.25f);
        bool dashed=false;
        for(int i=0;i<1.6f*hz;++i){
            unsigned input=response==0?Ward:0;
            if(response==1&&test.untill()<.7f)input=Rise;
            if(response==2&&test.untill()<.16f&&!dashed){input=Step|Right;dashed=true;}
            test.step(dt,input);
        }
        check(response==0?(test.hp==77&&test.dodges==0):(test.hp==100&&test.dodges==1),"horizon evasion");
    }
    // A boss with a broken seal still needs the player's aimed finishing action.
    Duel trial;Playthrough driver;
    for(int i=0;i<43*hz;++i){
        float x=0,y=0;
        unsigned keys=driver.action(trial,i,hz,false,x,y)&~Rift;
        trial.look(x,y);trial.step(dt,keys);
    }
    check(!trial.over()&&trial.ready()&&!trial.broken&&trial.moons==0,"wait for finisher");
    trial.look(180,0);
    for(int i=0;i<hz;++i)trial.step(dt,0);
    trial.step(dt,Rift);
    check(trial.ult()<0&&!trial.broken,"missed finisher");
    trial.step(dt,Lock);
    for(int i=0;i<2*hz;++i)trial.step(dt,0);
    trial.step(dt,Rift);
    check(trial.ult()>=0,"aimed finisher");
    trial.step(dt,Pause);float age=trial.ult();
    for(int i=0;i<3*hz;++i)trial.step(dt,0);
    check(trial.ult()==age&&!trial.broken,"paused detonation");
    trial.step(dt,Pause);
    for(int i=0;i<6*hz;++i)trial.step(dt,0);
    check(trial.moons==2&&trial.state==State::Won,"secondary impacts");
    trial.step(dt,Retry);check(!trial.broken&&!trial.moons&&!trial.engaged,"stale satellites after retry");
    std::printf("{\"case\":\"controls\",\"hz\":%d,\"free_aim_miss\":true,\"walk_fly_land\":true,\"pause\":true,\"hold_cannot_win\":true,\"must_aim_finisher\":true,\"sweep_vertical_and_dash\":true,\"moons_reset\":true}\n",hz);
}
static void run(Duel& d,int hz,int cycle,bool miss,const char* path=nullptr){
    std::ifstream capture;std::string line;
    if(path){capture.open(path);std::getline(capture,line);check(line=="frame,seconds,keys,frame_ms,png,dx,dy","CSV frame header");}
    Playthrough player;
    bool started=false,rose=false,escaped=false,retried=false,opened=false;
    int hits=0,parries=0,dodges=0;float end=-1,hp=100,seal=100,stage=-1;
    for(int i=-1;i<33*hz;++i){
        float dx=0,dy=0;auto mask=player.action(d,i,hz,miss,dx,dy);
        
        if(cycle&&i<0)continue;
        if(cycle&&!i)mask=Retry;
        if(path){
            check(bool(std::getline(capture,line)),"CSV frame missing");
            std::istringstream input(line);std::vector<std::string> tokens;std::string value;
            while(std::getline(input,value,','))tokens.push_back(value);
            check(tokens.size()==7&&std::stoi(tokens[0])==i,"CSV frame shape");
            check(std::stoul(tokens[2])==mask&&fabsf(std::stof(tokens[5])-dx)<.00001f&&fabsf(std::stof(tokens[6])-dy)<.00001f,"CSV scenario mismatch");
        }
        d.look(dx,dy);d.step(1./hz,mask);
        if(cycle&&i==0)check(!d.broken&&d.hp==100&&!d.airborne&&d.ult()<0&&d.seal==100&&!d.engaged,"retry state");
        if(d.engaged)started=true;
        if(d.airborne&&d.player.y>3)rose=true;
        if(d.phase2&&stage<0)stage=d.ascentTime;
        if(d.ready())opened=true;
        check(!d.broken||(d.ult()>1.91f&&d.seal==0),"premature break");
        check(std::isfinite(d.distance())&&d.player.y>=0&&d.enemy.y>=0&&d.stamina>=0&&d.hp>=0,"state bounds");
        if(d.over()&&end<0){end=float(i)/hz;hp=d.hp;seal=d.seal;hits=d.hits;parries=d.parries;dodges=d.dodges;escaped=d.broken;}
        if(end>0&&d.state==State::Fight)retried=true;
    }
    check(!path||!std::getline(capture,line),"CSV frame extra");
    check(started&&end>0,"did not finish");
    if(miss)check(!rose&&!escaped&&hp==0&&retried,"loss or restart missing");
    else check(rose&&escaped&&opened&&seal==0&&hp>0&&d.state==State::Won&&d.moons==2,"failed to win");
    std::printf("{\"case\":\"%s\",\"hz\":%d,\"cycle\":%d,\"planet\":\"%s\",\"hp\":%.0f,\"seal\":%.0f,\"hits\":%d,\"parries\":%d,\"dodges\":%d,\"finish_s\":%.3f,\"phase2_s\":%.3f}\n",miss?"miss":"rift",hz,cycle,escaped?"broken":"whole",hp,seal,hits,parries,dodges,end,stage);
}
int main(int argc,char** argv){
    try{
        if(argc==4){Duel d;run(d,std::atoi(argv[2]),0,std::string(argv[3])=="miss",argv[1]);return 0;}
        for(int hz:{20,30,60,120}){
            Duel d;
            for(int cycle=0;cycle<5;cycle++)run(d,hz,cycle,cycle%2==1);
            controls(hz);
        }
    }catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
}
