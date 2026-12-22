#include "ExpeditionGameInstance.h"
#include "SaveRules.h"
#include "GameFramework/Controller.h"
#include "ExpeditionCharacter.h"
#include "ExpeditionSaveGame.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "ExpeditionPickup.h"

static FString SlotName(int32 Slot) { return FString::Printf(TEXT("BlackTide_Standalone_%d"), FMath::Max(0, Slot)); }
bool UExpeditionGameInstance::HasCampaign(int32 Slot) const { return UGameplayStatics::DoesSaveGameExist(SlotName(Slot), 0); }
bool UExpeditionGameInstance::SaveCampaign(AExpeditionCharacter* Player, int32 Slot)
{
    if (!IsValid(Player)) return false;
    UExpeditionSaveGame* Save = Cast<UExpeditionSaveGame>(UGameplayStatics::CreateSaveGameObject(UExpeditionSaveGame::StaticClass()));
    if (!Save) return false;
    Save->View=Player->GetControlRotation();
    Save->PlayerTransform = Player->GetActorTransform();
    Save->Health = Player->Health; Save->Stamina = Player->Stamina;
    Save->Magazine = Player->Gun.Loaded;
    Save->Reserve = Player->Gun.Spare;
    Save->Inventory = Player->Inventory; Save->EquippedWeapon = Player->EquippedWeapon;
    Save->CompletedObjectives = CompletedObjectives; Save->DiscoveredLocations = DiscoveredLocations;
    Save->CollectedPickups = CollectedPickups;
    return UGameplayStatics::SaveGameToSlot(Save, SlotName(Slot), 0);
}
bool UExpeditionGameInstance::LoadCampaign(AExpeditionCharacter* Player, int32 Slot)
{
    if (!IsValid(Player)) return false;
    UExpeditionSaveGame* Save = Cast<UExpeditionSaveGame>(UGameplayStatics::LoadGameFromSlot(SlotName(Slot), 0));
    if (!Save || Save->Version!=1 || !Save->PlayerTransform.IsValid() || Save->View.ContainsNaN() ||
        !ExpeditionDisk::Valid(1,Save->Health,Save->Stamina,Save->Magazine,Save->Reserve))return false;
    if(auto* PC=Player->GetController())PC->SetControlRotation(Save->View);
    Player->SetActorTransform(Save->PlayerTransform, false, nullptr, ETeleportType::TeleportPhysics);
    Player->Health = FMath::Clamp(Save->Health, 0.f, 100.f); Player->Stamina = FMath::Clamp(Save->Stamina, 0.f, 100.f);
    Player->Inventory = Save->Inventory; Player->EquippedWeapon = Save->EquippedWeapon;
    Player->ResetAction();
    Player->Gun.Loaded = FMath::Clamp(Save->Magazine,0,12);
    Player->Gun.Spare = FMath::Clamp(Save->Reserve,0,36);
    if (Player->EquippedWeapon.IsNone() && Player->GetWorld()->GetMapName().EndsWith(TEXT("Entry")))
    {
        Player->EquippedWeapon = "Carbine";
        Player->Inventory.Add("Carbine",1);
    }
    CompletedObjectives = Save->CompletedObjectives; DiscoveredLocations = Save->DiscoveredLocations;
    CollectedPickups = Save->CollectedPickups;
    for (TActorIterator<AExpeditionPickup> It(Player->GetWorld()); It; ++It)
        if (!It->PersistentId.IsNone()) It->SetCollected(CollectedPickups.Contains(It->PersistentId));
    return true;
}
