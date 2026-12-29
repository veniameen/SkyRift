#include "RiftFighterFace.h"

#include "RiftAnimPlan.h"
#include "RiftAtelier.h"
#include "RiftSpace.h"
#include "Animation/AnimCurveUtils.h"
#include "Animation/AnimInstanceProxy.h"
#include "AnimationRuntime.h"
#include "AnimNodes/AnimNode_CopyPoseFromMesh.h"
#include "Components/SkeletalMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/SkeletalMesh.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"

void RiftApplyLipFold(FRiftRegalia& Outfit,float Amount);

namespace RiftSternum
{
void SetRepose(USkeletalMeshComponent& Face,float Weight);
}

namespace RiftFace
{
enum EExpression : uint8
{
    Calm, Observing, Arrogance, Danger, Focus, Tension, Pain, Rage, Resolve, Fatigue, Victory, Count
};
using FControls = TMap<FName,float>;

static int32 ExpressionIndex(FString Name)
{
    Name.ToLowerInline();
    for (const TCHAR* Separator : {TEXT("_"), TEXT(" "), TEXT("-")}) Name.ReplaceInline(Separator,TEXT(""));
    static const TCHAR* Names[] = {
        TEXT("calm"), TEXT("observing"), TEXT("arrogance"), TEXT("danger"), TEXT("focus"),
        TEXT("tension"), TEXT("pain"), TEXT("rage"), TEXT("resolve"), TEXT("fatigue"), TEXT("victory")
    };
    static_assert(UE_ARRAY_COUNT(Names)==Count);
    for (int32 I=0; I<Count; ++I) if (Name==Names[I]) return I;
    if (Name==TEXT("slightarrogance")) return Arrogance;
    if (Name==TEXT("dangerdetection")) return Danger;
    if (Name==TEXT("effort")) return Tension;
    if (Name==TEXT("anger")) return Rage;
    return INDEX_NONE;
}

// Presets replace individual defaults, so an incomplete cast file can still be auditioned.
static int32 LoadPresets(bool bBoss, FControls (&Sets)[Count])
{
    const TCHAR* Relative = TEXT("Art/Anim/faces.json");
    FString Path = FPaths::Combine(FPaths::ProjectDir(),Relative);
#if !UE_BUILD_SHIPPING
    // A runtime worktree shares the main project's Art tree.
    const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir());
    if (!FPaths::FileExists(Path) && Root.Contains(TEXT("/Saved/wt/")))
        Path = FPaths::Combine(Root,TEXT("../../.."),Relative);
#endif
    FString Source;
    if (!FPaths::FileExists(Path)) return 0;
    TSharedPtr<FJsonObject> RootObject;
    const TSharedPtr<FJsonObject>* CastSets = nullptr;
    if (!FFileHelper::LoadFileToString(Source,*Path) ||
        !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Source),RootObject) ||
        !RootObject.IsValid() || !RootObject->TryGetObjectField(bBoss?TEXT("boss"):TEXT("hero"),CastSets))
    {
        UE_LOG(LogTemp,Warning,TEXT("SkyRift could not read %s for %s"),*Path,bBoss?TEXT("boss"):TEXT("hero"));
        return 0;
    }
    int32 Loaded = 0;
    for (const auto& Entry : (*CastSets)->Values)
    {
        const int32 Index = ExpressionIndex(FString(*Entry.Key));
        const TSharedPtr<FJsonObject>* Set = nullptr;
        if (Index==INDEX_NONE || !Entry.Value->TryGetObject(Set)) continue;
        FControls Parsed;
        for (const auto& Pair : (*Set)->Values)
        {
            float Value;
            if (FStringView(*Pair.Key).StartsWith(TEXT("CTRL_expressions_")) && Pair.Value->TryGetNumber(Value) && FMath::IsFinite(Value))
                Parsed.Add(FName(*Pair.Key),rift::sat(Value));
        }
        if (Parsed.Num() || (*Set)->Values.IsEmpty())
        {
            Sets[Index] = MoveTemp(Parsed);
            ++Loaded;
        }
    }
    return Loaded;
}

// Measured one-unit rotations of the local MetaHuman archetype in degrees.
// Adduction and abduction differ. Compute vergence from the two actual eye origins.
struct FEye
{
    FName Joint, Blink, Widen, Up, Down, Left, Right;
    float LeftRange, RightRange;
};
static const FEye Eyes[] = {
    {"FACIAL_L_Eye","CTRL_expressions_eyeBlinkL","CTRL_expressions_eyeWidenL",
     "CTRL_expressions_eyeLookUpL","CTRL_expressions_eyeLookDownL","CTRL_expressions_eyeLookLeftL","CTRL_expressions_eyeLookRightL",42.3f,37.6f},
    {"FACIAL_R_Eye","CTRL_expressions_eyeBlinkR","CTRL_expressions_eyeWidenR",
     "CTRL_expressions_eyeLookUpR","CTRL_expressions_eyeLookDownR","CTRL_expressions_eyeLookLeftR","CTRL_expressions_eyeLookRightR",37.6f,42.3f}
};
}

// All mutable acting state lives on the game thread. The proxy consumes a snapshot.
struct FRiftFacePerformance
{
    bool bBoss;
    RiftFace::FControls Sets[RiftFace::Count], Controls;
    float Blend[RiftFace::Count]{};
    float LastClock=-1, Breath=0, EyeAlpha=1, Attention=1;
    bool bRepose=false;
    FVector Target = FVector::ZeroVector;
    FVector2D Fixation = FVector2D::ZeroVector;
    FVector2D Gaze[2] = {FVector2D::ZeroVector,FVector2D::ZeroVector};
#if !UE_BUILD_SHIPPING
    const TCHAR* ReviewShot = nullptr;
    float ReviewTime = 0;
#endif

