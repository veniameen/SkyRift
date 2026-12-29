#include "SkyRiftMode.h"
#include "RiftSpace.h"
#include "RiftWorld.h"
#include "RiftUI.h"
#include "RiftSound.h"
#include "RiftAnim.h"
#include "RiftReplay.h"
#include "RiftLiveMix.h"
#include "SkyTelemetry.h"
#include "Engine/SkeletalMesh.h"
#include "GroomComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "EngineUtils.h"
#include "CoreGlobals.h"
#include "Engine/Canvas.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"
#include "InputCoreTypes.h"
#include "InputKeyEventArgs.h"
#if !UE_BUILD_SHIPPING
#include "RiftInternalCheck.h"
#include "RiftAtelier.h"
#endif
#include "Math/RotationMatrix.h"
#include "Misc/Paths.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "HAL/PlatformTime.h"
#include <cstdio>
#include <cstdlib>
#include "Modules/ModuleManager.h"
IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, SkyRift, "SkyRift");
DEFINE_LOG_CATEGORY_STATIC(LogSkyRift, Log, All);

namespace
{
struct FDuelBinding
{
    const FKey* Key;
    uint32 Action;
};

const FDuelBinding Bindings[] = {
    {&EKeys::W, rift::Up}, {&EKeys::A, rift::Left},
    {&EKeys::S, rift::Down}, {&EKeys::D, rift::Right},
    {&EKeys::LeftShift, rift::Step}, {&EKeys::RightShift, rift::Step},
    {&EKeys::LeftMouseButton, rift::Blade}, {&EKeys::J, rift::Blade},
    {&EKeys::RightMouseButton, rift::Ward}, {&EKeys::K, rift::Ward},
    {&EKeys::Q, rift::Rift}, {&EKeys::Enter, rift::Go},
    {&EKeys::P, rift::Pause}, {&EKeys::Escape, rift::Pause},
    {&EKeys::R, rift::Retry}, {&EKeys::H, rift::Hide},
    {&EKeys::E, rift::Magic}, {&EKeys::F, rift::Fly}, {&EKeys::L, rift::Strong},
    {&EKeys::Tab, rift::Lock}, {&EKeys::C, rift::Sprint},
    {&EKeys::SpaceBar, rift::Rise}, {&EKeys::X, rift::Fall},
    {&EKeys::Left, rift::CamLeft}, {&EKeys::Right, rift::CamRight},
    {&EKeys::Up, rift::CamUp}, {&EKeys::Down, rift::CamDown}
};

}

ASkyRiftMode::ASkyRiftMode()
{
    PlayerControllerClass=ASkyRiftPlayerController::StaticClass();
    HUDClass=ASkyRiftHUD::StaticClass();
    DefaultPawnClass=ASkyRiftHero::StaticClass();
}

