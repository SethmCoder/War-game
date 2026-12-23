#include "ExpeditionPickup.h"
#include "ExpeditionGameMode.h"
#include "ExpeditionCharacter.h"
#include "ExpeditionGameInstance.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"

AExpeditionPickup::AExpeditionPickup()
{
    Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
    RootComponent = Mesh;
    Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
    Mesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
}
void AExpeditionPickup::BeginPlay()
{
    Super::BeginPlay();
    const UExpeditionGameInstance* Campaign = GetGameInstance<UExpeditionGameInstance>();
    if (Campaign && !PersistentId.IsNone()) SetCollected(Campaign->CollectedPickups.Contains(PersistentId));
}
void AExpeditionPickup::SetCollected(bool Collected)
{
    SetActorHiddenInGame(Collected);
    SetActorEnableCollision(!Collected);
}
void AExpeditionPickup::Interact_Implementation(AExpeditionCharacter* Player)
{
    if (!IsValid(Player) || ItemId.IsNone() || PersistentId.IsNone() || Quantity <= 0) return;
    UExpeditionGameInstance* Campaign = GetGameInstance<UExpeditionGameInstance>();
    if (!Campaign || Campaign->CollectedPickups.Contains(PersistentId)) return;
    auto* Raid=GetWorld()->GetAuthGameMode<AExpeditionGameMode>();
    if(!Raid || Raid->RaidOver || Raid->InScene() || Raid->UseStation(PersistentId,Player))return;
    Player->AddItem(ItemId, Quantity);
    Campaign->CollectedPickups.AddUnique(PersistentId);
    SetCollected(true);
    Raid->Sound("Receiver",Player->GetActorLocation());
    if(PersistentId!="BT.Files")Raid->Checkpoint();
    Raid->Notify(TEXT("Recovered    /    ")+ItemId.ToString());
}