    explicit FRiftFacePerformance(bool bOpponent) : bBoss(bOpponent)
    {
        using namespace RiftFace;
        // Quiet lids and a set jaw on the hero. The boss sneers on his left and opens up on release.
        auto Pair = [&](EExpression Pose, const TCHAR* Stem, float Hero, float Boss)
        {
            const FString Key = FString(TEXT("CTRL_expressions_"))+Stem;
            Sets[Pose].Add(FName(*(Key+TEXT("L"))),bBoss?Boss:Hero);
            Sets[Pose].Add(FName(*(Key+TEXT("R"))),bBoss?Boss:Hero);
        };
        Pair(Calm,TEXT("eyeRelax"),.14f,.08f);
        Pair(Observing,TEXT("eyeLidPress"),.10f,.20f);
        Pair(Observing,TEXT("browRaiseIn"),.07f,.04f);
        Sets[Arrogance].Add("CTRL_expressions_mouthDimpleL",bBoss?.37f:.08f);
        Sets[Arrogance].Add("CTRL_expressions_browRaiseOuterL",bBoss?.31f:.10f);
        Pair(Arrogance,TEXT("eyeRelax"),.08f,.23f);
        Pair(Danger,TEXT("eyeWiden"),.17f,.26f);
        Pair(Danger,TEXT("browRaiseIn"),.13f,.23f);
        Pair(Focus,TEXT("eyeLidPress"),.21f,.31f);
        Pair(Focus,TEXT("browDown"),.25f,.40f);
        Pair(Tension,TEXT("browDown"),.36f,.51f);
        Pair(Tension,TEXT("jawClench"),.56f,.71f);
        Pair(Tension,TEXT("mouthLipsPress"),.29f,.22f);
        Pair(Tension,TEXT("neckMastoidContract"),.16f,.34f);
        Pair(Pain,TEXT("browRaiseIn"),.32f,.46f);
        Pair(Pain,TEXT("eyeCheekRaise"),.42f,.56f);
        Pair(Pain,TEXT("eyeBlink"),.50f,.35f);
        Pair(Pain,TEXT("noseWrinkle"),.21f,.37f);
        Pair(Pain,TEXT("mouthStretch"),.19f,.32f);
        Sets[Pain].Add("CTRL_expressions_jawOpen",bBoss?.24f:.076f);
        Pair(Rage,TEXT("browDown"),.40f,.72f);
        Pair(Rage,TEXT("noseWrinkle"),.22f,.53f);
        Pair(Rage,TEXT("mouthUpperLipRaise"),.07f,.38f);
        Sets[Rage].Add("CTRL_expressions_jawOpen",bBoss?.41f:.08f);
        Pair(Resolve,TEXT("browDown"),.31f,.43f);
        Pair(Resolve,TEXT("jawClench"),.38f,.46f);
        Pair(Resolve,TEXT("mouthLipsPress"),.22f,.19f);
        Pair(Fatigue,TEXT("eyeRelax"),.31f,.39f);
        Pair(Fatigue,TEXT("mouthCornerDepress"),.11f,.21f);
        Sets[Fatigue].Add("CTRL_expressions_jawOpen",bBoss?.16f:.06f);
        Sets[Victory].Add("CTRL_expressions_mouthCornerPullL",bBoss?.33f:.16f);
        Sets[Victory].Add("CTRL_expressions_mouthCornerPullR",bBoss?.16f:.07f);
        Pair(Victory,TEXT("eyeCheekRaise"),.13f,.25f);

        const int32 Loaded = LoadPresets(bBoss,Sets);
        UE_LOG(LogTemp,Display,TEXT("SkyRift %s face: %d/%d authored presets, defaults for remaining"),
            bBoss?TEXT("boss"):TEXT("hero"),Loaded,int32(Count));

        // Keep the cast's asymmetries and stronger authored values. Focus constricts the
        // eye aperture. Resolve releases the squint and takes the load in the jaw.
        auto Emphasize = [&](EExpression Pose, const TCHAR* Stem, float Left, float Right)
        {
            const FString Key = FString(TEXT("CTRL_expressions_"))+Stem;
            float& L = Sets[Pose].FindOrAdd(FName(*(Key+TEXT("L"))));
            L = FMath::Max(L,Left);
            float& R = Sets[Pose].FindOrAdd(FName(*(Key+TEXT("R"))));
            R = FMath::Max(R,Right);
        };
        Emphasize(Focus,TEXT("browDown"),bBoss?.54f:.48f,bBoss?.64f:.53f);
        Emphasize(Focus,TEXT("eyeLidPress"),bBoss?.28f:.35f,bBoss?.37f:.32f);
        Emphasize(Focus,TEXT("eyeLowerLidUp"),bBoss?.13f:.22f,bBoss?.16f:.20f);
        Emphasize(Resolve,TEXT("jawClench"),bBoss?.74f:.57f,bBoss?.61f:.62f);
        Emphasize(Resolve,TEXT("mouthLipsPress"),bBoss?.33f:.29f,bBoss?.28f:.32f);
        Emphasize(Resolve,TEXT("browDown"),bBoss?.43f:.35f,bBoss?.51f:.41f);
        Emphasize(Resolve,TEXT("eyeLowerLidUp"),.16f,.14f);
        if (!bBoss)
        {
            Emphasize(Calm,TEXT("mouthCornerPull"),.14f,.075f);
            Emphasize(Focus,TEXT("eyeSquintInner"),.42f,.39f);
            Emphasize(Resolve,TEXT("browRaiseOuter"),.08f,.05f);
            Emphasize(Resolve,TEXT("mouthDimple"),.22f,.13f);
        }
        // A different neutral posture survives the first blink. In the
        // supplied portraits the guardian's outer brow rides high even in
        // three-quarter profile while the hero keeps the lids relaxed.
        if(bBoss)
        {
            Emphasize(Arrogance,TEXT("browRaiseOuter"),.29f,.19f);
            Emphasize(Arrogance,TEXT("mouthCornerPull"),.38f,.085f);
            Emphasize(Arrogance,TEXT("mouthDimple"),.42f,.11f);
            Emphasize(Arrogance,TEXT("eyeLidPress"),.29f,.21f);
            Emphasize(Pain,TEXT("noseWrinkle"),.33f,.49f);
            Emphasize(Pain,TEXT("mouthStretch"),.36f,.51f);
            Emphasize(Rage,TEXT("browDown"),.85f,.81f);
            Emphasize(Rage,TEXT("mouthUpperLipRaise"),.49f,.41f);
            Emphasize(Resolve,TEXT("browDown"),.69f,.67f);
            Emphasize(Resolve,TEXT("mouthCornerDepress"),.16f,.12f);
        }
        else
        {
            Emphasize(Calm,TEXT("browRaiseOuter"),.103f,.068f);
            Emphasize(Calm,TEXT("eyeLowerLidUp"),.11f,.12f);
            Emphasize(Calm,TEXT("mouthDimple"),.19f,.07f);
            Emphasize(Observing,TEXT("browRaiseOuter"),.14f,.075f);
            Emphasize(Tension,TEXT("mouthLipsPress"),.32f,.39f);
            Emphasize(Focus,TEXT("browDown"),.56f,.59f);
            Emphasize(Focus,TEXT("browRaiseOuter"),.17f,.12f);
            Emphasize(Resolve,TEXT("browRaiseOuter"),.12f,.09f);
            Emphasize(Resolve,TEXT("mouthCornerDepress"),.07f,.093f);
            Emphasize(Pain,TEXT("mouthStretch"),.25f,.31f);
        }
        // RigLogic can cache raw-control indices by curve count. Keep the same keys even at zero.
        for (const auto& Set : Sets) for (const auto& It : Set) Controls.FindOrAdd(It.Key);
        for (const FEye& Eye : Eyes)
            for (FName Key : {Eye.Blink,Eye.Widen,Eye.Up,Eye.Down,Eye.Left,Eye.Right}) Controls.FindOrAdd(Key);
    }