void ASkyRiftPlayerController::BeginPlay()
{
    Super::BeginPlay();
    if(!IsLocalPlayerController())return;
    bAutoManageActiveCameraTarget=false;
    const bool bOffscreen=FParse::Param(FCommandLine::Get(),TEXT("RenderOffScreen"));
    if(!bOffscreen)
    {
        SetShowMouseCursor(false);
        SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
    }
    else
    {
        // A replay has no interactive desktop. Never request capture or
        // high-precision mouse mode on the user's actual display.
        if(UGameViewportClient* Viewport=GetWorld()->GetGameViewport())
        {
            Viewport->SetMouseCaptureMode(EMouseCaptureMode::NoCapture);
            Viewport->SetMouseLockMode(EMouseLockMode::DoNotLock);
        }
        UE_LOG(LogSkyRift,Display,TEXT("Rift offscreen: no mouse capture, no mouse lock"));
    }
    Simulation=MakeShared<rift::Duel>();
    Simulation->positions();
    Sound=MakeShared<FRiftSound>();
    FActorSpawnParameters SpawnInfo;
    SpawnInfo.Owner=this;
    SpawnInfo.ObjectFlags|=RF_Transient;
    SpawnInfo.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    Hero=Cast<ASkyRiftHero>(GetPawn());
    if(!Hero)
    {
        Hero=GetWorld()->SpawnActor<ASkyRiftHero>(SpawnInfo);
        if(Hero) Possess(Hero);
    }
    Opponent=GetWorld()->SpawnActor<ASkyRiftOpponent>(SpawnInfo);
    if(TActorIterator<ARiftWorld> It(GetWorld());It) Stage=*It;
    if(!Stage) Stage=GetWorld()->SpawnActor<ARiftWorld>(SpawnInfo);
    if(!Hero||!Opponent||!Stage)
    {
        UE_LOG(LogSkyRift,Error,TEXT("Missing duel actor"));
        Simulation.Reset();
        return;
    }
    Hero->Equip(false);
    Opponent->Equip(true);
    Hero->Face->AddTickPrerequisiteActor(this);
    Opponent->Face->AddTickPrerequisiteActor(this);
    Stage->Start(this);
#if !UE_BUILD_SHIPPING
    if(FParse::Param(FCommandLine::Get(),TEXT("RiftReplay")))
    {
        Replay=MakeShared<FRiftReplay>();
        Replay->SeekMotion(*Simulation);
    }
    else if(!GIsEditor && bOffscreen &&
            FParse::Param(FCommandLine::Get(),TEXT("NoSound")) &&
            FParse::Param(FCommandLine::Get(),TEXT("RiftEvidence")) &&
            FParse::Param(FCommandLine::Get(),TEXT("RiftInternalCheck")))
    {
        InternalCheck=MakeShared<FRiftInternalCheck>();
    }
#if PLATFORM_MAC
    else if(!GIsEditor && FParse::Param(FCommandLine::Get(),TEXT("RiftEvidence")) &&
            !FPlatformMisc::GetEnvironmentVariable(TEXT("SKYRIFT_LIVE_MIX_FD")).IsEmpty())
        LiveMix=MakeShared<FRiftLiveMix>();
#endif
#endif
    SyncActors();
}

void ASkyRiftPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
#if PLATFORM_MAC && !UE_BUILD_SHIPPING
    if(LiveMix&&Simulation)LiveMix->Update(GetWorld(),*Simulation,true);
    LiveMix.Reset();
#endif
    if(Sound) Sound->Stop();
    Sound.Reset(); Replay.Reset(); InternalCheck.Reset();
    if(IsValid(Opponent)) Opponent->Destroy();
    Hero=nullptr; Opponent=nullptr; Stage=nullptr;
    Simulation.Reset();
    PendingPresses=0;
    Super::EndPlay(EndPlayReason);
}

bool ASkyRiftPlayerController::InputKey(const FInputKeyEventArgs& Params)
{
    const bool bHandled = Super::InputKey(Params);
    if (Simulation && (Params.Event == IE_Pressed || Params.Event == IE_DoubleClick))
    {
        for (const FDuelBinding& Binding : Bindings)
        {
            if (*Binding.Key == Params.Key)
            {
                PendingPresses |= Binding.Action;
                return true;
            }
        }
    }
    return bHandled;
}

void ASkyRiftPlayerController::FlushPressedKeys()
{
    Super::FlushPressedKeys();
    PendingPresses = 0;
    if (Simulation)
    {
        Simulation->prev = 0;
        Simulation->charging = false;
        Simulation->queued = 0;
        if (Simulation->state == rift::State::Fight && !FApp::HasFocus() && !Replay && !InternalCheck)
        {
            Simulation->paused = true;
        }
    }
}

