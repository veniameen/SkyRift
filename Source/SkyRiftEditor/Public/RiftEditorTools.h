#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "RiftEditorTools.generated.h"

class UMetaHumanCharacter;
class USkeletalMesh;
class USkeleton;
class UTexture2D;

/** Editor automation exposed to Python as unreal.RiftEditorTools. */
UCLASS()
class URiftEditorTools : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
    /**
     * Builds the face rig from the sculpted state on this machine, without the auto-rig service.
     * The character must be open for editing. Returns a short status text, "ok" on success.
     */
    UFUNCTION(BlueprintCallable, Category = "Rift|MetaHuman")
    static FString RigFaceLocally(UMetaHumanCharacter* Character, const FString& DnaFile);

    /** Scale of the head relative to the body. */
    UFUNCTION(BlueprintCallable, Category = "Rift|MetaHuman")
    static bool SetFaceScale(UMetaHumanCharacter* Character, float Scale);

    UFUNCTION(BlueprintCallable, Category = "Rift|MetaHuman")
    static float GetFaceScale(UMetaHumanCharacter* Character);

    /** Fine surface variant of the face model. Negative disables it. */
    UFUNCTION(BlueprintCallable, Category = "Rift|MetaHuman")
    static int32 SetHighFrequencyVariant(UMetaHumanCharacter* Character, int32 Variant);

    /** Variant is "eyelashes" or "teeth". */
    UFUNCTION(BlueprintCallable, Category = "Rift|MetaHuman")
    static int32 SetFaceVariant(UMetaHumanCharacter* Character, const FString& Variant, const TArray<float>& Weights);

    /** Marks the character as textured so that assembly can run with locally authored textures. */
    UFUNCTION(BlueprintCallable, Category = "Rift|MetaHuman")
    static void SetTextured(UMetaHumanCharacter* Character, bool bTextured);

    /** Vertices of the edited face in the order of the face model, for fitting tools. */
    UFUNCTION(BlueprintCallable, Category = "Rift|MetaHuman")
    static TArray<FVector> FaceVertices(UMetaHumanCharacter* Character);

    /** Positions of the sculpting gizmos, one per face region. */
    UFUNCTION(BlueprintCallable, Category = "Rift|MetaHuman")
    static TArray<FVector> FaceGizmos(UMetaHumanCharacter* Character);

    /** Moves, rotates or scales one sculpting gizmo. Mode: 0 position, 1 rotation, 2 uniform scale in X. */
    UFUNCTION(BlueprintCallable, Category = "Rift|MetaHuman")
    static bool MoveFaceGizmo(UMetaHumanCharacter* Character, int32 Gizmo, int32 Mode, FVector Value, bool bSymmetric);

    /** Replaces the face with a random one drawn from the face model. Magnitude 1 is the natural spread. */
    UFUNCTION(BlueprintCallable, Category = "Rift|MetaHuman")
    static bool RandomizeFace(UMetaHumanCharacter* Character, float Magnitude);

    /** Returns the face to the mean of the face model. */
    UFUNCTION(BlueprintCallable, Category = "Rift|MetaHuman")
    static bool ResetFace(UMetaHumanCharacter* Character);

    /**
     * Blends stored faces into one region of the edited face. Gizmo -1 blends the whole face.
     * Coefficients holds one face-model coefficient vector per weight, back to back.
     * Options: 0 proportions, 1 features, 2 both.
     */
    UFUNCTION(BlueprintCallable, Category = "Rift|MetaHuman")
    static bool BlendFaces(UMetaHumanCharacter* Character, int32 Gizmo, const TArray<float>& Weights,
        const TArray<float>& Coefficients, int32 Options, bool bSymmetric);

    /** Adds a sculpting landmark at a face vertex and returns its index, or -1. */
    UFUNCTION(BlueprintCallable, Category = "Rift|MetaHuman")
    static int32 AddFaceLandmark(UMetaHumanCharacter* Character, int32 VertexIndex);

    /** Moves one landmark by a delta in centimetres without committing an undo step per call. */
    UFUNCTION(BlueprintCallable, Category = "Rift|MetaHuman")
    static bool MoveFaceLandmarks(UMetaHumanCharacter* Character, const TArray<int32>& Landmarks,
        const TArray<FVector>& Deltas, bool bSymmetric);

    /**
     * Copies assets with everything they depend on into the project, so that the game does not
     * need the plugin they came from. Each mapping is "SourcePrefix=DestinationPrefix".
     * Packages whose destination already exists are left alone unless bOverwrite is set; references
     * are only fixed up between packages copied in the same call, so pass every root together.
     * Returns "source -> destination" lines.
     */
    UFUNCTION(BlueprintCallable, Category = "Rift|Assets")
    static TArray<FString> RehomeAssets(const TArray<FString>& Roots, const TArray<FString>& Mappings, bool bDryRun, bool bOverwrite);

    /** Points a skeletal mesh at another skeleton that has the same bones. */
    UFUNCTION(BlueprintCallable, Category = "Rift|Assets")
    static bool SetMeshSkeleton(USkeletalMesh* Mesh, USkeleton* Skeleton);

    /** Packages that this package needs, hard references only. */
    UFUNCTION(BlueprintCallable, Category = "Rift|Assets")
    static TArray<FString> PackageDependencies(const FString& Package, bool bRecursive);

    /** Writes the full-resolution source image of a texture, with alpha, to a PNG, EXR or TGA chosen by extension. */
    UFUNCTION(BlueprintCallable, Category = "Rift|Assets")
    static bool SaveTextureSource(UTexture2D* Texture, const FString& File);

    /**
     * Face evaluation settings that have no script setter: GlobalDelta and HighFrequencyDelta in 0..1
     * (lower removes fine geometric detail), HeadScale 0.8..1.3 (head size against the body).
     */
    UFUNCTION(BlueprintCallable, Category = "Rift|MetaHuman")
    static bool SetFaceEvaluation(UMetaHumanCharacter* Character, float GlobalDelta, float HighFrequencyDelta, float HeadScale);

    /**
     * True when the MetaHuman cloud service already has a signed-in user, so that a request will not
     * open a sign-in page. Never starts a sign-in itself.
     */
    UFUNCTION(BlueprintCallable, Category = "Rift|MetaHuman")
    static bool CloudSignedIn();

    /** Blocks until shaders, meshes and textures in use are compiled and streamed in, so that a capture is final. */
    UFUNCTION(BlueprintCallable, Category = "Rift|Render")
    static int32 FinishCompilation();
};
