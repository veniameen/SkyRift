#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "RiftBaker.generated.h"

/** Attachments used by the wind, the lamp sprites and waterfall spray. */
UCLASS()
class URiftSiteData : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY() TArray<FVector4f> Lamps;
    UPROPERTY() TArray<FVector4f> Cloth;
    UPROPERTY() TArray<FVector4f> Streams;
    UPROPERTY() TArray<int32> Variants;
};

UCLASS()
class URiftBaker : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable,Category="SkyRift|Editor")
    static bool BakeTemple();
    UFUNCTION(BlueprintCallable,Category="SkyRift|Editor")
    static bool ConfigureSparks(class UNiagaraSystem* System,class UMaterialInterface* Ink);
};