void ASkyRiftPlayerController::Tick(float DeltaSeconds)
{
#if !UE_BUILD_SHIPPING
    if(InternalCheck && Simulation) InternalCheck->Drive(*this,*Simulation,DeltaSeconds);
#endif
    Super::Tick(DeltaSeconds);
    if (!Simulation || DeltaSeconds <= 0.f)
    {
        return;
    }
    uint32 Held = 0;
    for (const FDuelBinding& Binding : Bindings)
    {
        if (IsInputKeyDown(*Binding.Key))
        {
            Held |= Binding.Action;
        }
    }

    // Even a full press/release between ticks must reach Duel::step as a fresh edge.
    const uint32 Pressed = PendingPresses;
    PendingPresses = 0;
    Simulation->prev &= ~Pressed;
    DuelInput = Held | Pressed;
    // Duel::look already scales and damps pixels. Avoid applying the engine's
    // extra 0.07 sensitivity and a second smoothing pass before this step.
    float DeltaX=PlayerInput?PlayerInput->GetRawKeyValue(EKeys::MouseX):0.f;
    float DeltaY=PlayerInput?-PlayerInput->GetRawKeyValue(EKeys::MouseY):0.f;
#if !UE_BUILD_SHIPPING
    if(Replay)
    {
        DuelInput=Replay->Input(*Simulation,DeltaX,DeltaY);
        DeltaSeconds=1.f/FRiftReplay::Rate;
        Held=DuelInput;
    }
#endif
#if !UE_BUILD_SHIPPING
    if(Replay && RiftAtelier::Active())
        RiftAtelier::Desk().Pose(*Simulation,Replay->Frame);
    else
#endif
    {
        Simulation->look(DeltaX,DeltaY);
        Simulation->step(DeltaSeconds, DuelInput);
    }
#if PLATFORM_MAC && !UE_BUILD_SHIPPING
    if(LiveMix)LiveMix->Update(GetWorld(),*Simulation);
#endif
    Sound->Update(GetWorld(),*Simulation);
    Simulation->prev = Held;
#if !UE_BUILD_SHIPPING
    if(Replay){Replay->RenderMix(GetWorld());Replay->FinishFrame(*Simulation);}
#endif
    const int32 PreviousMoons = ShatteredMoons;
    SyncActors();

    // Emit only the model's confirmed events, once, after refreshing BP-visible state.
    bool bCut = false;
    bool bBroken = false;
    for (rift::Cue Cue : Simulation->cues)
    {
        bCut |= Cue == rift::Tear && !bPlanetShattered;
        bBroken |= Cue == rift::Break && ShatteredMoons == 0;
    }
    if (bCut)
    {
        OnSkyCut.Broadcast(DuelTime);
    }
    if (bBroken)
    {
        OnPlanetShattered.Broadcast(DuelTime);
    }
    if (ShatteredMoons > PreviousMoons)
    {
        OnMoonShattered.Broadcast(DuelTime);
    }
}

void ASkyRiftPlayerController::UpdateHiddenComponents(const FVector& ViewLocation,TSet<FPrimitiveComponentId>& HiddenComponents)
{
    Super::UpdateHiddenComponents(ViewLocation,HiddenComponents);
    // Keep the ready scene proxy and binding alive without paying for strand
    // raster and lighting throughout the entire pre-roll.
    auto Cull=[&](const ASkyRiftFighter* Fighter)
    {
        if (!IsValid(Fighter)) return;
        if (!Fighter->DrawGroom() || Fighter->DrawPearlGroom())
            for (const UGroomComponent* Hair : Fighter->Grooms)
                HiddenComponents.Add(Hair->GetPrimitiveSceneId());
        if (!Fighter->DrawPearlGroom())
            for (const UGroomComponent* Hair : Fighter->PearlGrooms)
                HiddenComponents.Add(Hair->GetPrimitiveSceneId());
    };
    Cull(Hero);
    Cull(Opponent);
#if !UE_BUILD_SHIPPING
    if(RiftAtelier::Desk().bGuardRun&&IsValid(Hero))
    {
        // The player is still the target of the real attack. Only the
        // inspection camera omits the foreground player from its own view.
        TInlineComponentArray<UPrimitiveComponent*> Parts(Hero.Get());
        for(const auto* Part:Parts)if(Part)HiddenComponents.Add(Part->GetPrimitiveSceneId());
    }
#endif
}

