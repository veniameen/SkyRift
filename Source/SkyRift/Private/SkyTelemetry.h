#pragma once
#include "SkyDuel.h"
#include <cstdio>
namespace rift {
inline void writeHeader(std::FILE* File){
    std::fprintf(File, "real,t,state,paused,keys,hp,seal,hits,parries,dodges,attack,ult,broken,moons,frame_ms,width,height,hide,engaged,airborne,phase2,ready,range,energy,ai,until,draw,darts,err,locked\n");
}
inline void writeFrame(std::FILE* File,const Duel& duel,unsigned keys,double seconds,double frameMS,int width,int height){
    std::fprintf(File, "%.6f,%.6f,%d,%d,%u,%d,%d,%d,%d,%d,%d,%.6f,%d,%d,%.5f,%d,%d,%d,%d,%d,%d,%d,%.5f,%.5f,%d,%.5f,%.5f,%d,%.5f,%d\n",
                 seconds, double(duel.t), int(duel.state), int(duel.paused),
                 keys, int(duel.hp), int(duel.seal), duel.hits,
                 duel.parries, duel.dodges, duel.attack, double(duel.ult()), int(duel.broken),
                 duel.moons, frameMS, width, height, int(duel.hide),
                 int(duel.engaged), int(duel.airborne), int(duel.phase2), int(duel.ready()),
                 double(duel.distance()), double(duel.spirit), int(duel.ai), double(duel.untill()),
                 double(duel.drawStrength()), duel.fired, double(duel.targetError()), int(duel.locked));
    std::fflush(File);
}
}
