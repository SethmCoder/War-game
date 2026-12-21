#include "ExpeditionGameMode.h"
#include "FieldKit.h"
#include "ExpeditionPlayerController.h"
#include "ExpeditionCharacter.h"
#include "ExpeditionGameInstance.h"
#include "ExpeditionPickup.h"
#include "FieldOps.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"

bool AExpeditionGameMode::PlaceDrop(FName Id,FName Item,FVector Position)
{
    auto* Pickup=GetWorld()->SpawnActor<AExpeditionPickup>(Position,FRotator::ZeroRotator);
    if (!Pickup) return false;
    Pickup->PersistentId=Id;
    Pickup->ItemId=Item;
    Pickup->Mesh->SetStaticMesh(Block);
    Pickup->SetActorScale3D(FVector(.36,.28,.20));
    FieldKit::Pickup(Pickup->Mesh,Id,Item);
    return true;
}

void AExpeditionGameMode::RestoreDrops()
{
    for (TActorIterator<AExpeditionPickup> It(GetWorld());It;++It)
        if (It->PersistentId.ToString().StartsWith(TEXT("Drop."))) It->Destroy();
    const auto& R=GetGameInstance<UExpeditionGameInstance>()->Records;
    for (const auto& Drop:R.Dropped) PlaceDrop(Drop.Key,Drop.Value,R.DropPositions.FindRef(Drop.Key));
}

void AExpeditionPlayerController::DropSelected()
{
    auto* Ward=Cast<AExpeditionCharacter>(GetPawn());
    auto* Game=GetWorld()->GetAuthGameMode<AExpeditionGameMode>();
    if (!Game || !Ward || Panel!="Inventory" || !Rows.IsValidIndex(Row)) return;
    const FName Key=Rows[Row];
    if (!FieldOps::Droppable(TCHAR_TO_UTF8(*Key.ToString())) || Ward->Inventory.FindRef(Key)<=0 || Ward->EquippedGear==Key) return;
    const auto Start=Ward->GetActorLocation();
    const auto End=Start+Ward->GetActorForwardVector()*110;
    FCollisionQueryParams Params(NAME_None,false,Ward);
    FHitResult Hit;
    if (GetWorld()->LineTraceTestByChannel(Start,End,ECC_Visibility,Params) ||
        !GetWorld()->LineTraceSingleByChannel(Hit,End,End-FVector(0,0,160),ECC_Visibility,Params) ||
        Hit.ImpactNormal.Z<.8 || !Hit.GetActor() || Hit.GetActor()->IsA<AExpeditionPickup>())
    {
        Game->Feedback=TEXT("No clear ground ahead");
        return;
    }
    const FName Id(*(FString(TEXT("Drop."))+FGuid::NewGuid().ToString()));
    const FVector At=Hit.ImpactPoint+FVector(0,0,11);
    if (!Game->PlaceDrop(Id,Key,At)) return;
    auto& R=GetGameInstance<UExpeditionGameInstance>()->Records;
    R.Dropped.Add(Id,Key);
    R.DropPositions.Add(Id,At);
    if (--Ward->Inventory.FindChecked(Key)==0) Ward->Inventory.Remove(Key);
    SelectGroup(Group);
    Game->Feedback=TEXT("Dropped ")+Key.ToString();
}