    // Sample the action on the same clock as its contact window. Absolute
    // times keep retries, hit stop and buffered counterattacks deterministic.
    // Only the existing controls change. RigLogic retains its curve indices.
    void CombatBeat(const rift::Duel& S,float HitAge,float& Blink,FVector2D& Look)
    {
        using rift::sstep;
        const auto Pulse=[](float Age,float Start,float Peak,float Hold,float End)
        {
            return rift::sstep(Start,Peak,Age)*rift::sstep(End,Hold,Age);
        };
        const float Wince=Pulse(HitAge,0.f,.047f,.079f,.205f);
        const float Released=Pulse(HitAge,.063f,.148f,.199f,.392f);
        const float Recover=sstep(.061f,.245f,HitAge);
        const float EvadeAge=S.t-S.dashAt;
        // The hero looks along the escape route before dipping the torso.
        // Both eyes return to the enemy well before the dash can cancel.
        const float Glance=Pulse(EvadeAge,0.f,.036f,.083f,.195f)*Recover;
        const float Lift=Pulse(S.t-S.jumpAt,0.f,.062f,.135f,.288f)*Recover;
        const float Touch=Pulse(S.t-S.landAt,0.f,.040f,.081f,.223f)*Recover;
        const float Intercept=Pulse(S.t-FMath::Max(S.parryAt,S.blockAt),0.f,.049f,.104f,.29f);
        const float AttackAge=S.t-S.slashAt;
        const float SpellAge=S.t-S.castTime;
        const float EnemyBeat=S.dangerous()?S.t-S.aiHit+(S.ai==rift::Intent::Horizon?.28f:0.f):-99.f;
        const float Contact=bBoss?EnemyBeat:FMath::Min(AttackAge-.47f*S.strikeTime,SpellAge-.47f);
        const float Read=bBoss?FMath::Max(Pulse(AttackAge,0.f,.046f,.084f,.185f),
                                         Pulse(SpellAge,.021f,.076f,.173f,.288f)):
                               Pulse(EnemyBeat,-.385f,-.322f,-.221f,-.084f);
        const float Gather=Pulse(Contact,-.177f,-.113f,-.073f,.041f)*Recover;
        const float Out=Pulse(Contact,-.064f,.021f,.081f,bBoss?.291f:.19f)*Recover;
        const float ClampJaw=bBoss?Gather:FMath::Max(Gather,Intercept*Recover);
        const float Squeeze=bBoss?.43f*Gather:.45f*Gather+.48f*Touch+.48f*ClampJaw;
        const float Effort=bBoss?Out:Out*(S.heavy||SpellAge<.8f?.97f:.58f);

        // A short glance towards the moving hand, then back to the eyes.
        // Positive horizontal rotations are anatomical left on these meshes.
        Look.Y=-Read*Recover*(bBoss?3.9f:3.25f)-2.4f*Wince;
        if(!bBoss)
        {
            Look.X=-6.2f*Glance*rift::dot(S.rollDir,rift::cross(S.pf,rift::Y));
            Look.Y+=4.4f*Lift-1.6f*Touch;
        }
        else
        {
            // Lead a sidestepping target by a fraction of a stride.
            Look.X=-3.4f*Glance*rift::dot(S.rollDir,rift::cross(S.ef,rift::Y));
        }
        const float Vigil=FMath::Max3(Read,Glance,FMath::Max(ClampJaw,Out));
        Blink=FMath::Max(Blink*(1.f-Vigil),Wince*(bBoss?.54f:.66f));
        const float Exert=Effort*(bBoss?.178f:.093f)+Released*(bBoss?.093f:.051f);
        Controls.FindOrAdd("CTRL_expressions_jawOpen")+=Exert;
        Controls.FindOrAdd("CTRL_expressions_neckThroatExhale")+=.29f*Effort+.21f*Released;
        for(const auto Key:{"CTRL_expressions_jawClenchL","CTRL_expressions_jawClenchR"})
        {
            float& V=Controls.FindOrAdd(FName(Key));
            V=(V+.234f*ClampJaw)*(1.f-.74f*Effort-.31f*Released);
        }
        for(const auto Key:{"CTRL_expressions_mouthLipsPressL","CTRL_expressions_mouthLipsPressR"})
        {
            float& V=Controls.FindOrAdd(FName(Key));
            V=(V+.16f*ClampJaw)*(1.f-.89f*Effort-.45f*Released);
        }
        Controls.FindOrAdd("CTRL_expressions_eyeLowerLidUpL")+=.173f*Squeeze+.095f*Wince;
        Controls.FindOrAdd("CTRL_expressions_eyeLowerLidUpR")+=.159f*Squeeze+.119f*Wince;
        Controls.FindOrAdd("CTRL_expressions_browRaiseInL")+=.092f*Read*Recover;
        Controls.FindOrAdd("CTRL_expressions_browRaiseInR")+=.073f*Read*Recover;
        Controls.FindOrAdd("CTRL_expressions_noseNostrilDilateL")+=.105f*Gather;
        Controls.FindOrAdd("CTRL_expressions_noseNostrilDilateR")+=.117f*Gather;
    }

