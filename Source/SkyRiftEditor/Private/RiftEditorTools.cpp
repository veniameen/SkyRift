#include "RiftEditorTools.h"

#include "AssetCompilingManager.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetToolsModule.h"
#include "Cloud/MetaHumanServiceRequest.h"
#include "HAL/PlatformProcess.h"
#include "Containers/Ticker.h"
#include "HttpManager.h"
#include "HttpModule.h"
#include "Animation/Skeleton.h"
#include "ContentStreaming.h"
#include "DNAReader.h"
#include "DNAUtils.h"
#include "Editor.h"
#include "Engine/SkeletalMesh.h"
#include "IAssetTools.h"
#include "IPythonScriptPlugin.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "Engine/Texture2D.h"
#include "Misc/PackageName.h"
#include "MetaHumanCharacter.h"
#include "MetaHumanCharacterEditorSubsystem.h"
#include "MetaHumanCharacterIdentity.h"
#include "MetaHumanRigEvaluatedState.h"
#include "Modules/ModuleManager.h"
#include "Misc/CoreDelegates.h"
#include "Editor/EditorPerformanceSettings.h"
#include "ShaderCompiler.h"
#include "SkelMeshDNAUtils.h"

/**
 * With -RiftJobs the editor serves scripted jobs (Tools/ue/job). Jobs are advanced at the end of an engine
 * frame, outside every ticker and never while a slow task is open: a job step that runs inside somebody
 * else's progress dialog or ticker callback re-enters half-finished editor work and crashes it, and tools
 * that wait on cloud services have to pump the core ticker themselves.
 */
class FSkyRiftEditorModule : public IModuleInterface
{
public:
    virtual void StartupModule() override
    {
        if (!FParse::Param(FCommandLine::Get(), TEXT("RiftJobs"))) return;
        // An unfocused offscreen editor must not throttle itself, or multi-tick jobs crawl.
        GetMutableDefault<UEditorPerformanceSettings>()->bThrottleCPUWhenNotForeground = false;
        Handle = FCoreDelegates::OnEndFrame.AddLambda([this]()
        {
            IPythonScriptPlugin* Python = IPythonScriptPlugin::Get();
            if (bRunning || GIsSlowTask || !Python || !Python->IsPythonAvailable()) return;
            TGuardValue<bool> Guard(bRunning, true);
            Python->ExecPythonCommand(TEXT("import sys\nif 'jobserver' in sys.modules: sys.modules['jobserver'].tick(0.0)"));
        });
    }

    virtual void ShutdownModule() override
    {
        if (Handle.IsValid()) FCoreDelegates::OnEndFrame.Remove(Handle);
    }

private:
    FDelegateHandle Handle;
    bool bRunning = false;
};

IMPLEMENT_MODULE(FSkyRiftEditorModule, SkyRiftEditor)

namespace
{
UMetaHumanCharacterEditorSubsystem* Editing(UMetaHumanCharacter* Character)
{
    UMetaHumanCharacterEditorSubsystem* Subsystem = GEditor ? GEditor->GetEditorSubsystem<UMetaHumanCharacterEditorSubsystem>() : nullptr;
    return Subsystem && Character && Subsystem->IsObjectAddedForEditing(Character) ? Subsystem : nullptr;
}

template <class Change>
bool Sculpt(UMetaHumanCharacter* Character, Change&& Edit)
{
    UMetaHumanCharacterEditorSubsystem* Subsystem = Editing(Character);
    if (!Subsystem) return false;
    TSharedRef<FMetaHumanCharacterIdentity::FState> State = Subsystem->CopyFaceState(Character);
    Edit(State.Get());
    Subsystem->ApplyFaceState(Character, State);
    Subsystem->CommitFaceState(Character, State);
    return true;
}
}

