#include "ArchiveDoor.h"
#include "ExpeditionGameMode.h"
#include "Engine/World.h"
#include "ExpeditionGameInstance.h"

FExpeditionPrompt AArchiveDoor::GetPrompt_Implementation(AExpeditionCharacter* Player) const
{
    FExpeditionPrompt Info;
    Info.DisplayName=FText::FromString(TEXT("Archive security door"));
    Info.Action=FText::FromString(TEXT("Locked"));
    Info.Reason=FText::FromString(TEXT("Retrieve the archive pass"));
    const auto* State=GetGameInstance<UExpeditionGameInstance>();
    Info.bAvailable=Player && State && State->CollectedPickups.Contains("BT.Pass") &&
        !State->CompletedObjectives.Contains("BT.Access");
    if (Info.bAvailable)
    {
        Info.Action=FText::FromString(TEXT("Unlock"));
        Info.Reason=FText::GetEmpty();
    }
    return Info;
}

void AArchiveDoor::Interact_Implementation(AExpeditionCharacter* Player)
{
    if (auto* Raid=GetWorld()->GetAuthGameMode<AExpeditionGameMode>())
    {
        const auto Prompt=GetPrompt_Implementation(Player);
        if (!Prompt.bAvailable) { Raid->Notify(Prompt.Reason.ToString()); return; }
        GetGameInstance<UExpeditionGameInstance>()->CompletedObjectives.AddUnique("BT.Access");
        SetActorEnableCollision(false);
        SetActorHiddenInGame(true);
        Raid->Sound("Impact",GetActorLocation());
        Raid->Checkpoint();
        Raid->Notify(TEXT("Bell    Latch clear. Watch the inside corner."));
    }
}
