#include "CampaignBridge.h"
#include "MissionLedger.h"
#include "DesertRules.h"
#include "JointRules.h"
#include "WardHistory.h"
#include "ComplexRules.h"
#include "ExpeditionGameInstance.h"

void UExpeditionGameInstance::BeginDeadCalm()
{
    Records=FFieldRecords{};
    Baseline=nullptr;
    CompletedObjectives.Reset();
    CollectedPickups.Reset();
    DiscoveredLocations.Reset();
    Explored.Reset();
    CampaignEvents={FString(TEXT("Chapter.DeadCalm"))};
    Trail={};
    Trail.Begin(true);
    OnCampaignChanged.Broadcast();
}

void UExpeditionGameInstance::ResetTrail()
{
    Records=FFieldRecords{};
    CampaignEvents.Reset();
    Trail={};
    OnCampaignChanged.Broadcast();
}

int32 UExpeditionGameInstance::AegisMission() const
{
    return FMath::Min(Trail.Mission,Aegis::MissionCount);
}

FString UExpeditionGameInstance::CampaignTitle() const
{
    if(CampaignPart()==5){ const auto P=Narrows::Read(CompletedObjectives); if(P.Has(11)) return TEXT("Joint Operation complete"); return UTF8_TO_TCHAR(Narrows::Posts[P.Next()].Title); }
    if (CampaignPart()==4) return UTF8_TO_TCHAR(DryLake::Chapters[DryLake::Read(CompletedObjectives).Stage()].Name);
    if (CampaignPart()==3)
    {
        const int N=Underworks::Read(CompletedObjectives).Chapter();
        if (N>=10) return TEXT("The Hidden Complex  /  Withdrawn");
        return UTF8_TO_TCHAR(Underworks::Missions[N].Title);
    }
    if (!Trail.Mission) return UTF8_TO_TCHAR(History::Sections[StorySection()]);
    if (Trail.Mission>Aegis::MissionCount) return TEXT("The Floating City  /  Escaped");
    return UTF8_TO_TCHAR(Aegis::Chapters[Trail.Mission-1].Title);
}

FString UExpeditionGameInstance::CampaignLead() const
{
    if(CampaignPart()==5){ const auto P=Narrows::Read(CompletedObjectives); if(P.Has(11)) return TEXT("Joint Operation complete"); return UTF8_TO_TCHAR(LedgerRules::JointGoals[P.Next()]); }
    if (CampaignPart()==4) return UTF8_TO_TCHAR(LedgerRules::DesertGoals[DryLake::Read(CompletedObjectives).Stage()]);
    if (CampaignPart()==3)
    {
        const int N=Underworks::Read(CompletedObjectives).Chapter();
        if (N>=10) return TEXT("Dispatch recovered   /   End of Part 3");
        if (Underworks::Read(CompletedObjectives).Ready(Underworks::WestDial))
            return TEXT("Set west and east clocks to the field-copy receipt times in both orders");
        return UTF8_TO_TCHAR(LedgerRules::UndergroundGoals[N]);
    }
    static constexpr const TCHAR* Briefs[]={
        TEXT(""), TEXT("Establish how the city receives military freight."),
        TEXT("Identify who allocates transport."), TEXT("Establish whether residents can leave safely."),
        TEXT("Interrupt military resupply without abandoning workers."), TEXT("Cross needs the order book beyond the automated sentry."),
        TEXT("End military trials and preserve their records."), TEXT("Protect the group from the security response."),
        TEXT("Prevent military deployment."), TEXT("Isolate support for restricted operations."),
        TEXT("End organized defense."), TEXT("Account for the team and civilian evacuees."),
        TEXT("End military shipping and escape with the evidence.")
    };
    return Trail.Mission>Aegis::MissionCount ? FString() : FString(Briefs[Trail.Mission]);
}

FString UExpeditionGameInstance::DistrictCondition(FName DistrictId) const
{
    for (int i=0;i<Aegis::DistrictCount;++i)
    {
        if (DistrictId!=FName(UTF8_TO_TCHAR(Aegis::DistrictIds[i]))) continue;
        if (!Trail.World.Discovered(static_cast<Aegis::District>(i))) break;
        return UTF8_TO_TCHAR(Aegis::Conditions[static_cast<int>(Trail.World.State[i])]);
    }
    return FString();
}

bool UExpeditionGameInstance::HasCampaignEvent(const FString& EventId) const
{
    return CampaignEvents.Contains(EventId);
}

bool UExpeditionGameInstance::RecordCampaignEvent(const FString& EventId)
{
    if (EventId==TEXT("Blackwater"))
    {
        if (!Trail.Begin(CampaignBridge::Ready(CollectedPickups,CompletedObjectives))) return false;
    }
    else if (!Trail.Record(TCHAR_TO_UTF8(*EventId))) return false;
    CampaignEvents.Add(EventId);
    OnCampaignChanged.Broadcast();
    return true;
}