void ASkyRiftPlayerController::SyncActors()
{
    int32 W=0,H=0;
    GetViewportSize(W,H);
    if(!IsValid(Hero)||!IsValid(Opponent))return;
    const auto PlayerBones=Hero->SyncPose(*Simulation,false);
    const auto EnemyBones=Opponent->SyncPose(*Simulation,true);
    const auto& Poses=Stage->Frame(*Simulation,W>0&&H>0?float(W)/float(H):16.f/9.f,PlayerBones,EnemyBones);
    // Current portrait selection drives the eye line. Each fighter
    // independently primes the next groom over its animated cards.
    using Shot=rift::Stage::Shot;
    const bool bHeroPortrait=Poses.cameraShot==Shot::TitleHero || Poses.cameraShot==Shot::Gaze;
    const bool bBossPortrait=Poses.cameraShot==Shot::TitleBoss || Poses.cameraShot==Shot::Reveal;
    auto Subject=EnemyBones.eyes;
#if !UE_BUILD_SHIPPING
    if(RiftAtelier::Active())Subject=RiftAtelier::Desk().Target(PlayerBones,Subject);
#endif
#if !UE_BUILD_SHIPPING
    // Keep the awakened portrait and outfit available without substituting
    // the finisher animation for the run, jump, or normal attacks.
    if(RiftAtelier::MotionDesk() && RiftAtelier::Desk().Now().Look==1)
    {
        auto Appearance=*Simulation;
        Appearance.state=rift::State::Fight;
        Appearance.ultAt=Appearance.t-.283f;
        Appearance.finalDir=Appearance.pf;
        Hero->SyncFace(Appearance,false,RiftSpace::Cm(Subject),bHeroPortrait);
    }
    else
#endif
    {
        Hero->SyncFace(*Simulation,false,RiftSpace::Cm(Subject),bHeroPortrait);
    }
    Opponent->SyncFace(*Simulation,true,RiftSpace::Cm(PlayerBones.eyes),bBossPortrait);
    DuelTime = Simulation->t;
    bRiftReady = Simulation->ready();
    bPlanetShattered = Simulation->broken;
    ShatteredMoons = Simulation->moons;
    bMoonReady = Simulation->moonReady() && !Simulation->over();
    Hero->HP = Simulation->hp;
    Opponent->Seal = Simulation->seal;
}

void ASkyRiftHUD::BeginPlay()
{
    Super::BeginPlay();
    UI=MakeShared<FRiftUI>();
#if !UE_BUILD_SHIPPING
    if (FParse::Param(FCommandLine::Get(), TEXT("RiftEvidence")))
    {
        if (FILE* Stream=RiftCapture::OpenPipe(TEXT("RiftHudPipe=")))
        {
            rift::writeHeader(Stream);
            CaptureFile=Stream;
            CaptureStart=LastCapture=FPlatformTime::Seconds();
            return;
        }
        const char* CapturePath = std::getenv("GP_OUTPUT");
        if (CapturePath && *CapturePath)
        {
            const FString CSVPath = FPaths::Combine(UTF8_TO_TCHAR(CapturePath), TEXT("duel.csv"));
            auto* File = std::fopen(TCHAR_TO_UTF8(*CSVPath), "wx");
            if (File)
            {
                rift::writeHeader(File);
                CaptureFile = File;
                UE_LOG(LogSkyRift,Display,TEXT("RiftEvidence enabled"));
                CaptureStart = FPlatformTime::Seconds();
                LastCapture = CaptureStart;
            }
        }
    }
#endif
}

void ASkyRiftHUD::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    UI.Reset();
    if(CaptureFile) std::fclose(static_cast<std::FILE*>(CaptureFile));
    CaptureFile=nullptr;
    Super::EndPlay(EndPlayReason);
}

void ASkyRiftHUD::DrawHUD()
{
#if !UE_BUILD_SHIPPING
    // Recorded takes only. The simulation, cinematic camera and player
    // controller are unchanged. Keep both the combat HUD and end card out.
    static const bool bFilmTake=FParse::Param(FCommandLine::Get(),TEXT("RiftReplay"))
        && FParse::Param(FCommandLine::Get(),TEXT("RiftFilmTake"));
    if(bFilmTake)return;
    if(RiftAtelier::Active())return;
#endif
    if(!UI||!Canvas||!PlayerOwner||Canvas->SizeX<=0||Canvas->SizeY<=0)return;
    const auto* PC=Cast<ASkyRiftPlayerController>(PlayerOwner);
    const auto* Duel=PC?PC->GetDuel():nullptr;
    if(!Duel)return;
    const char* LabelsRoot=nullptr;
#if !UE_BUILD_SHIPPING
    if(CaptureFile)
    {
        LabelsRoot=std::getenv("GP_OUTPUT");
        if(LastFrame!=GFrameCounter)
        {
            LastFrame=GFrameCounter;
            const double Stamp=FPlatformTime::Seconds();
            rift::writeFrame(static_cast<std::FILE*>(CaptureFile),*Duel,PC->GetDuelInput(),
                             Stamp-CaptureStart,1000.*(Stamp-LastCapture),Canvas->SizeX,Canvas->SizeY);
            LastCapture=Stamp;
        }
    }
#endif
    UI->Draw(this,Canvas,*Duel,LabelsRoot);
}
