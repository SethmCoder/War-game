#include "ExpeditionGameMode.h"
#include "CityRelief.h"
#include "CitySite.h"
#include "CityPlan.h"
#include "ExpeditionGameInstance.h"
#include "ExpeditionCharacter.h"
#include "ExpeditionPlayerController.h"
#include "ArchiveGuard.h"
#include "FieldCatalog.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"

void AExpeditionGameMode::EnterCityEvent(const char* Id)
{
    auto* State=GetGameInstance<UExpeditionGameInstance>();
    const int Before=State->CityTrail().Mission;
    if (!State->RecordCampaignEvent(UTF8_TO_TCHAR(Id))) return;
    RefreshCity();
    Checkpoint();
    if (State->CityTrail().Mission!=Before || std::string_view(Id)=="Saran" || std::string_view(Id)=="Analysis" ||
        std::string_view(Id)=="Cross" || std::string_view(Id)=="Imani" || std::string_view(Id)=="Rook" ||
        std::string_view(Id)=="OldLine" || std::string_view(Id)=="Regroup")
        StartCityShot(Before,Id);
}

void AExpeditionGameMode::RangeHit(AActor* Hit,bool Aimed)
{
    auto* Plate=Cast<ACitySite>(Hit);
    if (!Aimed || !Plate || GetGameInstance<UExpeditionGameInstance>()->CityTrail().Has("Hit") || !CityPoints.Contains(Plate) || Aegis::Sites[Plate->Index].Type!=Aegis::Range) return;
    auto* S=GetGameInstance<UExpeditionGameInstance>();
    if (!S->CityTrail().Has("Aim")) S->RecordCampaignEvent(TEXT("Aim"));
    Sound("Impact",Plate->GetActorLocation());
    EnterCityEvent("Hit");
    Notify(TEXT("Cross    Gun down. Reload, then take the orders before the watch arrives."));
}

