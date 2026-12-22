#include "ExpeditionScenery.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/SoftObjectPath.h"

namespace
{
    UStaticMesh* SceneryMesh(const FString& Key)
    {
        const FString Path=FString::Printf(TEXT("/Game/Expedition/Shared/Scenery/%s/SM_%s.SM_%s"),*Key,*Key,*Key);
        return Cast<UStaticMesh>(FSoftObjectPath(Path).TryLoad());
    }

    FVector SceneryPivot(const FBox& Box)
    {
        return FVector(Box.GetCenter().X,Box.GetCenter().Y,Box.Min.Z);
    }
}

bool FExpeditionScenery::Place(const FString& Key,FVector Foot,double Yaw,double Scale,bool Solid)
{
    if(!Owner || Scale<=0)return false;
    auto** Found=Batches.Find(Key);
    UInstancedStaticMeshComponent* Group=Found ? *Found : nullptr;
    if(!Found)
    {
        UStaticMesh* Asset=SceneryMesh(Key);
        Batches.Add(Key,nullptr);
        if(!Asset)return false;
        Group=NewObject<UInstancedStaticMeshComponent>(Owner);
        Group->SetMobility(EComponentMobility::Movable);
        Group->SetStaticMesh(Asset);
        Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Group->SetCanEverAffectNavigation(false);
        const int32 Far=Asset->GetBoundingBox().GetSize().GetMax()>240 ? 12000 : 4800;
        Group->SetCullDistances(Far-900,Far);
        Owner->AddInstanceComponent(Group);
        Group->RegisterComponent();
        Batches[Key]=Group;
    }
    if(!Group)return false;
    const FBox Bounds=Group->GetStaticMesh()->GetBoundingBox();
    const FRotator Rotation(0,Yaw,0);
    const FVector At=Origin+Foot;
    Group->AddInstance(FTransform(Rotation,At-Rotation.RotateVector(SceneryPivot(Bounds)*Scale),FVector(Scale)),true);
    if(Solid)
    {
        auto* Body=NewObject<UBoxComponent>(Owner);
        Body->SetMobility(EComponentMobility::Movable);
        Body->SetBoxExtent(Bounds.GetExtent()*Scale);
        Body->SetWorldLocationAndRotation(At+FVector(0,0,Bounds.GetExtent().Z*Scale),Rotation);
        Body->SetCollisionProfileName(TEXT("BlockAllDynamic"));
        Body->SetHiddenInGame(true);
        Owner->AddInstanceComponent(Body);
        Body->RegisterComponent();
    }
    return true;
}

bool FExpeditionScenery::Finish(UStaticMeshComponent* Mesh,const FString& Key,FVector Size,double Repeat)
{
    if(!Mesh || Repeat<=0)return false;
    const FString Path=FString::Printf(TEXT("/Game/Expedition/Shared/Scenery/Materials/M_%s.M_%s"),*Key,*Key);
    auto* Surface=Cast<UMaterialInterface>(FSoftObjectPath(Path).TryLoad());
    if(!Surface)return false;
    auto* Material=Mesh->CreateDynamicMaterialInstance(0,Surface);
    if(!Material)return false;
    const bool Horizontal=Size.Z<=FMath::Min(Size.X,Size.Y);
    Material->SetScalarParameterValue(TEXT("TileU"),(Horizontal?Size.X:FMath::Max(Size.X,Size.Y))/Repeat);
    Material->SetScalarParameterValue(TEXT("TileV"),(Horizontal?Size.Y:Size.Z)/Repeat);
    return true;
}

bool FExpeditionScenery::Mount(UStaticMeshComponent* Proxy,const FString& Key,double FloorOffset)
{
    if(!Proxy || !Proxy->GetStaticMesh())return false;
    auto* Asset=SceneryMesh(Key);
    if(!Asset)return false;
    const FBox Bounds=Asset->GetBoundingBox();
    const FVector Size=Bounds.GetSize();
    if(Size.GetMin()<.01)return false;
    auto* Owner=Proxy->GetOwner();
    auto* Visual=NewObject<UStaticMeshComponent>(Owner);
    Visual->SetupAttachment(Proxy);
    Visual->SetMobility(EComponentMobility::Movable);
    Visual->SetStaticMesh(Asset);
    Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Visual->SetCanEverAffectNavigation(false);
    Visual->SetAbsolute(false,false,true);
    const FVector ParentScale=Proxy->GetComponentScale().GetAbs();
    if(ParentScale.GetMin()<.001)return false;
    const FVector Box=Proxy->GetStaticMesh()->GetBoundingBox().GetSize()*ParentScale;
    const bool Turn=(Size.X>Size.Y)!=(Box.X>Box.Y);
    const FRotator Rot(0,Turn?90:0,0);
    const FVector Span=Turn ? FVector(Size.Y,Size.X,Size.Z) : Size;
    const double Scale=FMath::Min(1.15,(Box/Span).GetMin());
    if(Scale<.55)return false;
    Visual->SetRelativeRotation(Rot);
    Visual->SetWorldScale3D(FVector(Scale));
    Visual->SetRelativeLocation((FVector(0,0,FloorOffset-Box.Z*.5)-Rot.RotateVector(SceneryPivot(Bounds)*Scale))/ParentScale);
    Owner->AddInstanceComponent(Visual);
    Visual->RegisterComponent();
    Proxy->SetVisibility(false,false);
    return true;
}