    void Act(const rift::Duel& S, bool bReset, const FVector* TargetWorld, float BreathPhase)
    {
        using namespace RiftFace;
        using rift::sstep;
        bReset |= LastClock<0 || S.clock<LastClock;
        const float Dt = bReset?0.f:S.clock-LastClock;
        LastClock = S.clock;
        const float Ult = S.ult();
        const float Strike = S.t-S.slashAt;
        const float CastAge = S.t-S.castTime;
        const float HitAge = S.t-(bBoss?S.hitAt:S.damageAt);
        const bool bTitle = S.state==rift::State::Title;
        const bool bWin = S.state==(bBoss?rift::State::Lost:rift::State::Won);
        const bool bYield = bBoss && S.ai==rift::Intent::Yield;
        const bool bReveal = bBoss && S.revealing();
        const float TitleBeat = FMath::Fmod(S.clock,7.f);
        // The portrait starts on Q, independently of the ready hold.
        const float Awake = !bBoss && Ult>=0 ? rift::anim::awakeningAge(S) : -10.f;
        const bool bPortrait = Awake>=-1.f && Awake<.60f;
        bRepose=!bBoss&&(bTitle||bPortrait);
        const float Exertion = bBoss?sstep(70,0,S.seal):FMath::Max(sstep(65,0,S.stamina),sstep(45,0,S.hp));

        float Weights[Count]{};
        auto Layer = [&](EExpression Pose, float W)
        {
            for (float& Weight : Weights) Weight *= 1.f-W;
            Weights[Pose] += W;
        };
        Layer(Calm,1.f);
        Layer(Observing,S.engaged?.82f:.36f);
        if (bBoss && !S.engaged) Layer(Arrogance,.74f);
        Layer(Fatigue,Exertion*.58f);
        float Intensity = 0;
        if (bTitle)
        {
            // Each seven-second portrait starts at rest. Notice the opponent's
            // guard, narrow the eyes, then commit before easing out on a breath.
            if (!bBoss) Layer(Calm,1.f);
            Layer(Focus,sstep(2.33f,2.77f,TitleBeat)*sstep(4.32f,3.83f,TitleBeat));
            Layer(Resolve,sstep(3.24f,3.76f,TitleBeat)*sstep(5.96f,5.05f,TitleBeat));
        }
        else if (bBoss)
        {
            if (S.ai==rift::Intent::Pursue || S.ai==rift::Intent::Circle) Layer(Focus,.67f);
            if (S.phase2) Layer(Resolve,.55f);
            if (S.ai==rift::Intent::Wounded || bYield) Layer(Fatigue,.89f);
            if (S.guardUntil>S.t) Layer(Arrogance,.90f);
            if (S.ai==rift::Intent::Wounded && S.aiAt==S.parryAt)
            {
                Layer(Danger,sstep(.32f,.11f,S.t-S.parryAt));
                Layer(Rage,sstep(.085f,.24f,S.t-S.parryAt));
            }
            // Brace on seeing the hand move, before a dart can make contact.
            if (S.charging || Strike<S.strikeTime*.47f) Layer(Danger,.52f);
            if (S.dangerous())
            {
                const float ToHit = S.untill()-(S.ai==rift::Intent::Horizon?.28f:0.f);
                Intensity = sstep(-.40f,-.08f,ToHit);
                // Spears and the horizon sweep start with a small sneer.
                // Melee takes the load high in the nose and upper lip.
                const bool bSpell=S.ai==rift::Intent::Spears || S.ai==rift::Intent::Horizon;
                Layer(bSpell?Arrogance:Rage,.86f*sstep(.42f,.16f,S.t-S.aiAt));
                Layer(Tension,Intensity*(bSpell?.47f:.28f));
                Layer(Rage,sstep(.28f,.05f,ToHit)*Intensity);
            }
            if (bReveal)
            {
                const float Age=S.cutaway();
                Layer(Pain,1.f);
                Layer(Arrogance,sstep(.078f,.255f,Age));
                Layer(Rage,sstep(.36f,.544f,Age));
                Layer(Resolve,sstep(.594f,.75f,Age));
            }
        }
        else
        {
            Layer(Focus,S.engaged?.52f:.12f);
            Layer(Danger,sstep(.84f,.47f,S.untill())*sstep(.11f,.30f,S.untill()));
            const float ParryAge = S.t-S.parryAt;
            // Track a close incoming blade before the ward intercept.
            const bool bBlade=S.ai==rift::Intent::Slash || S.ai==rift::Intent::Thrust;
            const float Read=bBlade ? sstep(.32f,.21f,S.untill())*sstep(-.05f,.04f,S.untill()) : 0.f;
            Layer(Resolve,FMath::Max(Read,S.guard()));
            Layer(Focus,sstep(.22f,.065f,ParryAge));
            Layer(Arrogance,.74f*sstep(.16f,.31f,ParryAge)*sstep(.86f,.49f,ParryAge));
            const float Attack = sstep(S.strikeTime,S.strikeTime*.56f,Strike);
            Intensity = FMath::Max3(Attack,sstep(.63f,.44f,CastAge),S.drawStrength());
            if (S.charging || (S.queued && S.t<=S.queuedUntil) || S.t-S.dashAt<.20f) Layer(Focus,.90f);
            Layer(Tension,Intensity*(S.heavy && Attack>0?.94f:.71f));
            if (CastAge<.42f) Layer(Resolve,.93f*sstep(.42f,.18f,CastAge));
            if (S.ready()) Layer(Focus,.94f);
            if (Ult>=0)
            {
                Layer(Focus,1.f);
                Layer(Resolve,sstep(.10f,.23f,Awake));
                Layer(Rage,.83f*sstep(.90f,1.15f,Ult)*sstep(1.63f,1.32f,Ult));
            }
        }
        if (!S.revealing() && Ult<0)
        {
            const float PainWeight=sstep(.37f,.064f,HitAge);
            Layer(Pain,PainWeight);
            if (bBoss) Layer(Rage,.34f*PainWeight);
        }
        if (S.over()) Layer(bWin?Victory:Fatigue,sstep(.03f,.72f,S.elapsed));

        // Eyes and brow lead the wind-up. Relax more slowly after the hit.
        const bool bAccent=bBoss ? (S.dangerous() && S.t-S.aiAt<.15f) || S.guardUntil>S.t :
            S.t-S.parryAt<.12f || S.charging;
        const float Rate = (bAccent || Weights[Pain]>.55f || Weights[Danger]>.4f)?68.f:(Intensity>.1f || bPortrait || bReveal)?33.f:13.f;
        for (auto& It : Controls) It.Value = 0;
        for (int32 I=0; I<Count; ++I)
        {
            Blend[I] = rift::lerp(Blend[I],Weights[I],bReset?1.f:rift::damp(Rate,Dt));
            for (const auto& Pair : Sets[I]) Controls[Pair.Key] += Pair.Value*Blend[I];
        }

        // Follow the chest when the body graph is available. The eye clock respects pause and retry.
        if (bReset) Breath = bBoss?2.4f:.34f;
        Breath = BreathPhase>=0?BreathPhase:FMath::Fmod(Breath+Dt*rift::tau*((bBoss?.31f:.24f)+.23f*Exertion),rift::tau);
        const float Air = (.18f+.23f*Exertion)*(1-.78f*Intensity);
        const float Catch = sstep(-.075f,.038f,Awake)*sstep(.17f,.066f,Awake);
        const float Release = sstep(.18f,.31f,Awake)*sstep(.56f,.37f,Awake);
        const float Flow = FMath::Sin(Breath)*Air*(1.f-Catch-Release)+.54f*Catch-.38f*Release;
        const float Inhale = FMath::Max(0.f,Flow), Exhale = FMath::Max(0.f,-Flow);
        Controls.FindOrAdd("CTRL_expressions_neckThroatInhale") += Inhale;
        Controls.FindOrAdd("CTRL_expressions_neckThroatExhale") += Exhale;
        Controls.FindOrAdd("CTRL_expressions_noseNostrilDilateL") += Inhale*.57f;
        Controls.FindOrAdd("CTRL_expressions_noseNostrilDilateR") += Inhale*.52f;
        Controls.FindOrAdd("CTRL_expressions_jawOpen") += .094f*Catch+Exhale*(bBoss?.19f:.16f)*(1.f-Blend[Resolve]);
        Controls.FindOrAdd("CTRL_expressions_eyeRelaxL") += Exhale*.24f;
        Controls.FindOrAdd("CTRL_expressions_eyeRelaxR") += Exhale*.21f;

        const float Time = S.clock+(bBoss?1.14f:0.f);
        const uint32 Epoch = uint32(Time/4.2f);
        const float BlinkAge = bTitle ? TitleBeat-(TitleBeat<4.f?2.16f:5.76f) :
            FMath::Fmod(Time,4.2f)-1.5f-1.6f*rift::rnd(Epoch+77);
        float Blink = sstep(0,.05f,BlinkAge)*sstep(bBoss?.17f:.22f,.085f,BlinkAge);
        if (Intensity>.25f || S.revealing() || (Ult>=0 && !S.over())) Blink = 0;
        // A two-frame snap at 30 Hz, with brief lid overshoot before the jaw sets.
        if (bPortrait) Blink = sstep(.095f,.018f,Awake);
        if (bReveal) Blink = .76f*sstep(.225f,.135f,S.cutaway());
        if (S.over() && !bWin) Blink = FMath::Max(Blink,sstep(.14f,.61f,S.elapsed));
        if (bPortrait)
        {
            // Around 5.3 mm per unit of browDown on the fitted Hero.
            // Keep the rise in the outer tails while drawing the inner
            // ends down ~1.5 mm in the shot instead of after the cut.
            const float Set=rift::anim::browSet(Awake);
            const float Grip=sstep(-.15f,-.04f,Awake)*sstep(.60f,.37f,Awake);
            auto Knit = [&](FName Key, float Rest, float Pressure)
            {
                float& Value=Controls.FindOrAdd(Key);
                Value=rift::lerp(Value,Rest,Grip)+Pressure*Set;
            };
            Knit("CTRL_expressions_browDownL",.32f,.275f);
            Knit("CTRL_expressions_browDownR",.35f,.295f);
            Controls.FindOrAdd("CTRL_expressions_eyeLowerLidUpL") += .16f*Set;
            Controls.FindOrAdd("CTRL_expressions_eyeLowerLidUpR") += .14f*Set;
            for (FName K : {FName("CTRL_expressions_eyeSquintInnerL"),FName("CTRL_expressions_eyeSquintInnerR"),
                            FName("CTRL_expressions_eyeLidPressL"),FName("CTRL_expressions_eyeLidPressR")})
                Controls.FindOrAdd(K) *= 1.f-Blink;
        }
        if (bReveal)
        {
            // A breath catches on the wound. The eyes reopen first,
            // then the sneer breaks into a short exhale through the teeth.
            // Close the mouth before the stare holds (81:25.44).
            const float Beat=S.cutaway();
            const float CatchBreath=sstep(.009f,.102f,Beat)*sstep(.237f,.104f,Beat);
            const float Snarl=sstep(.308f,.458f,Beat)*sstep(.634f,.504f,Beat);
            const float Settle=sstep(.56f,.697f,Beat);
            Controls.FindOrAdd("CTRL_expressions_jawOpen")+=CatchBreath*.114f+Snarl*.124f;
            Controls.FindOrAdd("CTRL_expressions_jawOpen")*=1.f-.96f*Settle;
            Controls.FindOrAdd("CTRL_expressions_mouthLipsTogetherUL")+=Settle*.43f;
            Controls.FindOrAdd("CTRL_expressions_mouthLipsTogetherUR")+=Settle*.43f;
            Controls.FindOrAdd("CTRL_expressions_mouthLipsTogetherDL")+=Settle*.31f;
            Controls.FindOrAdd("CTRL_expressions_mouthLipsTogetherDR")+=Settle*.31f;
            Controls.FindOrAdd("CTRL_expressions_eyeWidenL")+=.29f*Snarl;
            Controls.FindOrAdd("CTRL_expressions_eyeWidenR")+=.25f*Snarl;
            Controls.FindOrAdd("CTRL_expressions_mouthDimpleL")+=.22f*Snarl;
        }
        // Relax the mouth in repose. Let jaw and lip seal travel
        // together until a shout or a true hit overrides that expression.
        if(bTitle||bPortrait)
        {
            for(const auto Key:{"CTRL_expressions_mouthCornerDepressL","CTRL_expressions_mouthCornerDepressR"})
                Controls.FindOrAdd(FName(Key))*=.24f;
            for(const auto Key:{"CTRL_expressions_mouthCornerPullL","CTRL_expressions_mouthCornerPullR"})
                Controls.FindOrAdd(FName(Key))*=bBoss?.53f:.12f;
            Controls.FindOrAdd("CTRL_expressions_jawOpen")+=bBoss?.064f:bPortrait?.084f:.022f;
            for(const auto Key:{"CTRL_expressions_eyeWidenL","CTRL_expressions_eyeWidenR"})
                Controls.FindOrAdd(FName(Key))+=bBoss?.218f:.121f;
            Controls.FindOrAdd("CTRL_expressions_eyeSquintInnerL")+=.083f;
            Controls.FindOrAdd("CTRL_expressions_eyeSquintInnerR")+=.083f;
        }
        if(bTitle)
        {
            if(!bBoss)
            {
                for(const auto Key:{"CTRL_expressions_eyeLowerLidUpL","CTRL_expressions_eyeLowerLidUpR",
                                    "CTRL_expressions_eyeCheekRaiseL","CTRL_expressions_eyeCheekRaiseR"})
                    Controls.FindOrAdd(FName(Key))*=.24f;
                for(const auto Key:{"CTRL_expressions_browDownL","CTRL_expressions_browDownR"})
                    Controls.FindOrAdd(FName(Key))+=.217f;
                Controls.FindOrAdd("CTRL_expressions_jawOpen")*=.23f;
                // Ease the pull below the corners without opening the lips.
                // Keep the combat expressions at their authored strengths.
                for(const auto Key:{"CTRL_expressions_mouthDimpleL","CTRL_expressions_mouthDimpleR",
                                    "CTRL_expressions_mouthCornerDepressL","CTRL_expressions_mouthCornerDepressR"})
                    Controls.FindOrAdd(FName(Key))*=.12f;
                for(const auto Key:{"CTRL_expressions_mouthLipsPressL","CTRL_expressions_mouthLipsPressR"})
                    Controls.FindOrAdd(FName(Key))*=.45f;
                // The rig drives the masseters independently. Keep the
                // determined eyes, without a clenched jaw in the portrait.
                for(const auto Key:{"CTRL_expressions_jawClenchL","CTRL_expressions_jawClenchR"})
                    Controls.FindOrAdd(FName(Key))*=.10f;
            }
            const float HalfSmile=sstep(.41f,1.05f,TitleBeat)*sstep(2.36f,1.52f,TitleBeat);
            Controls.FindOrAdd("CTRL_expressions_mouthCornerPullL")+=HalfSmile*(bBoss?.12f:.18f);
            Controls.FindOrAdd("CTRL_expressions_eyeCheekRaiseL")+=HalfSmile*.105f;
            Controls.FindOrAdd("CTRL_expressions_browRaiseOuterR")+=HalfSmile*.166f;
        }
        if (bBoss && (bTitle || bReveal))
        {
            // The guardian holds eye contact. The half-smile dissolves
            // as the brow closes, with tension kept off the lower cheek.
            const float Press=S.phase2?1.f:0.f;
            const float Smirk=(1.f-Press)*sstep(2.78f,3.54f,TitleBeat)*sstep(4.23f,3.73f,TitleBeat);
            const float Taunt=Press*sstep(3.21f,3.77f,TitleBeat)*sstep(4.39f,3.94f,TitleBeat);
            const float Scowl=Press*(1.f-Taunt);
            const float Approach=(1.f-Press)*(1.f-Smirk);
            for (int32 I=0;I<2;++I)
            {
                auto Set=[&](const TCHAR* Name,float Value)
                {
                    Controls.FindOrAdd(FName(*(FString(TEXT("CTRL_expressions_"))+Name+(I?TEXT("R"):TEXT("L")))))=Value;
                };
                Set(TEXT("browDown"),.434f+.272f*Press+.023f*I+.135f*Scowl);
                Set(TEXT("browRaiseOuter"),.146f+.134f*Press);
                Set(TEXT("eyeWiden"),.384f+.159f*Press+.133f*Scowl+.126f*Approach);
                Set(TEXT("eyeLidPress"),.058f-.045f*Press+.087f*Smirk+.098f*Taunt);
                Set(TEXT("eyeLowerLidUp"),.084f-.031f*Press+.236f*Smirk+.116f*Taunt);
                Set(TEXT("eyeCheekRaise"),.016f);
                Set(TEXT("eyeSquintInner"),.029f+.114f*Scowl);
                Set(TEXT("noseNostrilDilate"),.126f+.074f*Scowl);
                Set(TEXT("noseWrinkle"),.009f+.105f*Scowl);
                // Raise the corner, not the whole cheek. In the fire form
                // the smirk should give way to a straight, tense mouth.
                Set(TEXT("mouthDimple"),.011f+.017f*Smirk);
                Set(TEXT("mouthCornerPull"),.035f+(I?.206f:.213f)*Smirk+(I?.241f:.073f)*Taunt-.029f*Scowl);
                Set(TEXT("mouthCornerUp"),.047f+(I?.258f:.289f)*Smirk+(I?.35f:.091f)*Taunt-.037f*Scowl);
                Set(TEXT("mouthCornerDepress"),.139f*Scowl+.147f*Approach);
                Set(TEXT("mouthLipsPress"),.038f+.066f*Scowl);
                Set(TEXT("mouthStretch"),.028f+.037f*Smirk);
                Set(TEXT("jawClench"),.028f+.087f*Scowl);
                Set(TEXT("mouthUpperLipRaise"),.078f*Approach+.027f*Scowl);
            }
            // A short intake before the attack and an exhale on the last syllable.
            const float GuardianJawBreath=Press*(.103f*sstep(2.5f,2.8f,TitleBeat)*sstep(3.14f,2.87f,TitleBeat)
                                +.051f*sstep(3.58f,3.72f,TitleBeat)*sstep(4.08f,3.75f,TitleBeat));
            Controls.FindOrAdd("CTRL_expressions_jawOpen")=.009f+.069f*Approach+.008f*Scowl+.058f*Taunt+GuardianJawBreath;
        }
        FVector2D CombatLook=FVector2D::ZeroVector;
        bool bLive=S.state==rift::State::Fight && Ult<0.f && !S.ready() && S.cutaway()>=.94f;
#if !UE_BUILD_SHIPPING
        bLive=bLive&&!RiftAtelier::Active();
#endif
        if(bLive)CombatBeat(S,HitAge,Blink,CombatLook);
        for (const FEye& Eye : Eyes)
        {
            Controls[Eye.Blink] = rift::lerp(Controls[Eye.Blink],1.f,Blink);
            if (bPortrait) Controls[Eye.Widen] += .17f*sstep(.04f,.109f,Awake)*sstep(.217f,.11f,Awake);
            Controls[Eye.Widen] *= 1.f-Controls[Eye.Blink];
        }
        for (auto& It : Controls) It.Value = rift::sat(It.Value);

        Target = TargetWorld?*TargetWorld:RiftSpace::Cm(bBoss?S.player+rift::Y*1.72f:S.enemy+rift::Y*1.87f);
        // Glance down at the guard, then acquire the other fighter's eyes before
        // the brows catch up. Keep vergence on the target through the lens move.
        if (bTitle) Target.Z -= 52.*sstep(.98f,1.16f,TitleBeat)*sstep(2.31f,2.22f,TitleBeat);
        const uint32 Beat = uint32(Time/.82f);
        Attention = 1.f-.62f*Blend[Pain]-.33f*Blend[Fatigue];
        Fixation = (bPortrait || bTitle || bReveal) ? FVector2D::ZeroVector :
            FVector2D(rift::rnd(Beat+891)-.5f,rift::rnd(Beat+333)-.70f)*(1.36f-Intensity);
        if(bLive)Fixation+=CombatLook;
        if (bReveal)
        {
            Attention = sstep(.14f,.24f,S.cutaway());
            Fixation.Y = -9.*(1.-Attention);
        }
        // The eyes leave the hands while the upper lids are still lifting.
        // Keep the final hold on the other actor's eyes across the lens cut.
        if (bPortrait) Fixation.Y=-3.2f*sstep(.104f,.048f,Awake);
        if(bBoss&&bTitle)Fixation.Y-=S.phase2?2.16:4.08;
        EyeAlpha = bReset?1.f:rift::damp(45.f,Dt);
#if !UE_BUILD_SHIPPING
        // The studio clock is held during a still. Resolve both eyes on a
        // new stage mark even if the body pose has the same timestamp.
        if(!bBoss && RiftAtelier::Active() && RiftAtelier::Desk().Now().Watch)
            EyeAlpha=1.f;
        static const bool bReview = FParse::Param(FCommandLine::Get(),TEXT("RiftMotion"));
        if (bReview && !bTitle && !S.over() && Ult<0 && (HitAge<.42f || Strike<.42f ||
            CastAge<.46f || S.t-S.parryAt<.32f || (S.dangerous() && S.t-S.aiAt<.40f)))
            UE_LOG(LogTemp,Display,TEXT("Rift expression %s t=%.4f clock=%.4f focus=%.3f resolve=%.3f tension=%.3f pain=%.3f rage=%.3f sneer=%.3f"),
                bBoss?TEXT("Boss"):TEXT("Hero"),S.t,S.clock,Blend[Focus],Blend[Resolve],Blend[Tension],
                Blend[Pain],Blend[Rage],Blend[Arrogance]);
        ReviewShot = bReview ? (bTitle?TEXT("title"):bReveal?TEXT("reveal"):bPortrait?TEXT("seal"):nullptr) : nullptr;
        ReviewTime = bTitle?TitleBeat:bReveal?S.cutaway():Awake;
#endif
    }

