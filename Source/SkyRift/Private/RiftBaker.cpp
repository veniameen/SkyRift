#include "RiftBaker.h"
#if WITH_EDITOR
#include "RiftSpace.h"
#include "NiagaraSystem.h"
#include "NiagaraEmitter.h"
#include "NiagaraEmitterHandle.h"
#include "NiagaraSpriteRendererProperties.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "StaticMeshAttributes.h"
#include "UObject/SavePackage.h"
#include "Misc/PackageName.h"

namespace
{
template<class T>
T* NewRiftAsset(const FString& Key)
{
    const FString Path=TEXT("/Game/Rift/")+Key;
    UPackage* Pkg=CreatePackage(*Path);
    Pkg->FullyLoad();
    if(T* Found=FindObject<T>(Pkg,*Key)) return Found;
    T* Result=NewObject<T>(Pkg,*Key,RF_Standalone|RF_Public);
    FAssetRegistryModule::AssetCreated(Result);
    return Result;
}
bool SaveRiftAsset(UObject* Object)
{
    UPackage* Pkg=Object->GetOutermost();
    Object->MarkPackageDirty();
    const FString File=FPackageName::LongPackageNameToFilename(Pkg->GetName(),FPackageName::GetAssetPackageExtension());
    FSavePackageArgs Options;
    Options.TopLevelFlags=RF_Public | RF_Standalone;
    Options.SaveFlags=SAVE_NoError;
    return UPackage::SavePackage(Pkg,Object,*File,Options);
}

bool BuildLandmark(const char* Label, const rift::Mesh& M, UMaterialInterface* Material)
{
    UStaticMesh* Asset=NewRiftAsset<UStaticMesh>(FString(TEXT("SM_"))+UTF8_TO_TCHAR(Label));
    if(!Asset||M.v.empty()||M.i.empty()) return false;
    Asset->SetNumSourceModels(1);
    FMeshBuildSettings& S=Asset->GetSourceModel(0).BuildSettings;
    S.bRecomputeNormals=false;
    S.bRecomputeTangents=false;
    S.bGenerateLightmapUVs=false;
    S.bBuildReversedIndexBuffer=false;
    S.bUseMikkTSpace=false;
    S.bRemoveDegenerates=true;
    Asset->GetStaticMaterials().Reset();
    Asset->GetStaticMaterials().Add(FStaticMaterial(Material,FName("Enamel"),FName("Enamel")));
    FMeshDescription Desc;
    FStaticMeshAttributes Attr(Desc);
    Attr.Register();
    auto P=Attr.GetVertexPositions();
    auto Color=Attr.GetVertexInstanceColors();
    auto Normal=Attr.GetVertexInstanceNormals();
    auto UV=Attr.GetVertexInstanceUVs();
    auto Tangent=Attr.GetVertexInstanceTangents();
    auto Sign=Attr.GetVertexInstanceBinormalSigns();
    UV.SetNumChannels(2);
    Desc.ReserveNewVertices(int32(M.v.size()));
    Desc.ReserveNewVertexInstances(int32(M.v.size()));
    Desc.ReserveNewTriangles(int32(M.i.size()/3));
    Desc.ReserveNewEdges(int32(M.i.size()));
    const FPolygonGroupID Group=Desc.CreatePolygonGroup();
    Attr.GetPolygonGroupMaterialSlotNames()[Group]=FName("Enamel");
    TArray<FVertexInstanceID> Instances;
    Instances.Reserve(int32(M.v.size()));
    for(const auto& V:M.v)
    {
        const FVertexID Vertex=Desc.CreateVertex();
        P[Vertex]=FVector3f(RiftSpace::Cm(V.p));
        const FVertexInstanceID I=Desc.CreateVertexInstance(Vertex);
        Instances.Add(I);
        const FVector N=RiftSpace::World(V.n).GetSafeNormal(1e-8,FVector::UpVector);
        Normal[I]=FVector3f(N);
        Tangent[I]=FVector3f(RiftSpace::Tangent(N));
        Sign[I]=1.f;
        const float K=RiftSpace::Factor(V.c);
        Color[I]=FVector4f(V.c.x/K,V.c.y/K,V.c.z/K,1.f);
        UV.Set(I,0,FVector2f(V.metal,V.rough));
        UV.Set(I,1,FVector2f(V.glow,K));
    }
    for(size_t J=0;J<M.i.size();J+=3)
    {
        const uint32 A=M.i[J],B=M.i[J+1],C=M.i[J+2];
        if(A==B||A==C||B==C) continue;
        const bool Reverse=RiftSpace::Flip(M.v[A],M.v[B],M.v[C]);
        const FVertexInstanceID Face[3]={Instances[A],Instances[Reverse?C:B],Instances[Reverse?B:C]};
        Desc.CreateTriangle(Group,MakeArrayView(Face));
    }
    Asset->CreateMeshDescription(0,MoveTemp(Desc));
    Asset->CommitMeshDescription(0);
    Asset->Build(true);
    UE_LOG(LogTemp,Display,TEXT("Rift landmark %s, %d triangles"),*Asset->GetName(),int32(M.i.size()/3));
    return SaveRiftAsset(Asset);
}
FVector4f Attach(rift::V P,float Value){return FVector4f(P.x,P.y,P.z,Value);}
}
#endif

bool URiftBaker::BakeTemple()
{
#if WITH_EDITOR
    UMaterialInterface* Enamel=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Rift/M_Jade.M_Jade"));
    if(!Enamel) return false;
    rift::Stage Layout;
    rift::Mesh Static;
    bool Success=true;
    Layout.templeInit(Static,[&](const char* Label,const rift::Mesh& Mesh)
    {
        Success=BuildLandmark(Label,Mesh,Enamel)&&Success;
    });
    URiftSiteData* Data=NewRiftAsset<URiftSiteData>(TEXT("DA_Lanterns"));
    Data->Lamps.Reset();Data->Streams.Reset();Data->Cloth.Reset();Data->Variants.Reset();
    for(const auto& Item:Layout.templeWorld.lights)
        Data->Lamps.Add(Attach(Item.p,Item.scale));
    for(const auto& Item:Layout.templeWorld.silk)
    {
        Data->Cloth.Add(Attach(Item.pole,Item.w));
        Data->Cloth.Add(Attach(Item.x,Item.h));
        Data->Variants.Add(Item.type);
    }
    for(const auto& Item:Layout.templeWorld.falls)
    {
        Data->Streams.Add(Attach(Item.lip,Item.width));
        Data->Streams.Add(Attach(Item.side,Item.height));
    }
    return SaveRiftAsset(Data)&&Success;
#else
    return false;
#endif
}

bool URiftBaker::ConfigureSparks(UNiagaraSystem* System,UMaterialInterface* Ink)
{
#if WITH_EDITOR
    if(!System||!Ink)return false;
    int32 Sprites=0;
    System->Modify();
    for(auto& Handle:System->GetEmitterHandles())
    {
        if(auto* Data=Handle.GetEmitterData())
        {
            Data->bLocalSpace=true;
            for(auto* Base:Data->GetRenderers())
            {
                if(auto* Renderer=Cast<UNiagaraSpriteRendererProperties>(Base))
                {
                    if(Renderer->GetOutermost()!=System->GetOutermost())return false;
                    Renderer->Material=Ink;
                    Renderer->MarkPackageDirty();
                    ++Sprites;
                }
            }
        }
    }
    if(!Sprites)return false;
    System->PostEditChange();
    System->RequestCompile(true);
    System->WaitForCompilationComplete(false,false);
    return SaveRiftAsset(System);
#else
    return false;
#endif
}
