#include "FieldDesk.h"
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
    return Done.Contains(Token(Id,1)) || Done.Contains(Token(Id,2));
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