    float Aim(const USkeletalMeshComponent& Face)
    {
        const auto* Body = Cast<USkeletalMeshComponent>(Face.GetAttachParent());
        if (!Body || !Face.GetSkeletalMeshAsset()) return 0.f;
        const FReferenceSkeleton& Ref = Face.GetSkeletalMeshAsset()->GetRefSkeleton();
        const FName Head("head");
        const int32 HeadIndex = Ref.FindBoneIndex(Head);
        if (HeadIndex==INDEX_NONE) return 0.f;
        const FTransform HeadRef = FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,HeadIndex);
        const FTransform HeadWorld = Body->GetSocketTransform(Head);
        // Undo the evaluated head turn, including its non-identity reference rotation.
        const FVector Neutral = HeadRef.TransformPosition(HeadWorld.InverseTransformPosition(Target));
#if !UE_BUILD_SHIPPING
        double Error = 0;
#endif
        for (int32 I=0; I<2; ++I)
        {
            const RiftFace::FEye& Eye = RiftFace::Eyes[I];
            const int32 Index = Ref.FindBoneIndex(Eye.Joint);
            if (Index==INDEX_NONE) continue;
            const FVector D = Neutral-FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,Index).GetTranslation();
            // The assembled head looks along mesh +Y, anatomical left is +X.
            const float Lock = Attention*rift::sstep(-.22f,.25f,float(D.GetSafeNormal().Y));
            const double Yaw = FMath::RadiansToDegrees(FMath::Atan2(D.X,D.Y));
            const double Pitch = FMath::RadiansToDegrees(FMath::Atan2(D.Z,D.Size2D()));
            const FVector2D Goal(FMath::Clamp(Yaw,-27.,27.),FMath::Clamp(Pitch,-22.,17.));
            Gaze[I] += (Goal*Lock+Fixation-Gaze[I])*EyeAlpha;
#if !UE_BUILD_SHIPPING
            if (ReviewShot) Error = FMath::Max(Error,(Gaze[I]-FVector2D(Yaw,Pitch)).Size());
#endif
            Controls[Eye.Left] = rift::sat(Gaze[I].X/Eye.LeftRange);
            Controls[Eye.Right] = rift::sat(-Gaze[I].X/Eye.RightRange);
            // RigLogic couples upward gaze to upper-lid lift. Relax vertical
            // tracking under a fully shut lid to avoid exposing a sliver of white.
            const float Track=1.f-rift::sstep(.76f,.99f,Controls[Eye.Blink]);
            Controls[Eye.Up] = rift::sat(Gaze[I].Y/29.7)*Track;
            Controls[Eye.Down] = rift::sat(-Gaze[I].Y/39.9)*Track;
        }
        // When looking down from a raised chin the upper lid follows the
        // iris. Release the brow and lip press, keep the lower lid seated.
        // This response travels with the actual gaze, independent of lens.
        const float Lowered=bRepose?rift::sstep(4.f,16.f,float(-.5*(Gaze[0].Y+Gaze[1].Y))):0.f;
        if(Lowered>0.f)
        {
            auto Relax=[&](const TCHAR* Name,float Value)
            {
                for(const TCHAR* Side:{TEXT("L"),TEXT("R")})
                {
                    float& V=Controls.FindOrAdd(FName(*(FString(TEXT("CTRL_expressions_"))+Name+Side)));
                    V=rift::lerp(V,Value,Lowered);
                }
            };
            Relax(TEXT("browDown"),.084f);
            Relax(TEXT("browRaiseIn"),.152f);
            Relax(TEXT("browRaiseOuter"),.041f);
            Relax(TEXT("eyeSquintInner"),.016f);
            Relax(TEXT("eyeLowerLidUp"),.105f);
            Relax(TEXT("eyeLidPress"),.178f);
            Relax(TEXT("eyeRelax"),.20f);
            Relax(TEXT("mouthDimple"),.0f);
            Relax(TEXT("mouthLipsPress"),.048f);
            Relax(TEXT("mouthCornerDepress"),.008f);
            Relax(TEXT("mouthCornerPull"),.021f);
            Relax(TEXT("mouthCornerUp"),.119f);
            Relax(TEXT("mouthStretch"),.019f);
            Relax(TEXT("mouthLowerLipDepress"),.023f);
            Relax(TEXT("mouthUpperLipRaise"),.0f);
            Relax(TEXT("mouthLipsTogetherD"),.127f);
            Relax(TEXT("mouthLipsTogetherU"),.234f);
            Relax(TEXT("noseNostrilDilate"),.048f);
            for(const auto& Eye : RiftFace::Eyes)
                Controls[Eye.Widen]*=1.f-.413f*Lowered;
            float& Jaw=Controls.FindOrAdd("CTRL_expressions_jawOpen");
            Jaw=rift::lerp(Jaw,.121f,Lowered);
        }