FString URiftEditorTools::RigFaceLocally(UMetaHumanCharacter* Character, const FString& DnaFile)
{
    UMetaHumanCharacterEditorSubsystem* Subsystem = Editing(Character);
    if (!Subsystem) return TEXT("character is not open for editing");
    USkeletalMesh* Face = const_cast<USkeletalMesh*>(static_cast<const USkeletalMesh*>(Subsystem->GetFaceEditMesh(Character)));
    TSharedPtr<IDNAReader> Template = USkelMeshDNAUtils::GetDNAReader(Face);
    if (!Template.IsValid()) return TEXT("the face mesh has no DNA");
    // The same conversion the editor uses for its own "save face state to DNA" command.
    TSharedRef<IDNAReader> Sculpted = Subsystem->GetFaceState(Character)->StateToDna(Template->Unwrap());
    TSharedPtr<IDNAReader> Aligned = Subsystem->AlignFaceDNAWithBody(Character, Sculpted);
    if (!Aligned.IsValid()) return TEXT("the face DNA could not be aligned with the body");
    if (!DnaFile.IsEmpty()) WriteDNAToFile(Aligned.Get(), EDNADataLayer::All, DnaFile);
    Subsystem->CommitFaceDNA(Character, Aligned.ToSharedRef());
    if (!Character->HasFaceDNA()) return TEXT("the face DNA was rejected");
    return FString::Printf(TEXT("ok joints=%d blendshapes=%d lods=%d"), int32(Aligned->GetJointCount()),
        int32(Aligned->GetBlendShapeChannelCount()), int32(Aligned->GetLODCount()));
}

bool URiftEditorTools::SetFaceScale(UMetaHumanCharacter* Character, float Scale)
{
    return Sculpt(Character, [Scale](FMetaHumanCharacterIdentity::FState& State) { State.SetFaceScale(Scale); });
}

float URiftEditorTools::GetFaceScale(UMetaHumanCharacter* Character)
{
    UMetaHumanCharacterEditorSubsystem* Subsystem = Editing(Character);
    return Subsystem ? Subsystem->GetFaceState(Character)->GetFaceScale() : 0.f;
}

int32 URiftEditorTools::SetHighFrequencyVariant(UMetaHumanCharacter* Character, int32 Variant)
{
    int32 Count = -1;
    Sculpt(Character, [&](FMetaHumanCharacterIdentity::FState& State)
    {
        Count = State.GetNumHighFrequencyVariants();
        State.SetHighFrequencyVariant(Variant < Count ? Variant : -1);
    });
    return Count;
}

int32 URiftEditorTools::SetFaceVariant(UMetaHumanCharacter* Character, const FString& Variant, const TArray<float>& Weights)
{
    int32 Count = -1;
    Sculpt(Character, [&](FMetaHumanCharacterIdentity::FState& State)
    {
        Count = State.GetVariantsCount(Variant);
        if (Count > 0 && Weights.Num() == Count) State.SetVariant(Variant, Weights);
    });
    return Count;
}

void URiftEditorTools::SetTextured(UMetaHumanCharacter* Character, bool bTextured)
{
    if (!Character) return;
    Character->SetHasHighResolutionTextures(bTextured);
    Character->MarkPackageDirty();
}

TArray<FVector> URiftEditorTools::FaceVertices(UMetaHumanCharacter* Character)
{
    TArray<FVector> Result;
    if (UMetaHumanCharacterEditorSubsystem* Subsystem = Editing(Character))
    {
        const FMetaHumanRigEvaluatedState Evaluated = Subsystem->GetFaceState(Character)->Evaluate();
        Result.Reserve(Evaluated.Vertices.Num());
        for (const FVector3f& Vertex : Evaluated.Vertices) Result.Add(FVector(Vertex));
    }
    return Result;
}

TArray<FVector> URiftEditorTools::FaceGizmos(UMetaHumanCharacter* Character)
{
    TArray<FVector> Result;
    if (UMetaHumanCharacterEditorSubsystem* Subsystem = Editing(Character))
    {
        TSharedRef<const FMetaHumanCharacterIdentity::FState> State = Subsystem->GetFaceState(Character);
        for (const FVector3f& Gizmo : State->EvaluateGizmos(State->Evaluate().Vertices)) Result.Add(FVector(Gizmo));
    }
    return Result;
}

bool URiftEditorTools::MoveFaceGizmo(UMetaHumanCharacter* Character, int32 Gizmo, int32 Mode, FVector Value, bool bSymmetric)
{
    return Sculpt(Character, [&](FMetaHumanCharacterIdentity::FState& State)
    {
        if (Gizmo < 0 || Gizmo >= State.NumGizmos()) return;
        if (Mode == 0) State.SetGizmoPosition(Gizmo, FVector3f(Value), bSymmetric, true);
        else if (Mode == 1) State.SetGizmoRotation(Gizmo, FVector3f(Value), bSymmetric, true);
        else State.SetGizmoScale(Gizmo, float(Value.X), bSymmetric, true);
    });
}

