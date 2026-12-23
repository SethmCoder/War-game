#include "CitySite.h"
#include "CityRelief.h"
#include "CityPlan.h"
#include "ExpeditionGameMode.h"
#include "ExpeditionGameInstance.h"
#include "ExpeditionCharacter.h"
#include "Engine/World.h"

FExpeditionPrompt ACitySite::GetPrompt_Implementation(AExpeditionCharacter* Player) const
{
    FExpeditionPrompt Info;
    Info.bAvailable=false;
    if (!Player || Index<0 || Index>=Aegis::SiteCount) return Info;
    const auto& Site=Aegis::Sites[Index];
    const auto* State=GetGameInstance<UExpeditionGameInstance>();
    const auto& Trail=State->CityTrail();
    Info.DisplayName=FText::FromString(UTF8_TO_TCHAR(Site.Name));
    Info.Action=FText::FromString(Site.Type==Aegis::RecordFile ? TEXT("Inspect") :
        Site.Type==Aegis::Evac ? TEXT("Lead to safety") : Site.Type==Aegis::Contact || Site.Type==Aegis::Witness ? TEXT("Speak") :
        Site.Type==Aegis::Optional ? TEXT("Photograph") : Site.Type==Aegis::Exit ? TEXT("Cast off") : TEXT("Use"));
    Info.bAvailable=Aegis::SiteOpen(Trail,Site) && Site.Type!=Aegis::Range;
    if (Site.Type==Aegis::AidCase)
    {
        Info.Action=FText::FromString(TEXT("Take two dressings"));
        Info.bAvailable &= !State->CompletedObjectives.Contains("City.LabKit") && Player->CanCarry("Field dressing",2);
        if (!Info.bAvailable) Info.Reason=FText::FromString(TEXT("Make room for two dressings"));
        return Info;
    }
    if (Site.Type==Aegis::Pump)
    {
        Info.bAvailable=Aegis::PumpAvailable(Trail,Site,State->CompletedObjectives);
        Info.Action=FText::FromString(std::string_view(Site.Event)=="City.PumpA" ? TEXT("Seal") : TEXT("Start"));
        if (!Info.bAvailable) Info.Reason=FText::FromString(TEXT("Seal intake A first"));
        return Info;
    }
    if (const auto* V=Aegis::WitnessFor(Site.Event))
    {
        Info.DisplayName=FText::FromString(UTF8_TO_TCHAR(V->Detail));
        Info.bAvailable &= !State->CompletedObjectives.Contains(FName(UTF8_TO_TCHAR(V->Flag)));
    }
    if (Site.Type==Aegis::Optional)
    {
        Info.Action=FText::FromString(TEXT("Capture    /    P for viewfinder"));
        Info.bAvailable=!State->Records.Archive.Contains(FName(UTF8_TO_TCHAR(Site.Name)));
    }
    if (!Info.bAvailable) Info.Reason=FText::FromString(Site.Type==Aegis::Range ? TEXT("Disable the sentry control with an aimed shot") : TEXT("Unavailable"));
    return Info;
}

void ACitySite::Interact_Implementation(AExpeditionCharacter* Player)
{
    if (GetPrompt_Implementation(Player).bAvailable)
        GetWorld()->GetAuthGameMode<AExpeditionGameMode>()->UseCitySite(Index,Player);
}