#if !UE_BUILD_SHIPPING
        // Inputs to RigLogic only. The replay sheets remain the check on the rendered eyes.
        if (ReviewShot)
            UE_LOG(LogTemp,Display,TEXT("Rift acting %s %s %.4f %.2f %.2f %.2f %.2f %.2f %.3f %.3f %.3f %.3f %.3f"),
                bBoss?TEXT("Boss"):TEXT("Hero"),ReviewShot,ReviewTime,
                Gaze[0].X,Gaze[0].Y,Gaze[1].X,Gaze[1].Y,Error,Controls[RiftFace::Eyes[0].Blink],
                Controls.FindRef("CTRL_expressions_browDownL"),Controls.FindRef("CTRL_expressions_eyeLowerLidUpL"),
                Controls.FindRef("CTRL_expressions_jawClenchL"),Controls.FindRef("CTRL_expressions_neckThroatInhale"));
#endif
        // Ease the chin out as the jaw opens. Upward gaze leaves the
        // portrait and lip seal entirely in the original facial rig.
        return Lowered*rift::sstep(.30f,.14f,Controls.FindRef("CTRL_expressions_jawOpen"));
    }
};

struct FRiftFaceProxy final : FAnimInstanceProxy
{
    FAnimNode_CopyPoseFromMesh CopyPose;
    FBlendedHeapCurve Curves;
    FVector Aspect=FVector::OneVector;
    FName HeadJoint=TEXT("head");

