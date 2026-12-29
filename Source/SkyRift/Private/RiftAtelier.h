#pragma once
#if !UE_BUILD_SHIPPING
#include "CoreMinimal.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "SkyStage.h"

// Local, off-screen model review. No special mesh, material or scale.
// A card selects a gameplay look and an optical axis relative to its eyes.
// Width is the field at the eye plane, in metres. Desired UV is in the
// middle 1920x804 crop of a full-resolution game buffer.
namespace RiftAtelier
{
struct FView {
    int32 Look=0;
    float Az=0, El=0, Roll=0, Width=.44f, Cx=.5f, Cy=.5f, Beat=3.63f;
    float Key=1.f, Lift=0.f, Ink=1.f;
    float RimLeft=-1.f,RimRight=-1.f,SoftFill=1.f,KeySpan=1.f;
    // A stage mark for the actor to watch, independent of the camera.
    bool Watch=false,CheckBracers=false,GuardNeutral=false;
    float TargetYaw=0.f, TargetPitch=0.f;
    float ReturnCd=3.1f,KeySide=.92f;
    bool ShadowKey=false;
    // Optional single-strip calibration for the shoulder study.
    float StripAz=0.f, StripEl=0.f, StripCd=-1.f;
    bool Rival()const{return Look>=2;}
};
struct FDesk {
    TArray<FView> Views;
    int32 Tick=-1;
    int32 Hold=18;
    // Only the opt-in wardrobe replay advances the duel on this stand.
    bool bMotionDesk=false, bGuardRun=false, bGuardStand=false, bGuardBust=false, bSteps=false;
    int32 MotionFrame=-121;
    rift::V Travel;
    FDesk(){
        const TCHAR* Args=FCommandLine::Get();
        FString Spec;
        if(!FParse::Param(Args,TEXT("RenderOffscreen"))||!FParse::Param(Args,TEXT("nosound"))||
           !FParse::Param(Args,TEXT("RiftReplay"))||!FParse::Param(Args,TEXT("RiftMotion"))||
           !FParse::Value(Args,TEXT("RiftStudy="),Spec,false))return;
        FParse::Value(Args,TEXT("RiftHold="),Hold);
        Hold=FMath::Clamp(Hold,8,48);
        // Keep original lens, poses and historical exposure trials in the
        // camera manifest. The costume review uses one portrait setup.
        const bool PortraitRig=FParse::Param(Args,TEXT("RiftPortraitRig"));
        TArray<FString> Rows;
        Spec.ParseIntoArray(Rows,TEXT("_"));
        for(const FString& Row:Rows){
            TArray<FString> Data;
            const int32 Count=Row.ParseIntoArray(Data,TEXT(","));
            if(Count!=8&&Count!=9&&Count!=11&&Count!=13&&Count!=14&&Count!=15&&Count!=16&&Count!=17)continue;
            FView V;
            V.Look=FCString::Atoi(*Data[0]);
            V.Az=FCString::Atof(*Data[1]);V.El=FCString::Atof(*Data[2]);
            V.Roll=FCString::Atof(*Data[3]);V.Width=FCString::Atof(*Data[4]);
            V.Cx=FCString::Atof(*Data[5]);V.Cy=FCString::Atof(*Data[6]);V.Beat=FCString::Atof(*Data[7]);
            if(Count==9){
                if(V.Look!=1||Data[8]!=TEXT("1"))continue;
                V.CheckBracers=true;
            }
            if(Count>=11){
                V.Key=FMath::Clamp(FCString::Atof(*Data[8]),.25f,3.f);
                V.Lift=FMath::Clamp(FCString::Atof(*Data[9]),-.8f,.8f);
                V.Ink=FMath::Clamp(FCString::Atof(*Data[10]),.1f,3.f);
            }
            if(V.Rival()&&(Count==15||Count==17)){
                // Independent rim panels and return for matching the filmed light.
                V.RimLeft=FMath::Clamp(FCString::Atof(*Data[Count-4]),0.f,20.f);
                V.RimRight=FMath::Clamp(FCString::Atof(*Data[Count-3]),0.f,20.f);
                V.SoftFill=FMath::Clamp(FCString::Atof(*Data[Count-2]),.1f,4.f);
                V.KeySpan=FMath::Clamp(FCString::Atof(*Data[Count-1]),.32f,1.8f);
            }
            if((Count==13||Count==17)&&V.Rival()){
                V.GuardNeutral=true;
                V.TargetYaw=FMath::Clamp(FCString::Atof(*Data[11]),-36.f,36.f);
                V.TargetPitch=FMath::Clamp(FCString::Atof(*Data[12]),-20.f,20.f);
            }
            if((Count==13||Count>=15) && !V.Rival()){
                V.Watch=true;
                V.TargetYaw=FMath::Clamp(FCString::Atof(*Data[11]),-25.f,25.f);
                V.TargetPitch=FMath::Clamp(FCString::Atof(*Data[12]),-22.f,17.f);
                if(Count>=15){
                    V.ReturnCd=FMath::Clamp(FCString::Atof(*Data[13]),.5f,6.f);
                    V.ShadowKey=FCString::Atoi(*Data[14])==1;
                    if(Count==16)V.KeySide=FMath::Clamp(FCString::Atof(*Data[15]),-1.6f,1.6f);
                }
            }
            if(PortraitRig&&V.Look==0&&!V.Watch){
                V.Key=1.13f; V.Lift=-.111f; V.Ink=1.14f;
            }
            if(Count==14){
                V.StripAz=FCString::Atof(*Data[11]);
                V.StripEl=FCString::Atof(*Data[12]);
                V.StripCd=FMath::Clamp(FCString::Atof(*Data[13]),0.f,40.f);
            }
            if(V.Width>=.09f&&V.Width<=9.f&&V.Look>=0&&V.Look<=3)Views.Add(V);
        }
        bMotionDesk=!Views.IsEmpty() && !Views[0].Rival() &&
            FParse::Param(Args,TEXT("RiftMotionDesk")) && FParse::Param(Args,TEXT("RiftWardrobe")) &&
            FParse::Param(Args,TEXT("RiftBackBare")) && FParse::Param(Args,TEXT("RiftFigureStand"));
        bSteps=bMotionDesk && FParse::Param(Args,TEXT("RiftSteps"));
        const bool Guardian=Views.Num()>0&&Views[0].Rival();
        bGuardRun=Guardian&&Views.Num()==1&&FParse::Param(Args,TEXT("RiftGuardRun"));
        bGuardStand=Guardian&&!bGuardRun&&FParse::Param(Args,TEXT("RiftGuardStand"));
        bGuardBust=bGuardStand&&FParse::Param(Args,TEXT("RiftGuardBust"));
        UE_LOG(LogTemp,Display,TEXT("Rift Atelier cards=%d hold=%d"),Views.Num(),Hold);
    }
    const FView& Now()const{return Views[bMotionDesk?0:FMath::Clamp(Tick/Hold,0,Views.Num()-1)];}
    rift::V Target(const rift::FighterSockets& S,rift::V Fallback)const{
        if(!S.valid||!Now().Watch)return Fallback;
        const float Yaw=Now().TargetYaw*rift::pi/180.f;
        const float Pitch=Now().TargetPitch*rift::pi/180.f;
        // A shared physical target preserves binocular convergence.
        return S.eyes+((S.axes.z*cosf(Yaw)+S.axes.x*sinf(Yaw))*cosf(Pitch)+
                       S.axes.y*sinf(Pitch))*6.5f;
    }
    unsigned DrillInput(int32 Frame)const{
        unsigned Pressed=0;
        if(bSteps){
            // Same edge transitions as the live controls. Never set a clip,
            // a velocity or a joint in the capture script.
            if(Frame>=12 && Frame<89)Pressed|=rift::Up;
            if(Frame>=62 && Frame<89)Pressed|=rift::Sprint;
            if(Frame>=99 && Frame<113)Pressed|=rift::Left;
            if(Frame>=113 && Frame<127)Pressed|=rift::Right;
            if(Frame>=149 && Frame<165)Pressed|=rift::Right;
            if(Frame==155 || Frame==313)Pressed|=rift::Step;
            if((Frame>=181 && Frame<194)||(Frame>=243 && Frame<257))Pressed|=rift::Ward;
            if(Frame==218)Pressed|=rift::Magic;
            if(Frame==276 || Frame==322)Pressed|=rift::Fly;
            if(Frame>=294 && Frame<304)Pressed|=rift::Up;
            if(Frame>=310 && Frame<319)Pressed|=rift::Left;
            return Pressed;
        }
        if(Frame>=-20 && Frame<50)Pressed|=rift::Up|rift::Sprint;
        if(Frame>=50 && Frame<76)Pressed|=rift::Up;
        if(Frame>=59 && Frame<76)Pressed|=rift::Rise;
        if((Frame>=112 && Frame<115)||(Frame>=129 && Frame<145))Pressed|=rift::Blade;
        return Pressed;
    }
    void Drill(rift::Duel& D,int32 Frame){
        if(MotionFrame==-121 || Frame<=MotionFrame){
            MotionFrame=-121;
            D=rift::Duel{};
            D.state=rift::State::Fight;
            D.engaged=!bSteps;
            if(bSteps)D.spirit=.60f; // One spell in reserve for the practice take.
            D.hide=true;
            D.t=4.f;
            D.clock=Now().Beat;
            D.aiEnd=1000.f;
            D.player={0,0,12.35f};
            D.enemy={0,0,-12.95f};
            D.positions();
        }
        // The controller also tracks the stock pilot's edge state. Restore
        // this drill's previous input before using the actual game substeps.
        while(MotionFrame<Frame){
            D.prev=DrillInput(MotionFrame++);
            D.step(1./30.,DrillInput(MotionFrame));
        }
        Travel=D.player;
        UE_LOG(LogTemp,Display,TEXT("Rift drill f=%d form=%d keys=%u y=%.5f z=%.5f speed=%.4f gait=%.5f leap=%d heavy=%d swing=%.4f"),
            Frame,Now().Look,DrillInput(Frame),D.player.y,D.player.z,D.speed,D.stepClock,int(D.jumping),int(D.heavy),D.swing());
    }
    // Script the intent changes, but evaluate the same locomotion, impulses,
    // height response and combat clips used by the opponent in the live duel.
    void GuardRun(rift::Duel& D,int32 Frame){
        using namespace rift;
        const bool Flame=Now().Look==3;
        if(MotionFrame==-121 || Frame<=MotionFrame){
            D=Duel{};
            D.state=State::Fight;
            D.hide=true;
            D.t=4.f;
            D.clock=7.f+Now().Beat;
            D.enemy={0,0,-6.8f};
            D.player={0,0,5.3f};
            D.engaged=true;
            D.engageAt=D.t;
            D.aiEnd=1000.f;
            D.positions();
            MotionFrame=-121;
        }
        while(MotionFrame<Frame){
            const int32 F=++MotionFrame;
            if(F==0){
                D.phase2=Flame;
                D.stance(Intent::Pursue,3.f);
            }
            if(F==60)D.stance(Flame?Intent::Spears:Intent::Slash,Flame?1.24f:.66f);
            if(F==114){
                D.stance(Flame?Intent::Horizon:Intent::Crush,Flame?1.25f:1.04f);
                if(Flame){
                    D.waveFacing=D.ef;
                    D.waveOrigin=D.enemy;
                    D.waveOrigin.y=D.player.y+1.02f;
                }
            }
            D.step(1./30.,0);
        }
        Travel=D.enemy;
        UE_LOG(LogTemp,Display,TEXT("Rift sentinel f=%d look=%d ai=%d h=%.4f v=%.4f phase=%.5f"),
            Frame,Now().Look,int32(D.ai),D.enemy.y,D.bossSpeed,D.enemyAction());
    }
    void Pose(rift::Duel& D,int32 Frame){
        Tick=FMath::Max(0,Frame+60);
        if(bGuardRun){GuardRun(D,Frame);return;}
        if(bMotionDesk){Drill(D,Frame);return;}
        const FView& V=Now();
        D=rift::Duel{};
        D.t=4.f;
        D.clock=(V.Rival()?7.f:0.f)+V.Beat;
        D.phase2=V.Look==3;
        D.hide=true;
        if(V.Look==1){
            D.state=rift::State::Fight;
            D.ultAt=D.t-.283f;
            D.finalDir=D.pf;
        }
        D.positions();
    }
    void Compose(rift::Stage& Stage,const rift::FighterSockets& Hero,const rift::FighterSockets& Boss,float Aspect)const{
        using namespace rift;
        const FView& Vw=Now();
        const auto& S=Vw.Rival()?Boss:Hero;
        if(!S.valid)return;
        auto& P=Stage.u;
        const bool Jump=bMotionDesk && !bSteps && MotionFrame>=50 && MotionFrame<104;
        const bool Strikes=bMotionDesk && !bSteps && MotionFrame>=104;
        const float Turn=Jump?-1.51f:Strikes?.72f:1.f;
        const float Sweep=bGuardRun ? (MotionFrame<60 ? -59.f : MotionFrame<114 ? 29.f : -19.f) :
            bSteps ? (MotionFrame<84 ? 34.f : MotionFrame<141 ? -42.f :
                      MotionFrame<204 ? 4.f : MotionFrame<270 ? -26.f : 51.f) : Vw.Az*Turn;
        const float Az=Sweep*pi/180,El=Vw.El*pi/180,Roll=Vw.Roll*pi/180;
        const float Width=bSteps ? (MotionFrame>=270 ? 5.26f : 4.65f) : Vw.Width*(Jump?1.19f:1.f);
        V Up=S.axes.y;
        V Front=S.axes.z;
        if(Vw.Width>1.4f){Up=Y;Front=unit(flat(Front));}
        // Dolly with the root rather than chasing the head through each
        // footfall. A partial lift keeps the height of the jump readable.
        if(bMotionDesk){Up=Y;Front=-Z;}
        if(bGuardRun){
            Up=Y;
            Front=Z;
        }
        const V Ray=unit((Front*cosf(Az)+cross(Front,Up)*sinf(Az))*cosf(El)+Up*sinf(El));
        P.forward=-Ray;
        V Right=unit(cross(P.forward,Up));
        P.right=Right*cosf(Roll)+cross(Right,P.forward)*sinf(Roll);
        P.up=cross(P.right,P.forward);
        const float Radius=std::max(.696f,Width*1.93f);
        const V Anchor=bGuardRun ? Travel+Y*(Vw.Look==3?1.155f:1.02f) :
            bSteps ? Travel+Y*.98f :
            bMotionDesk ? flat(Travel)+Y*(Jump?1.07f+.68f*Travel.y:.94f) : S.eyes;
        const V Aim=Anchor+P.right*(Width*(.5f-Vw.Cx))+P.up*((Vw.Cy-.5f)*Width*(804.f/1920.f));
        P.eye=Aim+Ray*Radius;
        P.focal=2.f*Radius*Aspect/Width;
        P.cinematic=2.f;
        Stage.focusMetres=Radius-.010f;
        // A matte cyclorama behind the actor is a real part of this test
        // stage. Keep the outline readable without any post-render masking.
        Stage.fx.clear();Stage.airLens.clear();Stage.silk.clear();
        Stage.mantle.clear();Stage.debris.clear();Stage.emitters.clear();
        Stage.riverMist.clear(); Stage.body.clear();
        auto Backdrop=[&](int i,int j){
            const float Xp=(i-10)*.10f, Yp=(j-6)/6.f;
            const float Weight=.5f+.31f*sinf(Xp*3.f-Yp*1.83f)+.155f*cosf(Yp*3.1f+.47f);
            V Tint=mix(V{.009f,.006f,.016f},Vw.Rival()?V{.123f,.012f,.032f}:V{.047f,.038f,.092f},Weight);
            // Light the physical sweep behind the portrait. The same
            // neutral fitting backdrop stays in place for the orbit and run.
            if(Vw.Rival()&&!bGuardRun&&!bGuardStand){
                const float Falloff=expf(-4.3f*Xp*Xp-2.6f*Yp*Yp);
                const float EdgeGlow=.33f+.67f*Weight;
                const float Scarlet=sstep(.9f,1.43f,Vw.Ink);
                const V Dusk=Vw.Look==3?V{.038f,.029f,.082f}:V{.085f,.035f,.081f};
                const V Wash=mix(Dusk,V{.49f,.011f,.027f},Scarlet);
                Tint=mix(V{.014f,.009f,.029f},Wash,EdgeGlow*(.21f+.79f*Falloff));
            }
            const V Pos=Aim-Ray*1.4f+(P.right*Xp+P.up*(Yp*.65f))*((Radius+1.4f)*Width/Radius*.84f);
            return Vert{Pos,Ray,Tint,.0f,1.f,.72f,1.f};
        };
        for(int i=0;i<20;i++)for(int j=0;j<12;j++)
            Stage.body.quad(Backdrop(i,j),Backdrop(i+1,j),Backdrop(i+1,j+1),Backdrop(i,j+1));
        if(bGuardRun)Stage.cameraCut=MotionFrame<=-120||MotionFrame==0||MotionFrame==60||MotionFrame==114;
        else if(bSteps){
            Stage.cameraCut=MotionFrame<=-120||MotionFrame==84||MotionFrame==141||MotionFrame==204||MotionFrame==270;
        }else if(bMotionDesk){
            Stage.cameraCut=MotionFrame<=-120||MotionFrame==50||MotionFrame==104;
        }else if(Tick%Hold==0)Stage.cameraCut=true;
        if(Tick%Hold==Hold-2)
            UE_LOG(LogTemp,Display,TEXT("Rift Atelier card=%d form=%d axis=%.1f/%.1f width=%.3f"),Tick/Hold,Vw.Look,Vw.Az*Turn,Vw.El,Width);
    }
};
inline FDesk& Desk(){static FDesk Value;return Value;}
inline bool Active(){return !Desk().Views.IsEmpty();}
inline bool MotionDesk(){return Desk().bMotionDesk;}
bool ShortNoEdgeNeck();

// The capture-only figure stand never changes the normal game or guard.
inline bool FigureStand()
{
    static const bool Enabled=Active() && FParse::Param(FCommandLine::Get(),TEXT("RiftBackBare")) &&
        FParse::Param(FCommandLine::Get(),TEXT("RiftFigureStand"));
    return Enabled;
}
inline bool ImportedBody()
{
    return FigureStand() && FParse::Param(FCommandLine::Get(),TEXT("RiftHumanMesh"));
}
}
#endif
