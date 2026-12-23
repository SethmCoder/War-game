#pragma once
#include "CoreMinimal.h"

class UInstancedStaticMeshComponent;
class UStaticMeshComponent;
class AActor;

// Short-lived construction helper. The region actor owns the registered components.
class FExpeditionScenery
{
    AActor* Owner;
    FVector Origin;
    TMap<FString,UInstancedStaticMeshComponent*> Batches;
public:
    FExpeditionScenery(AActor* InOwner,FVector Base):Owner(InOwner),Origin(Base){}
    bool Place(const FString& Key,FVector Foot,double Yaw=0,double Scale=1,bool Solid=false);
    static bool Finish(UStaticMeshComponent* Mesh,const FString& Key,FVector Size,double Repeat=250.);
    static bool Mount(UStaticMeshComponent* Proxy,const FString& Key,double FloorOffset=0);
};