int32 URiftEditorTools::FinishCompilation()
{
    int32 Pending = FAssetCompilingManager::Get().GetNumRemainingAssets();
    FAssetCompilingManager::Get().FinishAllCompilation();
    if (GShaderCompilingManager)
    {
        Pending += GShaderCompilingManager->GetNumRemainingJobs();
        GShaderCompilingManager->FinishAllCompilation();
    }
    FAssetCompilingManager::Get().FinishAllCompilation();
    IStreamingManager::Get().StreamAllResources(20.f);
    return Pending;
}

bool URiftEditorTools::RandomizeFace(UMetaHumanCharacter* Character, float Magnitude)
{
    return Sculpt(Character, [Magnitude](FMetaHumanCharacterIdentity::FState& State) { State.Randomize(Magnitude); });
}

bool URiftEditorTools::ResetFace(UMetaHumanCharacter* Character)
{
    return Sculpt(Character, [](FMetaHumanCharacterIdentity::FState& State) { State.Reset(); });
}

bool URiftEditorTools::BlendFaces(UMetaHumanCharacter* Character, int32 Gizmo, const TArray<float>& Weights,
    const TArray<float>& Coefficients, int32 Options, bool bSymmetric)
{
    UMetaHumanCharacterEditorSubsystem* Subsystem = Editing(Character);
    if (!Subsystem || Weights.IsEmpty() || Coefficients.Num() % Weights.Num() != 0) return false;
    const int32 Size = Coefficients.Num() / Weights.Num();
    TArray<float> Current;
    Subsystem->GetFaceState(Character)->GetFaceModelCoefficients(Current);
    if (Size != Current.Num()) return false;
    TArray<TSharedRef<FMetaHumanCharacterIdentity::FState>> Stored;
    TArray<TPair<float, const FMetaHumanCharacterIdentity::FState*>> Pairs;
    for (int32 Index = 0; Index < Weights.Num(); ++Index)
    {
        TSharedRef<FMetaHumanCharacterIdentity::FState> Face = Subsystem->CopyFaceState(Character);
        Face->SetFaceModelCoefficients(TArray<float>(Coefficients.GetData() + Index * Size, Size));
        Stored.Add(Face);
        Pairs.Emplace(Weights[Index], &Face.Get());
    }
    return Sculpt(Character, [&](FMetaHumanCharacterIdentity::FState& State)
    {
        State.BlendPresets(Gizmo, Pairs, EBlendOptions(FMath::Clamp(Options, 0, 2)), bSymmetric);
    });
}

int32 URiftEditorTools::AddFaceLandmark(UMetaHumanCharacter* Character, int32 VertexIndex)
{
    int32 Index = -1;
    Sculpt(Character, [&](FMetaHumanCharacterIdentity::FState& State)
    {
        if (!State.HasLandmark(VertexIndex)) State.AddLandmark(VertexIndex);
        Index = State.NumLandmarks() - 1;
    });
    return Index;
}

bool URiftEditorTools::MoveFaceLandmarks(UMetaHumanCharacter* Character, const TArray<int32>& Landmarks,
    const TArray<FVector>& Deltas, bool bSymmetric)
{
    if (Landmarks.Num() != Deltas.Num()) return false;
    return Sculpt(Character, [&](FMetaHumanCharacterIdentity::FState& State)
    {
        for (int32 Index = 0; Index < Landmarks.Num(); ++Index)
        {
            if (Landmarks[Index] >= 0 && Landmarks[Index] < State.NumLandmarks())
            {
                State.TranslateLandmark(Landmarks[Index], FVector3f(Deltas[Index]), bSymmetric);
            }
        }
    });
}

TArray<FString> URiftEditorTools::PackageDependencies(const FString& Package, bool bRecursive)
{
    IAssetRegistry& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
    TArray<FString> Result;
    TSet<FName> Seen;
    TArray<FName> Stack{ FName(*Package) };
    while (Stack.Num())
    {
        const FName Current = Stack.Pop();
        TArray<FName> Dependencies;
        Registry.GetDependencies(Current, Dependencies, UE::AssetRegistry::EDependencyCategory::Package,
            UE::AssetRegistry::EDependencyQuery::Hard);
        for (const FName Dependency : Dependencies)
        {
            if (Seen.Contains(Dependency)) continue;
            Seen.Add(Dependency);
            Result.Add(Dependency.ToString());
            if (bRecursive && !Dependency.ToString().StartsWith(TEXT("/Script/"))) Stack.Add(Dependency);
        }
    }
    Result.Sort();
    return Result;
}

