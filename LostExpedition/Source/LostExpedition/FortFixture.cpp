#include "FortFixture.h"
#include "ExpeditionCharacter.h"
#include "ExpeditionGameMode.h"
#include "ExpeditionGameInstance.h"
#include "Engine/World.h"
#include "InteractionRules.h"
#include "ExpeditionPlayerController.h"

FExpeditionPrompt AFortFixture::GetPrompt_Implementation(AExpeditionCharacter* Player) const
{
    FExpeditionPrompt Info;
    const auto* State=GetGameInstance<UExpeditionGameInstance>();
    if (!State || !IsValid(Player)) { Info.bAvailable=false; return Info; }
    if (Kind==EFortFixture::Desk)
    {
        Info.DisplayName=FText::FromString(TEXT("Fort Ardent field desk"));
        Info.Action=FText::FromString(TEXT("Access"));
        Info.Description=FText::FromString(TEXT("Storage, intelligence and repairs"));
    }
    else if (Kind==EFortFixture::Locker)
    {
        Info.DisplayName=FText::FromString(TEXT("Workshop locker"));
        Info.Action=FText::FromString(TEXT("Open"));
        Info.Description=FText::FromString(TEXT("Emergency lighting equipment"));
        Info.bAvailable=Interaction::CanLootLocker(State->CompletedObjectives.Contains("FA.Locker"),
            Player->Inventory.FindRef("Headlamp"));
        if (Info.bAvailable && !Player->CanCarry("Headlamp"))
        {
            Info.bAvailable=false;
            Info.Reason=FText::FromString(TEXT("Requires two free units"));
        }
        else if (!Info.bAvailable) Info.Reason=FText::FromString(TEXT("Locker empty"));
    }
    else
    {
        const bool Dark=State->CompletedObjectives.Contains("FA.Dark");
        Info.DisplayName=FText::FromString(TEXT("Fort lighting panel"));
        Info.Action=FText::FromString(Dark ? TEXT("Switch on") : TEXT("Switch off"));
        Info.Description=FText::FromString(TEXT("Interior lights only"));
    }
    return Info;
}

void AFortFixture::Interact_Implementation(AExpeditionCharacter* Player)
{
    auto* Raid=GetWorld()->GetAuthGameMode<AExpeditionGameMode>();
    if (!Raid || !GetPrompt_Implementation(Player).bAvailable) return;
    if (Kind==EFortFixture::Desk)
    {
        if (auto* PC=Cast<AExpeditionPlayerController>(Player->GetController())) PC->ShowTablet("Fort");
        return;
    }
    auto& Done=GetGameInstance<UExpeditionGameInstance>()->CompletedObjectives;
    if (Kind==EFortFixture::Locker)
    {
        Done.AddUnique("FA.Locker");
        Player->AddItem("Headlamp");
        Raid->Notify(TEXT("Headlamp collected    /    Tab    Equipment"));
    }
    else
    {
        if (!Done.Remove("FA.Dark")) Done.Add("FA.Dark");
        Raid->ApplyFortLighting();
        Raid->Notify(Done.Contains("FA.Dark") ? TEXT("Interior lights off") : TEXT("Interior lights on"));
    }
    Raid->Checkpoint();
}
