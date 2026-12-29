#include "SeaStation.h"
#include "ExpeditionGameMode.h"
#include "ExpeditionCharacter.h"
#include "Engine/World.h"

FExpeditionPrompt ASeaStation::GetPrompt_Implementation(AExpeditionCharacter* Player) const
{
    FExpeditionPrompt Info;
    auto* Game=GetWorld()->GetAuthGameMode<AExpeditionGameMode>();
    if (!Game || Station>=SeaRoute::Count || !IsValid(Player)) { Info.bAvailable=false; return Info; }
    const auto& Site=SeaRoute::Sites[Station];
    const auto Route=Game->Passage();
    Info.DisplayName=FText::FromString(UTF8_TO_TCHAR(Site.Label));
    Info.Action=FText::FromString(UTF8_TO_TCHAR(Site.Action));
    if(Station==SeaRoute::Launch && Game->WorkComplete(1021))
        Info.Action=FText::FromString(Player->bIsCrouched?TEXT("Sail directly to Blackwater"):TEXT("Sail to Graycap"));
    Info.bAvailable=Route.Enabled(Station);
    if (Info.bAvailable && Station==SeaRoute::Clinic && !Player->CanCarry("Field dressing",2))
    {
        Info.bAvailable=false;
        Info.Reason=FText::FromString(TEXT("Make room for two dressings"));
        return Info;
    }
    if (!Info.bAvailable)
    {
        const bool Travel=Station==SeaRoute::Launch || Station==SeaRoute::Vessel || Station==SeaRoute::Crossing;
        Info.Reason=FText::FromString(Travel || (Station==SeaRoute::Command && !Route.Released) ?
            TEXT("Operation unresolved") : TEXT("Already recorded"));
    }
    return Info;
}

void ASeaStation::Interact_Implementation(AExpeditionCharacter* Player)
{
    if (GetPrompt_Implementation(Player).bAvailable)
        GetWorld()->GetAuthGameMode<AExpeditionGameMode>()->UseStation(Station,Player);
}