TArray<FString> URiftEditorTools::RehomeAssets(const TArray<FString>& Roots, const TArray<FString>& Mappings, bool bDryRun, bool bOverwrite)
{
    TArray<TPair<FString, FString>> Prefixes;
    for (const FString& Mapping : Mappings)
    {
        FString Source, Destination;
        if (Mapping.Split(TEXT("="), &Source, &Destination)) Prefixes.Emplace(Source, Destination);
    }
    IAssetRegistry& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
    TMap<FString, FString> Copy;
    TArray<FString> Report;
    TSet<FName> Seen;
    TArray<FName> Stack;
    for (const FString& Root : Roots) Stack.Add(FName(*Root));
    while (Stack.Num())
    {
        const FName Package = Stack.Pop();
        if (Seen.Contains(Package)) continue;
        Seen.Add(Package);
        const FString Name = Package.ToString();
        if (Name.StartsWith(TEXT("/Script/")) || Name.StartsWith(TEXT("/Engine/"))) continue;
        for (const TPair<FString, FString>& Prefix : Prefixes)
        {
            if (!Name.StartsWith(Prefix.Key)) continue;
            const FString Destination = Prefix.Value + Name.RightChop(Prefix.Key.Len());
            if (!bOverwrite && FPackageName::DoesPackageExist(Destination))
            {
                Report.Add(FString::Printf(TEXT("kept %s -> %s"), *Name, *Destination));
            }
            else
            {
                Copy.Add(Name, Destination);
                Report.Add(FString::Printf(TEXT("copy %s -> %s"), *Name, *Destination));
            }
            break;
        }
        TArray<FName> Dependencies;
        Registry.GetDependencies(Package, Dependencies, UE::AssetRegistry::EDependencyCategory::Package,
            UE::AssetRegistry::EDependencyQuery::Hard);
        Stack.Append(Dependencies);
    }
    Report.Sort();
    if (!bDryRun && Copy.Num())
    {
        const bool bCopied = FAssetToolsModule::GetModule().Get().AdvancedCopyPackages(Copy, true, bOverwrite);
        Report.Add(bCopied ? TEXT("result ok") : TEXT("result failed"));
    }
    return Report;
}

bool URiftEditorTools::SetMeshSkeleton(USkeletalMesh* Mesh, USkeleton* Skeleton)
{
    if (!Mesh || !Skeleton) return false;
    Mesh->Modify();
    Skeleton->Modify();
    if (!Skeleton->MergeAllBonesToBoneTree(Mesh)) return false;
    Mesh->SetSkeleton(Skeleton);
    Mesh->PostEditChange();
    Mesh->MarkPackageDirty();
    Skeleton->MarkPackageDirty();
    return true;
}

bool URiftEditorTools::CloudSignedIn()
{
    using namespace UE::MetaHuman;
    bool bDone = false;
    bool bSignedIn = false;
    ServiceAuthentication::CheckHasLoggedInUserAsync(ServiceAuthentication::FOnCheckHasLoggedInUserCompleteDelegate::CreateLambda(
        [&](bool bLoggedIn, FString, FString) { bSignedIn = bLoggedIn; bDone = true; }));
    const double Started = FPlatformTime::Seconds();
    while (!bDone && FPlatformTime::Seconds() - Started < 30.0)
    {
        ServiceAuthentication::TickAuthClient();
        FHttpModule::Get().GetHttpManager().Tick(0.05f);
        FTSTicker::GetCoreTicker().Tick(0.05f);
        FPlatformProcess::Sleep(0.05f);
    }
    return bDone && bSignedIn;
}

bool URiftEditorTools::SaveTextureSource(UTexture2D* Texture, const FString& File)
{
    if (!Texture || !Texture->Source.IsValid()) return false;
    FImage Image;
    if (!Texture->Source.GetMipImage(Image, 0)) return false;
    return FImageUtils::SaveImageByExtension(*File, Image);
}

bool URiftEditorTools::SetFaceEvaluation(UMetaHumanCharacter* Character, float GlobalDelta, float HighFrequencyDelta, float HeadScale)
{
    UMetaHumanCharacterEditorSubsystem* Subsystem = Editing(Character);
    if (!Subsystem) return false;
    FMetaHumanCharacterFaceEvaluationSettings Settings = Character->FaceEvaluationSettings;
    Settings.GlobalDelta = FMath::Clamp(GlobalDelta, 0.f, 1.f);
    Settings.HighFrequencyDelta = FMath::Clamp(HighFrequencyDelta, 0.f, 1.f);
    Settings.HeadScale = FMath::Clamp(HeadScale, 0.8f, 1.3f);
    Subsystem->CommitFaceEvaluationSettings(Character, Settings);
    return true;
}