void AExpeditionGameMode::UseCitySite(int32 Index,AExpeditionCharacter* Ward)
{
    if (!Ward || !CityPoints.IsValidIndex(Index) || InScene() ||
        FVector::Dist(Ward->GetActorLocation(),CityPoints[Index]->GetActorLocation())>365) return;
    const auto& Site=Aegis::Sites[Index];
    auto* S=GetGameInstance<UExpeditionGameInstance>();
    const auto& T=S->CityTrail();
    if (!Aegis::SiteOpen(T,Site)) return;
    const std::string_view Id=Site.Event;
    if (Site.Type==Aegis::AidCase)
    {
        if (S->CompletedObjectives.Contains("City.LabKit") || !Ward->CanCarry("Field dressing",2)) return;
        Ward->AddItem("Field dressing",2);
        S->CompletedObjectives.AddUnique("City.LabKit");
        RefreshCity();
        Checkpoint();
        Notify(UTF8_TO_TCHAR(Site.Response));
        return;
    }
    if (Site.Type==Aegis::Pump)
    {
        if (!Aegis::PumpAvailable(T,Site,S->CompletedObjectives)) return;
        S->CompletedObjectives.AddUnique(FName(UTF8_TO_TCHAR(Site.Event)));
        Sound("Receiver",Ward->GetActorLocation());
        RefreshCity();
        Checkpoint();
        Notify(UTF8_TO_TCHAR(Site.Response));
        return;
    }
    if (Site.Type==Aegis::Witness)
    {
        const FName Key(UTF8_TO_TCHAR(Site.Event));
        if (S->CompletedObjectives.Contains(Key)) return;
        S->CompletedObjectives.Add(Key);
        S->Records.File(FName(UTF8_TO_TCHAR(Site.Name)),UTF8_TO_TCHAR(Aegis::Zones[Site.D].Name));
        RefreshCity();
        Checkpoint();
        Feedback=UTF8_TO_TCHAR(Site.Response);
        return;
    }
    if (Site.Type==Aegis::Optional) { Photograph(); return; }
    if (Site.Type==Aegis::Range) return; // Fired rounds alone can satisfy the range test.
    if (Site.Type==Aegis::Evac)
    {
        S->CompletedObjectives.AddUnique(Id=="Homes" ? FName("Evac.Homes") : FName("Evac.Clinic"));
        Checkpoint();
        Notify(Aegis::ReadRelief(S->CompletedObjectives).HasGuide(Id=="Clinic") ? TEXT("Local guides are escorting this group") :
            TEXT("Stay within twelve metres of the group until it reaches shelter"));
        return;
    }
    if (Id=="Clear")
    {
        const bool Late=S->CompletedObjectives.Contains("Rescue.ClinicDelay") || S->CompletedObjectives.Contains("Rescue.HomesDelay");
        S->CompletedObjectives.AddUnique(Late ? FName("Rescue.Overflow") : FName("Rescue.OnTime"));
        if (S->CompletedObjectives.Contains("City.Family")) S->CompletedObjectives.AddUnique("Rescue.Dependent");
        S->Records.File(Late ? FName("Overflow report") : FName("Shelter report"),TEXT("Block C shelter"));
    }
    if (Id=="RollCall")
    {
        if (Locals.Num()<3) return;
        for (int i=0;i<3;++i)
            if (Locals[i]->IsHidden() || FVector::Dist2D(SeaOrigin(),Locals[i]->GetActorLocation())>770)
            {
                Notify(TEXT("Crew still missing from deck"));
                return;
            }
    }
    if (Id=="Issue")
    {
        if (!Ward->Inventory.Contains("Carbine"))
        {
            if (Ward->LoadUnits()+11>Pack::Capacity) { Notify(TEXT("Armory requires 5.5 kg of free capacity")); return; }
            Ward->AddItem("Carbine");
            Ward->Gun.Loaded=6;
        }
        Ward->ResetAction();
        Ward->EquippedWeapon="Carbine";
        Ward->Gun.Spare=FMath::Min(36,12*FMath::Max(0,Pack::Capacity-Ward->LoadUnits()+Pack::AmmoUnits(Ward->Gun.Spare)));
        if (T.Has("Issue")) { Notify(TEXT("Reserve replenished")); return; }
    }
    const bool Trusted=FExpeditionDesk::Solved(S->CompletedObjectives,200+T.Mission) &&
        S->CompletedObjectives.Contains(FExpeditionDesk::Token(200+T.Mission,2));
    if (Site.Type==Aegis::Quiet || (Trusted && (Id=="StopProduction" || Id=="StopResearch" || Id=="Ground" || Id=="Isolate" || Id=="Reroute")))
    {
        S->CompletedObjectives.AddUnique(FName(*(FString(TEXT("Quiet."))+UTF8_TO_TCHAR(Site.Event))));
        if (Id=="Shelter") S->CompletedObjectives.AddUnique("City.Trust");
    }
    else if (Id=="StopProduction" || Id=="StopResearch" || Id=="Ground" || Id=="Reroute")
        S->CompletedObjectives.AddUnique("City.Alert");
    const FName File(UTF8_TO_TCHAR(Site.Name));
    if (Site.Type==Aegis::RecordFile) S->Records.File(File,UTF8_TO_TCHAR(Aegis::Zones[Site.D].Name));
    if (Id=="Trials") S->Records.File("Lab dictation",UTF8_TO_TCHAR(Aegis::Zones[Site.D].Name));
    if (Id=="Saran") S->Records.File("Priority broadcast",UTF8_TO_TCHAR(Aegis::Zones[Site.D].Name));
    if (Id=="Cross") S->Records.File("Cross briefing",UTF8_TO_TCHAR(Aegis::Zones[Site.D].Name));
    if (Id=="Rook") S->Records.File("Machinist memo",UTF8_TO_TCHAR(Aegis::Zones[Site.D].Name));
    if (Id=="Imani") S->Records.File("Harbor message",UTF8_TO_TCHAR(Aegis::Zones[Site.D].Name));
    EnterCityEvent(Site.Event);
    Notify(UTF8_TO_TCHAR(Site.Response));
    NoticeUntil=GetWorld()->GetTimeSeconds()+6;
    if (Site.Type==Aegis::RecordFile && !InScene())
        if (auto* PC=Cast<AExpeditionPlayerController>(Ward->GetController())) PC->ReadFile(File);
    if (Id=="Imani") Sound("Vale",Ward->GetActorLocation());
    if (Id=="Rook") Sound("Machinist",Ward->GetActorLocation());
    if (Id=="Saran") Sound("Colonel",Ward->GetActorLocation());
    if (Id=="Cross") Sound("Officer",Ward->GetActorLocation());
}
