#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "SkyRiftMode.generated.h"

class USkeletalMeshComponent;
class UGroomComponent;
class FRiftUI;
class FRiftSound;
class ARiftWorld;
struct FRiftReplay;
struct FRiftLiveMix;
struct FRiftInternalCheck;
namespace rift {struct Duel;struct FighterSockets;}

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSkyRiftDuelEvent, float, DuelTime);

UCLASS()
class ASkyRiftMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    ASkyRiftMode();
};

UCLASS(Abstract, BlueprintType)
class ASkyRiftFighter : public APawn
{
    GENERATED_BODY()
public:
    ASkyRiftFighter();
    void Equip(bool bOpponent);
    rift::FighterSockets SyncPose(const rift::Duel& State,bool bOpponent);
    bool DrawGroom() const { return bDrawGroom; }
    bool DrawPearlGroom() const { return bDrawGroom && bPearlActive; }
    void SyncFace(const rift::Duel& State,bool bOpponent,const FVector& Target,bool bCinematic);

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="SkyRift|Pose")
    TObjectPtr<USkeletalMeshComponent> Face;

    UPROPERTY(Transient)
    TArray<TObjectPtr<USkeletalMeshComponent>> Clothing;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UGroomComponent>> Grooms;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UGroomComponent>> PearlGrooms;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="SkyRift|Pose")
    TObjectPtr<USkeletalMeshComponent> Body;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="SkyRift|Pose")
    float AttackPhase = -1.f;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="SkyRift|Pose")
    float GuardWeight = 0.f;
private:
    UPROPERTY(Transient)
    TObjectPtr<USkeletalMeshComponent> HairCards;

    bool bGroomActive=false;
    bool bPearlActive=false;
    bool bDrawGroom=false;
    bool bScalpOnly=false;
    bool bHairInitialized=false;
    FTransform ReferenceHead=FTransform::Identity;
    FVector EyeCenter=FVector::ZeroVector;
    float PreviousClock=-1.f;
    int32 ShotIndex=INDEX_NONE;
    bool bResetPose=false;
};

UCLASS(BlueprintType)
class ASkyRiftHero : public ASkyRiftFighter
{
    GENERATED_BODY()

public:
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="SkyRift|Duel")
    float HP = 100.f;
};

UCLASS(BlueprintType)
class ASkyRiftOpponent : public ASkyRiftFighter
{
    GENERATED_BODY()

public:
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="SkyRift|Duel")
    float Seal = 100.f;
};

UCLASS(BlueprintType)
class ASkyRiftPlayerController : public APlayerController
{
    GENERATED_BODY()

public:
    virtual bool InputKey(const FInputKeyEventArgs& Params) override;
    virtual void FlushPressedKeys() override;
    virtual void UpdateHiddenComponents(const FVector& ViewLocation,TSet<FPrimitiveComponentId>& HiddenComponents) override;
    virtual void Tick(float DeltaSeconds) override;
    const rift::Duel* GetDuel() const { return Simulation.Get(); }
    uint32 GetDuelInput() const { return DuelInput; }

    UPROPERTY(Transient, VisibleInstanceOnly, BlueprintReadOnly, Category="SkyRift|Duel")
    TObjectPtr<ASkyRiftHero> Hero;

    UPROPERTY(Transient, VisibleInstanceOnly, BlueprintReadOnly, Category="SkyRift|Duel")
    TObjectPtr<ASkyRiftOpponent> Opponent;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="SkyRift|Duel")
    float DuelTime = 0.f;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="SkyRift|Duel")
    bool bRiftReady = false;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="SkyRift|Duel")
    bool bPlanetShattered = false;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="SkyRift|Duel")
    int32 ShatteredMoons = 0;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="SkyRift|Duel")
    bool bMoonReady = false;

    UPROPERTY(BlueprintAssignable, Category="SkyRift|Duel")
    FSkyRiftDuelEvent OnSkyCut;

    UPROPERTY(BlueprintAssignable, Category="SkyRift|Duel")
    FSkyRiftDuelEvent OnPlanetShattered;

    UPROPERTY(BlueprintAssignable, Category="SkyRift|Duel")
    FSkyRiftDuelEvent OnMoonShattered;

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
    void SyncActors();
    UPROPERTY(Transient)
    TObjectPtr<ARiftWorld> Stage;
    TSharedPtr<FRiftSound> Sound;
    TSharedPtr<FRiftReplay> Replay;
    TSharedPtr<FRiftLiveMix> LiveMix;
    TSharedPtr<FRiftInternalCheck> InternalCheck;
    TSharedPtr<rift::Duel> Simulation;
    uint32 PendingPresses = 0;
    uint32 DuelInput = 0;
};

UCLASS()
class ASkyRiftHUD : public AHUD
{
    GENERATED_BODY()

public:
    virtual void DrawHUD() override;

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
    TSharedPtr<FRiftUI> UI;
    uint64 LastFrame=MAX_uint64;
    void* CaptureFile = nullptr;
    double CaptureStart = 0.0;
    double LastCapture = 0.0;
};