    explicit FRiftFaceProxy(UAnimInstance* Instance) : FAnimInstanceProxy(Instance)
    {
        CopyPose.bUseAttachedParent = true;
    }

    virtual void PreUpdate(UAnimInstance* Instance, float Dt) override
    {
        FAnimInstanceProxy::PreUpdate(Instance,Dt);
        CopyPose.PreUpdate(Instance);
        const auto& Performance = CastChecked<URiftFighterFace>(Instance)->Performance;
        if (Performance)
        {
            auto& Face=*Instance->GetSkelMeshComponent();
            // The hair, cheek markings and eyes follow this same socket.
            // Change the aspect around the head joint only, keeping the
            // neck seam, shoulder line and character's stance untouched.
            const FReferenceSkeleton& Ref=Face.GetSkeletalMeshAsset()->GetRefSkeleton();
            const int32 J=Ref.FindBoneIndex(HeadJoint);
            if(J!=INDEX_NONE)
            {
                const FQuat Joint=FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,J).GetRotation();
                const FVector Lateral=Joint.UnrotateVector(FVector::ForwardVector);
                const FVector Depth=Joint.UnrotateVector(FVector::RightVector);
                Aspect=FVector::OneVector-(Lateral*Lateral)*(Performance->bBoss?.057:.063)
                       -(Depth*Depth)*(Performance->bBoss?.045:.028);
            }
            const float Repose=Performance->Aim(Face);
            // PreUpdate runs on the game thread. Evaluate may run in
            // parallel and must never write component morph weights.
            if(!Performance->bBoss)
            {
                RiftSternum::SetRepose(Face,Repose);
                const auto& Outfit=CastChecked<URiftFighterFace>(Instance)->Regalia;
                if(Outfit)RiftApplyLipFold(*Outfit,Repose);
            }
            UE::Anim::FCurveUtils::BuildUnsorted(Curves,Performance->Controls);
        }
    }

    virtual bool Evaluate(FPoseContext& Output) override
    {
        CopyPose.Evaluate_AnyThread(Output);
        const FBoneContainer& Required=Output.Pose.GetBoneContainer();
        const int32 Index=Required.GetReferenceSkeleton().FindBoneIndex(HeadJoint);
        if(Index!=INDEX_NONE)
        {
            const FCompactPoseBoneIndex Bone=Required.MakeCompactPoseIndex(FMeshPoseBoneIndex(Index));
            if(Bone.GetInt()!=INDEX_NONE)
                Output.Pose[Bone].SetScale3D(Output.Pose[Bone].GetScale3D()*Aspect);
        }
        // RigLogic reads input pose curves before AddCurveValue could affect the mesh.
        Output.Curve.CopyFrom(Curves);
        return true;
    }
};

void URiftFighterFace::Sync(const rift::Duel& State, bool bOpponent, bool bReset, const FVector* TargetWorld, float BreathPhase)
{
    if (!Performance || Performance->bBoss!=bOpponent)
        Performance = MakeShared<FRiftFacePerformance>(bOpponent);
    Performance->Act(State,bReset,TargetWorld,BreathPhase);
    // Eye sockets carry the emissive spokes. Leave the baked cyan ring off.
}

FAnimInstanceProxy* URiftFighterFace::CreateAnimInstanceProxy() { return new FRiftFaceProxy(this); }
void URiftFighterFace::DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) { delete InProxy; }
