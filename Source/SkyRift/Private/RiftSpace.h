#pragma once
#include "CoreMinimal.h"
#include "SkyStage.h"

namespace RiftSpace {
inline FVector World(const rift::V V) { return {-V.z,V.x,V.y}; }
inline FVector Cm(const rift::V V) { return World(V)*100.; }
inline FVector Local(const rift::V V) { return {V.z,-V.x,V.y}; }
inline FVector Tangent(const FVector& N)
{
    return FVector::CrossProduct(FMath::Abs(N.Z)>.91?FVector::RightVector:FVector::UpVector,N).GetSafeNormal();
}
inline float Factor(const rift::V C)
{
    return FMath::Max(1.f,FMath::Max3(C.x,C.y,C.z));
}
// In the authored Y-up coordinates a face may have either winding. The axis
// reflection to UE reverses CCW into clockwise. Use the actual smooth normals.
inline bool Flip(const rift::Vert& A,const rift::Vert& B,const rift::Vert& C)
{
    return rift::dot(rift::cross(B.p-A.p,C.p-A.p),A.n+B.n+C.n)<0;
}
}
