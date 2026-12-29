#include "ComplexRules.h"
#include "ExpeditionPickup.h"
#include "FieldKit.h"
#include "BlackTideRules.h"
#include "Namarra.h"
#include "ExpeditionCharacter.h"
#include "ExpeditionGameInstance.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "IslandRules.h"
#include "FieldOps.h"
#include "InteractionRules.h"
#include "ExpeditionGameMode.h"
#include "ExpeditionPlayerController.h"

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
    FieldKit::Pickup(Mesh,PersistentId,ItemId);
    const UExpeditionGameInstance* Campaign = GetGameInstance<UExpeditionGameInstance>();
    if (Campaign && !PersistentId.IsNone()) SetCollected(Campaign->CollectedPickups.Contains(PersistentId));
}
void AExpeditionPickup::SetCollected(bool Collected)
{
    SetActorHiddenInGame(Collected);
    SetActorEnableCollision(!Collected);
}
FExpeditionPrompt AExpeditionPickup::GetPrompt_Implementation(AExpeditionCharacter* Player) const
{
    FExpeditionPrompt Info;
    const auto Spec=Interaction::Lookup(TCHAR_TO_UTF8(*PersistentId.ToString()));
    Info.DisplayName=Spec.Name ? FText::FromString(UTF8_TO_TCHAR(Spec.Name)) : FText::FromName(ItemId);
    Info.Action=FText::FromString(UTF8_TO_TCHAR(Spec.Action));
    const auto* State=GetGameInstance<UExpeditionGameInstance>();
    if (!State || !IsValid(Player) || IsHidden() || ItemId.IsNone() || PersistentId.IsNone())
    {
        Info.bAvailable=false;
        return Info;
    }
    if(PersistentId.ToString().StartsWith(TEXT("Work.")))
    {
        const auto* Mode=GetWorld()->GetAuthGameMode<AExpeditionGameMode>();
        Info.Action=FText::FromString(TEXT("Examine field packet"));
        Info.bAvailable=Mode && Mode->WorkAvailable(Mode->ActiveWork()) && !State->CompletedObjectives.Contains(PersistentId);
        return Info;
    }
    const auto& Found=State->CollectedPickups;
    const auto& Done=State->CompletedObjectives;
    const int Joint=Narrows::Find(TCHAR_TO_UTF8(*PersistentId.ToString()));
    if(Joint>=0){
        Info.DisplayName=FText::FromName(ItemId);
        Info.Action=FText::FromString(TEXT("Use"));
        const auto Progress=Narrows::Read(Done);
        Info.bAvailable=Progress.CanUse(Joint,State->Records.Recollections.FindRef("F2")==5);
        if(!Info.bAvailable && Progress.Ready(Joint)){
            Info.Reason=FText::FromString(Joint==7 ? TEXT("Watch active. Obtain a counterseal or clear the pier.") :
                TEXT("Complete the pump gallery recollection."));
            return Info;
        }
        if(!Info.bAvailable) Info.Reason=FText::FromString(Done.Contains(PersistentId)?TEXT("Filed"):TEXT("Awaiting clearance"));
        return Info;
    }
    const int Post=DryLake::Find(TCHAR_TO_UTF8(*PersistentId.ToString()));
    if (Post>=0)
    {
        Info.DisplayName=FText::FromName(ItemId);
        Info.Action=FText::FromString(TEXT("Use"));
        Info.bAvailable=DryLake::Read(Done).Ready(Post);
        if (!Info.bAvailable) Info.Reason=FText::FromString(Done.Contains(PersistentId)?TEXT("Filed"):TEXT("Awaiting clearance"));
        return Info;
    }
    const int Facility=Underworks::Find(TCHAR_TO_UTF8(*PersistentId.ToString()));
    if (Facility>=0)
    {
        Info.DisplayName=FText::FromName(ItemId);
        Info.Action=FText::FromString(TEXT("Use"));
        Info.bAvailable=Underworks::Read(Done).Ready(Facility);
        if (Underworks::Dial(Facility))
        {
            Info.Action=FText::FromString(FString::Printf(TEXT("04:%02d   /   Advance one minute"),
                Underworks::Minute(Done,Facility-Underworks::WestDial)));
        }
        const auto Progress=Underworks::Read(Done);
        if (Facility==Underworks::Compare && Progress.Has(Underworks::LogWest) && Progress.Has(Underworks::LogEast) && !Progress.Aligned())
        {
            Info.Reason=FText::FromString(TEXT("Set both clocks to the field-copy receipt times in the two orders"));
            return Info;
        }
        if (!Info.bAvailable) Info.Reason=FText::FromString(Done.Contains(PersistentId) ? TEXT("Recorded") : TEXT("Unavailable under current orders"));
        return Info;
    }
    const int SurveyIndex=Namarra::Index(TCHAR_TO_UTF8(*PersistentId.ToString()));
    if (SurveyIndex>=0)
    {
        Info.DisplayName=FText::FromName(ItemId);
        Info.Action=FText::FromString(SurveyIndex>=Namarra::Binder && SurveyIndex<Namarra::Leave ? TEXT("Inspect") : TEXT("Use"));
        Info.bAvailable=Namarra::Allowed(SurveyIndex,Done);
        if (!Info.bAvailable) Info.Reason=FText::FromString(Done.Contains(PersistentId) ? TEXT("Recorded") : TEXT("Complete the current assignment first"));
        return Info;
    }
    if (PersistentId=="WR.Marker" && !Done.Contains("NE.Report"))
        Info.Reason=FText::FromString(TEXT("Report the survey first"));
    const auto Task=BlackTide::Next(Found,Done);
    using Step=BlackTide::Task;
    if (PersistentId=="BT.Kit" || PersistentId=="BT.Observed" || PersistentId=="BT.Bypass" || PersistentId=="BT.Research")
    {
        const bool Ready=PersistentId=="BT.Kit" ? Task==Step::Kit :
            PersistentId=="BT.Observed" ? (Task==Step::Kit || Task==Step::Observe) :
            PersistentId=="BT.Research" ? Task==Step::Research :
            Task==Step::Pass || Task==Step::Breach || Task==Step::Research || Task==Step::Files;
        Info.bAvailable=Ready && !Done.Contains(PersistentId);
        if (!Info.bAvailable) Info.Reason=FText::FromString(Done.Contains(PersistentId) ?
            TEXT("Complete") : UTF8_TO_TCHAR(BlackTide::Briefs[int(Task)].Text));
        return Info;
    }
    if ((PersistentId=="BT.Pass" && Task!=Step::Pass) || (PersistentId=="BT.Files" && Task!=Step::Files))
        Info.Reason=FText::FromString(UTF8_TO_TCHAR(BlackTide::Briefs[int(Task)].Text));
    const auto Action=PersistentId=="FA.Radio" ? Island::Goal::Radio :
        PersistentId=="FA.Relay" ? Island::Goal::Relay : Island::Goal::Blade;
    if (!Island::CanUse(Action,Found.Contains("FA.Fuse"),Found.Contains("FA.Plan"),Found.Contains("FA.Radio")))
        Info.Reason=FText::FromString(PersistentId=="FA.Radio" ? TEXT("Receiver circuit incomplete") : TEXT("No authenticated signal"));
    if (PersistentId=="PK.Clinic" && !Player->Inventory.Contains("Clinic shipment"))
        Info.Reason=FText::FromString(TEXT("Bring the shipment from the pier"));
    const bool Copy=FieldOps::Evidence(Pack::Find(TCHAR_TO_UTF8(*ItemId.ToString())));
    if (PersistentId=="PK.Cargo" && !Player->CanCarry("Clinic shipment"))
        Info.Reason=FText::FromString(TEXT("Make space for four units"));
    if (!PersistentId.ToString().StartsWith(TEXT("PK.")) && !Player->CanCarry(ItemId,Quantity))
    {
        if (Copy) Info.Action=FText::FromString(TEXT("Copy"));
        else Info.Reason=FText::FromString(TEXT("Insufficient pack space"));
    }
    Info.bAvailable=Interaction::Eligible(Found.Contains(PersistentId),Quantity,Info.Reason.IsEmpty());
    return Info;
}

