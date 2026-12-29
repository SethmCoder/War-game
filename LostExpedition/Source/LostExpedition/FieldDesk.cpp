#include "FieldDesk.h"
#include "ExpeditionPickup.h"
#include "CitySite.h"
#include "SeaStation.h"
#include "CityPlan.h"
#include "ComplexRules.h"
#include "FieldInquiry.h"
#include "ExpeditionCharacter.h"
#include "ExpeditionGameMode.h"
#include "ExpeditionGameInstance.h"
#include "ExpeditionPlayerController.h"
#include "Engine/World.h"

FName FExpeditionDesk::Token(int Id,int Route)
{
    return FName(*FString::Printf(TEXT("Evidence.%d.%d"),Id,Route));
}
bool FExpeditionDesk::Solved(const TArray<FName>& Done,int Id)
{
    return Done.Contains(Token(Id,1)) || Done.Contains(Token(Id,2)) || Done.Contains(Token(Id,7));
}
void FExpeditionDesk::Restore(const TArray<FName>& Done)
{
    Current=0;
    Cooldown=0;
    Source.Reset();
    for(int i=Done.Num()-1;i>=0;--i)
    {
        const FString Label=Done[i].ToString();
        if(!Label.StartsWith(TEXT("Evidence.")))continue;
        const int Id=FCString::Atoi(*Label.Mid(9));
        if(FieldInquiry::Lookup(Id)){Current=Id;break;}
    }
}
float FExpeditionDesk::Sight(const TArray<FName>& Done,int Part,bool Low,float Now) const
{
    if(!Current || Current/100!=Part)return 1.f;
    if(Now<Cooldown)return 1.35f;
    if(Done.Contains(Token(Current,1)))return .72f;
    return Low && Done.Contains(Token(Current,2)) ? .28f : 1.f;
}
void FExpeditionDesk::Open(AExpeditionCharacter& Player,int Id,bool Other,AActor* Site)
{
    auto* PC=Cast<AExpeditionPlayerController>(Player.GetController());
    if(!PC || !PC->Panel.IsNone() || !FieldInquiry::Lookup(Id))return;
    auto& Done=Player.GetGameInstance<UExpeditionGameInstance>()->CompletedObjectives;
    Current=Id;
    Remote=Other;
    if(Site)Source=Site;
    Response.Reset();
    Done.AddUnique(Token(Id,Other ? 6 : 5));
    PC->ShowPanel("Inquiry");
}
bool FExpeditionDesk::Secondary(AExpeditionCharacter& Player,AActor* Site)
{
    auto* State=Player.GetGameInstance<UExpeditionGameInstance>();
    if(!Current || Current/100!=State->CampaignPart() || !Site || !Player.bIsCrouched || !State->CompletedObjectives.Contains(Token(Current,5))
        || Solved(State->CompletedObjectives,Current) || Site==Source.Get())return false;
    if(Source.IsValid() && FVector::Dist2D(Site->GetActorLocation(),Source->GetActorLocation())<250)return false;
    // A second account must come from a relevant station, never an arbitrary prop.
    bool Related=false;
    if(auto* Pickup=Cast<AExpeditionPickup>(Site))
    {
        const FString Key=Pickup->PersistentId.ToString();
        const int Part=Current/100;
        if(Part==1)
        {
            const TCHAR* const Leads[]={TEXT("NE.Relay"),TEXT("FA.Fuse"),TEXT("FA.Plan"),TEXT("FA.Radio"),
                TEXT("PK.Courier"),TEXT("PK.Ledger"),TEXT(""),TEXT(""),TEXT(""),TEXT(""),TEXT("PK.Cargo"),TEXT("FA.Fuse")};
            Related=Current>=101 && Current<=112 && !Key.IsEmpty() && Key==Leads[Current-101];
        }
        if(Part==3)
        {
            const int Index=Underworks::Find(TCHAR_TO_UTF8(*Key));
            Related=Index>=Underworks::Photograph && Underworks::Missions[Current-301].Optional==Index;
        }
        if(Part==4)Related=Key==FString::Printf(TEXT("DB.Note%d"),Current-401);
        if(Part==5)Related=Current==508 && (Key=="JO.13" || Key=="JO.14");
    }
    if(auto* Station=Cast<ASeaStation>(Site))
        Related=(Current==107 && Station->Station==SeaRoute::Clinic) ||
            (Current==108 && Station->Station==SeaRoute::Diversion) ||
            (Current==109 && Station->Station==SeaRoute::Recall) ||
            (Current==110 && Station->Station==SeaRoute::Orders) ||
            (Current==201 && Station->Station==SeaRoute::Berth);
    if(auto* City=Cast<ACitySite>(Site))
        if(Current>=201 && Current<=212 && City->Index>=0 && City->Index<Aegis::SiteCount)
        {
            const auto& Point=Aegis::Sites[City->Index];
            for(const auto& Step:Aegis::Steps)
                if(Step.Mission==Current-200 && std::string_view(Step.Id)==Point.Event)Related=true;
        }
    if(!Related)return false;
    Open(Player,Current,true,nullptr);
    return true;
}
void FExpeditionDesk::Choose(AExpeditionGameMode& Game,AExpeditionCharacter& Player,int Digit)
{
    auto* PC=Cast<AExpeditionPlayerController>(Player.GetController());
    if(!PC || PC->Panel!="Inquiry" || !FieldInquiry::Lookup(Current))return;
    auto& Done=Player.GetGameInstance<UExpeditionGameInstance>()->CompletedObjectives;
    if(Digit==0){PC->CloseMenu();return;}
    if(Digit==5 && Done.Contains(Token(Current,Remote?5:6)))
    {
        Remote=!Remote;
        Response.Reset();
        return;
    }
    if(Solved(Done,Current))return;
    if(Digit==4 && Current>=100)
    {
        if(Response!=TEXT("Stand and fight? Press 4 again to call the patrol."))
        {
            Response=TEXT("Stand and fight? Press 4 again to call the patrol.");
            return;
        }
        Done.AddUnique(Token(Current,4));
        PC->CloseMenu();
        Game.Notify(TEXT("Challenge issued. Interact again to engage."));
        return;
    }
    if(Digit<1 || Digit>3)return;
    const float Now=Game.GetWorld()->GetTimeSeconds();
    if(Now<Cooldown){Response=TEXT("Channel busy. Leave the record until the watch resets.");return;}
    PC->CloseMenu();
    if(!FieldInquiry::Fits(Current,Remote,Digit))
    {
        Cooldown=Now+8;
        Game.Gunshot=true;
        Game.Notify(TEXT("The records disagree. Watch alerted for eight seconds."));
        return;
    }
    Done.AddUnique(Token(Current,Remote?2:1));
    Done.Remove(Token(Current,4));
    Game.Front.Reset();
    if(Current>=107 && Current<=109 && Remote)Game.RefreshSea();
    // Only commit the original action when it is still the actual focused object.
    if(Current==308 && Remote)Done.AddUnique("Evidence.Sync");
    if(Source.IsValid() && Player.InteractionTarget()==Source.Get() && Current!=304 && Current!=309 && Current!=511)
    {
        Player.Interact();
        return;
    }
    Game.Checkpoint();
    Game.Notify(TEXT("Record verified. Original site available."));
}

bool FExpeditionDesk::ApplyFinding(AExpeditionGameMode& Game,int Id)
{
    auto* State=Game.GetGameInstance<UExpeditionGameInstance>();
    if(!State || !FieldInquiry::Lookup(Id) || Id/100!=State->CampaignPart() ||
        Game.Front.Active() || Solved(State->CompletedObjectives,Id))return false;
    State->CompletedObjectives.AddUnique(Token(Id,7));
    if(Id==108 || Id==109)Game.RefreshSea();
    return true;
}
