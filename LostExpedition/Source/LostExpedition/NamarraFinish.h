#pragma once
#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Materials/MaterialInstanceDynamic.h"

// Keep collision and interaction on the original actor. Missing imports retain its fallback.
namespace NamarraFinish
{
    inline void ApplySurface(UStaticMeshComponent* Mesh,FVector Size,const TCHAR* Key,double Repeat)
    {
        const FString Path=FString::Printf(TEXT("/Game/Expedition/Sections/S01/Namarra/M_%s.M_%s"),Key,Key);
        auto* Base=LoadObject<UMaterialInterface>(nullptr,*Path);
        if(!Base)return;
        auto* Mat=Mesh->CreateDynamicMaterialInstance(0,Base);
        if(!Mat)return;
        const bool Flat=Size.Z<=FMath::Min(Size.X,Size.Y);
        Mat->SetScalarParameterValue(TEXT("TileU"),(Flat?Size.X:FMath::Max(Size.X,Size.Y))/Repeat);
        Mat->SetScalarParameterValue(TEXT("TileV"),(Flat?Size.Y:Size.Z)/Repeat);
    }
    inline void Apply(AStaticMeshActor* Actor,const TCHAR* Key,double Repeat=250.)
    {
        ApplySurface(Actor->GetStaticMeshComponent(),Actor->GetActorScale3D().GetAbs()*100.,Key,Repeat);
    }
}