void AExpeditionPickup::Interact_Implementation(AExpeditionCharacter* Player)
{
    const auto Info=GetPrompt_Implementation(Player);
    auto* Raid=GetWorld()->GetAuthGameMode<AExpeditionGameMode>();
    if (!Info.bAvailable)
    {
        if (Raid) Raid->Feedback=Info.Reason.IsEmpty() ? TEXT("Unavailable") : Info.Reason.ToString();
        return;
    }
    const int Facility=Underworks::Find(TCHAR_TO_UTF8(*PersistentId.ToString()));
    if(PersistentId.ToString().StartsWith(TEXT("Work."))){if(Raid)Raid->ReadWork(this,Player);return;}
    if (Facility>=0) { if (Raid) Raid->UseComplex(Facility,Player); return; }
    const int Post=DryLake::Find(TCHAR_TO_UTF8(*PersistentId.ToString()));
    if (Post>=0) { if (Raid) Raid->UseDesert(Post,Player); return; }
    const int Joint=Narrows::Find(TCHAR_TO_UTF8(*PersistentId.ToString()));
    if(Joint>=0){if(Raid)Raid->UseJoint(Joint,Player);return;}
    auto* Campaign=GetGameInstance<UExpeditionGameInstance>();
    const int SurveyIndex=Namarra::Index(TCHAR_TO_UTF8(*PersistentId.ToString()));
    if (SurveyIndex>=0) { if (Raid) Raid->UseSurvey(SurveyIndex,Player); return; }
    if (PersistentId=="BT.Kit" || PersistentId=="BT.Observed" || PersistentId=="BT.Bypass" || PersistentId=="BT.Research")
    {
        if (!Raid) return;
        Campaign->CompletedObjectives.AddUnique(PersistentId);
        if (PersistentId=="BT.Kit")
        {
            Player->Gun.Spare=BlackTide::Resupply(Player->Gun.Spare);
            Raid->Notify(TEXT("Reyes    Spare mags in the side pouch. This time let me check you before you walk off."));
        }
        else if (PersistentId=="BT.Observed")
            Raid->Notify(TEXT("Park    Patrol turns at the crates. Moss can kill the sweep from south signals."));
        else if (PersistentId=="BT.Bypass")
            Raid->Notify(TEXT("Moss    Sweep's blind. Bell, you've got a clean run."));
        else
        {
            Campaign->CompletedObjectives.AddUnique("BT.MapFile");
            Campaign->DiscoveredLocations.AddUnique("Saltwater Archive");
            Raid->Notify(TEXT("Archive plan downloaded   /   Trial power readings have no listed generator."));
        }
        Raid->Sound("Receiver",GetActorLocation());
        Raid->Checkpoint();
        return;
    }
    if (Campaign->Records.Dropped.Contains(PersistentId))
    {
        if (!Player->CanCarry(ItemId)) return;
        Player->AddItem(ItemId);
        Campaign->Records.Dropped.Remove(PersistentId);
        Campaign->Records.DropPositions.Remove(PersistentId);
        Destroy();
        return;
    }
    if (PersistentId.ToString().StartsWith(TEXT("PK.")))
    {
        if (Raid && !Raid->UsePort(this,Player)) Raid->Feedback=TEXT("Access denied");
        return;
    }
    if (PersistentId=="FA.Blade") Player->EquippedWeapon = ItemId;
    if (PersistentId=="FA.Radio") Player->Inventory.Remove("Receiver fuse");
    Player->AddItem(ItemId, Quantity);
    Campaign->CollectedPickups.AddUnique(PersistentId);
    SetCollected(true);
    if (Raid)
    {
        Raid->Notify(Info.DisplayName.ToString()+(Player->Inventory.Contains(ItemId) ? TEXT(" received") : TEXT(" copied")));
        // Other campaign items checkpoint after the mission state advances.
        if (PersistentId=="BT.Med" || PersistentId=="BT.Pass") Raid->Checkpoint();
        if (PersistentId!="BT.Files" && PersistentId!="WR.Marker" && FieldOps::Evidence(Pack::Find(TCHAR_TO_UTF8(*ItemId.ToString()))))
            if (auto* PC=Cast<AExpeditionPlayerController>(Player->GetController())) PC->ReadFile(ItemId);
    }
}
