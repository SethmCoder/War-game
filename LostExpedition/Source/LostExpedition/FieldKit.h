#pragma once
#include "CoreMinimal.h"

class UStaticMeshComponent;
class UProceduralMeshComponent;
namespace FieldKit
{
    // Keep the original component as the query and collision proxy.
    UProceduralMeshComponent* Build(UStaticMeshComponent* Proxy,FName Model);
    bool Attach(UStaticMeshComponent* Proxy, FName Model, double FloorOffset=0);
    void Pickup(UStaticMeshComponent* Proxy, FName Id, FName Item);
}
