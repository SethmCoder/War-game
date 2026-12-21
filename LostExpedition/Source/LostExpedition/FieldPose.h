#pragma once
#include "FieldGait.h"
#include "Components/StaticMeshComponent.h"

namespace Field
{
    inline void PositionLeg(float Side,float Phase,float Speed,float HalfHeight,bool Crouch,bool Air,
        UStaticMeshComponent* Thigh,UStaticMeshComponent* Shin,UStaticMeshComponent* Boot)
    {
        const auto Pose = Solve(Phase+(Side>0 ? PI : 0),Speed,HalfHeight,Crouch,Air);
        const FVector Hip(0,Side*11,-9);
        const FVector Knee(Pose.KneeX,Side*11,Pose.KneeZ);
        const FVector Ankle(Pose.AnkleX,Side*11,Pose.AnkleZ);
        Thigh->SetRelativeLocationAndRotation((Hip+Knee)*.5,
            FQuat::FindBetweenNormals(FVector::UpVector,(Hip-Knee).GetSafeNormal()));
        Shin->SetRelativeLocationAndRotation((Knee+Ankle)*.5,
            FQuat::FindBetweenNormals(FVector::UpVector,(Knee-Ankle).GetSafeNormal()));
        Boot->SetRelativeLocation(Ankle+FVector(6,0,-1));
    }
}
