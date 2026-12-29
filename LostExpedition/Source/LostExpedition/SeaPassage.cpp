#include "ExpeditionGameMode.h"
#include "ExpeditionGameInstance.h"
#include "ExpeditionCharacter.h"
#include "ExpeditionPlayerController.h"
#include "SeaStation.h"
#include "ComplexEntry.h"
#include "JointEntry.h"
#include "ArchiveGuard.h"
#include "IslandRules.h"
#include "Namarra.h"
#include "WorkRules.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"

SeaRoute::Progress AExpeditionGameMode::Passage() const
{
    const auto* S=GetGameInstance<UExpeditionGameInstance>();
    const auto& Done=S->CompletedObjectives;
    const auto& Got=S->CollectedPickups;
    return {S->CampaignPart()>=4 ? SeaRoute::Desert : S->CampaignPart()==3 ? SeaRoute::Complex : S->CampaignPart()==2 ? SeaRoute::AegisDock : Done.Contains("BW.Arrived") ? SeaRoute::Blackwater :
        Done.Contains("GC.Arrived") ? SeaRoute::Graycap : Done.Contains("GF.Arrived") ? SeaRoute::Glass : SeaRoute::Port,
        Got.Contains("PK.Report"),Got.Contains("GF.Research"),Got.Contains("BW.Orders"),
        S->HasCampaignEvent(TEXT("Dock")),S->HasCampaignEvent(TEXT("Manifest")),
        S->HasCampaignEvent(TEXT("BerthLog")),S->HasCampaignEvent(TEXT("Board")),Got.Contains("GC.Plan"),Done.Contains("BW.Released"),
        Done.Contains("GF.Clinic"),Done.Contains("GC.Diversion"),Done.Contains("BW.Recall")};
}

FVector AExpeditionGameMode::SeaOrigin() const
{
    const auto Zone=Passage().Zone;
    if (Zone==SeaRoute::Desert) return Landing+FVector(0,800000,0);
    return Landing+FVector(Zone==SeaRoute::Port ? Island::Fort : 60000+int(Zone)*30000,0,0);
}

void AExpeditionGameMode::RefreshSea()
{
    const auto Route=Passage();
    DrivingAid=false;
    DispatchTravel=ComplexPulse=0;
    if (BuiltZone!=Route.Zone || SeaActors.IsEmpty() || (Route.Zone==SeaRoute::Desert && !JointSites.IsEmpty() && GetGameInstance<UExpeditionGameInstance>()->CampaignPart()!=5))
    {
        const bool Crossing=Locals.Num()>=3 && ((BuiltZone==SeaRoute::AegisDock && Route.Zone==SeaRoute::Complex) ||
            (BuiltZone==SeaRoute::Complex && Route.Zone==SeaRoute::Desert));
        TArray<TObjectPtr<AArchiveGuard>> Crew;
        if (Crossing) for (int i=0;i<3;++i) Crew.Add(Locals[i]);
        for (AActor* A:SeaActors) if (IsValid(A) && !Crew.Contains(Cast<AArchiveGuard>(A))) A->Destroy();
        JointSites.Reset(); JointProps.Reset();
        DesertSites.Reset();
        Airframe.Reset();
        PanelNeedle=0;
        DesertBarrier=ServiceTruck=nullptr;
        ComplexDoors.Reset();
        ComplexSites.Reset();
        DoorRules.Reset();
        ComplexWater.Reset();
        ComplexLighting.Reset();
        PatrolBoat=nullptr;
        HullParts.Reset();
        CityParts.Reset();
        CityPoints.Reset();
        Watch.Reset();
        Witnesses.Reset();
        Blackouts.Reset();
        ShelterLamps.Reset();
        GalleryLights.Reset();
        SentryLock=false;
        Locals.Reset();
        Beacons.Reset();
        Flood=nullptr;
        SeaActors.Reset();
        Stations.Reset();
        SeaGuard=nullptr;
        QuayGate=nullptr;
        LinkLamp=nullptr;
        BuiltZone=Route.Zone;
        if (BuiltZone==SeaRoute::Desert)
        {
            Locals=MoveTemp(Crew);
            BuildDesert();
        }
        else if (BuiltZone==SeaRoute::Complex)
        {
            Locals=MoveTemp(Crew);
            BuildComplex();
        }
        else BuildSea(BuiltZone);
    }
    if (BuiltZone==SeaRoute::Desert) { if(GetGameInstance<UExpeditionGameInstance>()->CampaignPart()==5) SyncJoint(); else SyncDesert(); return; }
    if (BuiltZone==SeaRoute::Complex) { SyncComplex(); return; }
    for (ASeaStation* Station:Stations)
    {
        const bool Hide=(Station->Station==SeaRoute::Ferry && !Route.Report) ||
            (Station->Station==SeaRoute::Dock && Route.Moored);
        Station->SetActorHiddenInGame(Hide);
        Station->SetActorEnableCollision(!Hide);
    }
    if (QuayGate)
    {
        QuayGate->SetActorHiddenInGame(Route.Moored);
        QuayGate->SetActorEnableCollision(!Route.Moored);
        LinkLamp->SetActorHiddenInGame(!Route.Linked);
        LinkLamp->SetActorEnableCollision(Route.Linked);
    }
    if (BuiltZone==SeaRoute::AegisDock)
    {
        bWaiting=false;
        SentryDelay=1.6f;
        CityClock=CityDelay=PanicUntil=HazardTime=0;
        for (AArchiveGuard* Person:Locals) Person->SetActorLocation(SeaOrigin());
        TrailMarks.Reset();
        for (AArchiveGuard* Guard:Watch) Guard->Id=NAME_None;
        RefreshCity();
    }
    if (SeaRoute::HasAnnex(BuiltZone))
    {
        const auto& Done=GetGameInstance<UExpeditionGameInstance>()->CompletedObjectives;
        for (int i=0;i<Watch.Num();++i)
        {
            const FName Key(*FString::Printf(TEXT("Island.Watch.%d.%d"),int(BuiltZone),i));
            const bool Reassigned=(BuiltZone==SeaRoute::Glass && Done.Contains("Evidence.107.2")) ||
                (BuiltZone==SeaRoute::Graycap && Done.Contains("Evidence.108.2")) ||
                (BuiltZone==SeaRoute::Blackwater && Done.Contains("Evidence.109.2"));
            // A corroborated routing discrepancy pulls the receiving watch off the quay.
            const bool Audit=i==0 && ((BuiltZone==SeaRoute::Graycap && Done.Contains("Evidence.108.7")) ||
                (BuiltZone==SeaRoute::Blackwater && Done.Contains("Evidence.109.7")));
            const bool RecalledByEvidence=(BuiltZone==SeaRoute::Glass && i==0 && WorkComplete(1015)) ||
                (BuiltZone==SeaRoute::Blackwater && ((i==0 && WorkComplete(1023)) || (i==1 && WorkComplete(1022))));
            const bool Away=RecalledByEvidence || Audit || Reassigned || Route.Released || Done.Contains(Key) || (BuiltZone==SeaRoute::Graycap && Route.Diverted && i==1);
            Watch[i]->Deploy(Key,SeaOrigin()+FVector(i ? 5510 : 2170,-4400,90),1160,i ? .72f : .95f,Away);
        }
    }
    if (SeaGuard)
    {
        const FName Key=BuiltZone==SeaRoute::Glass ? FName("GF.Guard") :
            BuiltZone==SeaRoute::Blackwater ? FName("BW.Guard") : BuiltZone==SeaRoute::Graycap ? FName("GC.Guard") : FName("DC.Guard");
        SeaGuard->Deploy(Key,SeaOrigin()+FVector(3120,0,90),0,.95f,
            Route.Released || (BuiltZone==SeaRoute::Blackwater && (Route.Recalled || WorkComplete(1024))) || GetGameInstance<UExpeditionGameInstance>()->CompletedObjectives.Contains(Key));
    }
}

void AExpeditionGameMode::MoveToDeck(AExpeditionCharacter* Hale)
{
    Hale->ResetAction();
    Hale->UnCrouch();
    Hale->GetCharacterMovement()->StopMovementImmediately();
    Hale->SetActorLocationAndRotation(SeaOrigin()+FVector(225,0,105),FRotator::ZeroRotator,false,nullptr,ETeleportType::TeleportPhysics);
    Hale->GetController()->SetControlRotation(FRotator(-9,0,0));
    Sight={};
    Exposure=Suspicion=0;
    UnderAim=false;
}

void AExpeditionGameMode::StartDeadCalm()
{
    auto* Hale=Cast<AExpeditionCharacter>(UGameplayStatics::GetPlayerPawn(this,0));
    if (!Hale || !Gate) return;
    if(InAircraft || DrivingAid)
    {
        InAircraft=false;
        Hale->SetActorHiddenInGame(false);
        Hale->SetActorEnableCollision(true);
        Hale->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
        UGameplayStatics::GetPlayerController(this,0)->SetViewTarget(Hale);
    }
    GetGameInstance<UExpeditionGameInstance>()->BeginDeadCalm();
    Hale->Inventory.Reset();
    Hale->SetGear(NAME_None);
    Hale->AddItem("Machete");
    Hale->AddItem("Field dressing",2);
    Hale->AddItem("Water and rations");
    Hale->EquippedWeapon="Machete";
    Hale->Gun.Loaded=Hale->Gun.Spare=0;
    GetGameInstance<UExpeditionGameInstance>()->Records.Recover();
    Hale->Health=Hale->Stamina=100;
    auto* EntryState=GetGameInstance<UExpeditionGameInstance>();
    if (!Underworks::Departure([&](const char* Key){return EntryState->RecordCampaignEvent(UTF8_TO_TCHAR(Key));}))
    {
        Feedback=TEXT("Could not initialize the departure record");
        return;
    }
    if (!Narrows::PrepareBriefing(EntryState->CompletedObjectives))
    {
        Feedback=TEXT("Missing Desert Base prerequisites");
        return;
    }
    SyncWorld();
    Hale->SetActorLocationAndRotation(SeaOrigin()+FVector(4550,-3200,110),FRotator::ZeroRotator);
    Hale->GetController()->SetControlRotation(FRotator(-8,0,0));
    BeginJoint();
}

void AExpeditionGameMode::UseStation(SeaRoute::Point Id,AExpeditionCharacter* Hale)
{
    const auto Route=Passage();
    if (!Route.Enabled(Id)) return;
    auto* S=GetGameInstance<UExpeditionGameInstance>();
    const auto& Site=SeaRoute::Sites[Id];
    if (!S->Records.Helming && FVector::Dist2D(Hale->GetActorLocation(),SeaOrigin()+FVector(Site.X,Site.Y,0))>330) return;
    if (S->Records.Helming && (Id!=SeaRoute::Vessel || !ExpeditionWork::Channel(S->Records.PassagePose.X,S->Records.PassagePose.Y,WorkComplete(1019),WorkComplete(1027)))) return;
    switch (Id)
    {
        case SeaRoute::Ferry:
            S->CompletedObjectives.AddUnique("GF.Arrived");
            Notify(TEXT("Glass Facility    /    Incoming freight from Kestrel"));
            break;
        case SeaRoute::Clinic:
            if (!Hale->CanCarry("Field dressing",2)) return;
            S->CompletedObjectives.AddUnique("GF.Clinic");
            Hale->AddItem("Field dressing",2);
            Notify(TEXT("Clinic locker    /    Two field dressings recovered"));
            break;
        case SeaRoute::Diversion:
            S->CompletedObjectives.AddUnique("GC.Diversion");
            if (Watch.IsValidIndex(1))
            {
                Watch[1]->SetActorHiddenInGame(true);
                Watch[1]->SetActorEnableCollision(false);
            }
            Notify(TEXT("False dispatch    /    East passage clear"));
            break;
        case SeaRoute::Recall:
            S->CompletedObjectives.AddUnique("BW.Recall");
            if (SeaGuard)
            {
                SeaGuard->SetActorHiddenInGame(true);
                SeaGuard->SetActorEnableCollision(false);
            }
            Notify(TEXT("Recall acknowledged    /    Quay unguarded"));
            break;
        case SeaRoute::Samples:
            S->CollectedPickups.AddUnique("GF.Research");
            Hale->AddItem("Transfer register");
            S->DiscoveredLocations.AddUnique("Graycap Airfield");
            S->Records.File("Nadir recording",UTF8_TO_TCHAR(Site.Label));
            Notify(TEXT("A fragment of Nadir's research log survived."));
            break;
        case SeaRoute::Launch:
            if(Hale->bIsCrouched && WorkComplete(1021))
            {
                S->CompletedObjectives.AddUnique("BW.Arrived");
                S->CompletedObjectives.AddUnique("Work.Dredger");
                Notify(TEXT("Blackwater    /    Maintenance berth clearance accepted"));
                break;
            }
            S->CompletedObjectives.AddUnique("GC.Arrived");
            Notify(TEXT("Graycap    /    No aircraft on the apron."));
            break;
        case SeaRoute::Plan:
            S->CollectedPickups.AddUnique("GC.Plan");
            Hale->AddItem("Flight plan");
            S->DiscoveredLocations.AddUnique("Blackwater Naval Base");
            break;
        case SeaRoute::Crossing:
            S->CompletedObjectives.AddUnique("BW.Arrived");
            Notify(TEXT("Blackwater    /    Regional command is still active"));
            break;
        case SeaRoute::Orders:
            S->CollectedPickups.AddUnique("BW.Orders");
            Hale->AddItem("Naval orders");
            Notify(TEXT("The same seal. The chart ends in fog."));
            break;
        case SeaRoute::Command:
            S->CompletedObjectives.AddUnique("BW.Released");
            S->Records.File("Command intercept",UTF8_TO_TCHAR(Site.Label));
            S->Records.File("Partial chart",UTF8_TO_TCHAR(Site.Label));
            RefreshSea();
            Notify(TEXT("Regional command offline    /    Resistance link restored"));
            break;
        case SeaRoute::Vessel:
            if (!S->Records.Helming)
            {
                if (!IsValid(PatrolBoat)) return;
                S->Records.Helming=true;
                S->Records.PassagePose=FVector(6710,-540,0);
                S->Records.PassageSpeed=0;
                RestoreBoat(Hale);
                Checkpoint();
                Notify(TEXT("Patrol boat   /   Steer starboard toward the orange channel marks"));
                return;
            }
            S->CompletedObjectives.AddUnique("BW.Departed");
            if (!S->RecordCampaignEvent(TEXT("Blackwater")))
            {
                S->CompletedObjectives.Remove("BW.Departed");
                S->Records.Helming=false;
                RestoreBoat(Hale);
                MoveToDeck(Hale);
                Notify(TEXT("Missing evidence from the expedition."));
                return;
            }
            S->Records.Helming=false;
            S->Records.File("Patterned transmission",UTF8_TO_TCHAR(Site.Label));
            Sound("Pattern",Hale->GetActorLocation());
            Notify(TEXT("Open Water    /    A patterned transmission repeats."));
            break;
        case SeaRoute::Dock:
            if (!S->RecordCampaignEvent(TEXT("Dock"))) return;
            S->DiscoveredLocations.AddUnique("Naval and Cargo");
            Notify(TEXT("Quay access restored."));
            break;
        case SeaRoute::Manifest:
            if (!S->RecordCampaignEvent(TEXT("Manifest"))) return;
            Hale->AddItem("Night manifest");
            Notify(TEXT("Night manifest archived"));
            break;
        case SeaRoute::Berth:
            if (!S->RecordCampaignEvent(TEXT("BerthLog"))) return;
            Hale->AddItem("Berth log");
            Notify(TEXT("Berth log archived"));
            break;
        case SeaRoute::Board:
            if (auto* PC=Cast<AExpeditionPlayerController>(Hale->GetController()))
            {
                Feedback.Reset();
                PC->ShowPanel("Board");
            }
            return;
        default: return;
    }
    Sound("Receiver",Hale->GetActorLocation());
    if (Route.Zone!=Passage().Zone)
    {
        SyncWorld();
        MoveToDeck(Hale);
    }
    else if (Id==SeaRoute::Dock) RefreshSea();
    Checkpoint();
    if (Id==SeaRoute::Vessel) StartCityShot(1,"Arrival");
    FName File=NAME_None;
    if (Id==SeaRoute::Samples) File="Transfer register";
    if (Id==SeaRoute::Plan) File="Flight plan";
    if (Id==SeaRoute::Orders) File="Naval orders";
    if (Id==SeaRoute::Command) File="Command intercept";
    if (Id==SeaRoute::Manifest) File="Night manifest";
    if (Id==SeaRoute::Berth) File="Berth log";
    if (!File.IsNone())
        if (auto* PC=Cast<AExpeditionPlayerController>(Hale->GetController())) PC->ReadFile(File);
}

void AExpeditionGameMode::CompareRecords(bool Correct)
{
    if (!Passage().CanLink()) return;
    if (!Correct)
    {
        Feedback=TEXT("The records do not support this connection.");
        return;
    }
    auto* State=GetGameInstance<UExpeditionGameInstance>();
    if (!State->RecordCampaignEvent(TEXT("Board"))) return;
    // The player has deliberately compared the two records and selected the shared code.
    auto& Records=State->Records;
    for (FName Doc:{FName("Night manifest"),FName("Berth log")})
    {
        Records.File(Doc,TEXT("Cargo quay"));
        Records.Analyzed.AddUnique(Doc);
        Records.Pins.AddUnique(Doc);
    }
    Records.Links.Add(TEXT("Berth log|Night manifest"),2);
    RefreshCity();
    LinkLamp->SetActorHiddenInGame(false);
    LinkLamp->SetActorEnableCollision(true);
    Checkpoint();
    Notify(TEXT("Dead Calm complete    /    Central Hub lead confirmed"));
}

void AExpeditionGameMode::SeaTick(float Delta,AExpeditionCharacter* Hale)
{
    if (BuiltZone==SeaRoute::Desert) { DesertTick(Delta,Hale); return; }
    if (BuiltZone==SeaRoute::Complex) { ComplexTick(Delta,Hale); return; }
    if (GetGameInstance<UExpeditionGameInstance>()->Records.Helming) { Pilot(Delta,Hale); return; }
    if (Hale->Health<=0 || Hale->GetActorLocation().Z<SeaOrigin().Z-(BuiltZone==SeaRoute::AegisDock ? 860 : 220))
    {
        GetGameInstance<UExpeditionGameInstance>()->Records.Recover();
        Hale->Health=Hale->Stamina=100;
        MoveToDeck(Hale);
        RefreshSea();
        Notify(TEXT("Recovered on deck"));
        return;
    }
    if (SeaRoute::HasAnnex(BuiltZone))
        for (AArchiveGuard* Guard:Watch)
            if (!Guard->IsHidden()) Guard->AdvanceBlade(Delta,Hale,Gunshot);
    if (SeaGuard && !SeaGuard->IsHidden() && (BuiltZone!=SeaRoute::AegisDock || Passage().Moored))
        SeaGuard->AdvanceBlade(Delta,Hale);
    if (BuiltZone==SeaRoute::AegisDock) CityTick(Delta,Hale);
    Gunshot=false;
    GatherThreats(Delta);
    UnderAim |= SentryLock;
}

void AExpeditionGameMode::RestoreBoat(AExpeditionCharacter* Ward)
{
    if (!Ward) return;
    const auto& R=GetGameInstance<UExpeditionGameInstance>()->Records;
    auto* Movement=Ward->GetCharacterMovement();
    if (!R.Helming && Movement->MovementMode==MOVE_None)
    {
        Movement->SetMovementMode(MOVE_Walking);
    }
    if (!IsValid(PatrolBoat)) return;
    if (!R.Helming)
    {
        PatrolBoat->SetActorLocationAndRotation(SeaOrigin()+FVector(6710,-540,0),FRotator::ZeroRotator);
        return;
    }
    Ward->ResetAction();
    Movement->StopMovementImmediately();
    Movement->DisableMovement();
    const auto& P=R.PassagePose;
    PatrolBoat->SetActorLocationAndRotation(SeaOrigin()+FVector(P.X,P.Y,0),FRotator(0,P.Z,0));
    Ward->SetActorLocationAndRotation(PatrolBoat->GetActorTransform().TransformPosition(FVector(495,0,133)),
        PatrolBoat->GetActorRotation(),false,nullptr,ETeleportType::TeleportPhysics);
    Ward->GetController()->SetControlRotation(FRotator(-16,P.Z,0));
}

void AExpeditionGameMode::Pilot(float Delta,AExpeditionCharacter* Ward)
{
    auto& R=GetGameInstance<UExpeditionGameInstance>()->Records;
    if (!IsValid(PatrolBoat) || Ward->Health<=0)
    {
        R.Helming=false;
        RestoreBoat(Ward);
        MoveToDeck(Ward);
        return;
    }
    Namarra::Boat B{R.PassagePose.X,R.PassagePose.Y,R.PassagePose.Z,R.PassageSpeed};
    const double OldYaw=B.Yaw;
    B.Move(Ward->GetInputAxisValue("MoveForward"),Ward->GetInputAxisValue("MoveRight"),FMath::Min(Delta,.1f));
    const bool ClearChannel=ExpeditionWork::Channel(B.X,B.Y,WorkComplete(1019),WorkComplete(1027));
    if (B.X>=14800 && !ClearChannel)
    {
        B={};
        Notify(TEXT("Outside the channel   /   Back at the berth"));
    }
    R.PassagePose=FVector(B.X,B.Y,B.Yaw);
    R.PassageSpeed=B.Speed;
    PatrolBoat->SetActorLocationAndRotation(SeaOrigin()+FVector(B.X,B.Y,0),FRotator(0,B.Yaw,0));
    Ward->SetActorLocationAndRotation(PatrolBoat->GetActorTransform().TransformPosition(FVector(495,0,133)),
        PatrolBoat->GetActorRotation(),false,nullptr,ETeleportType::TeleportPhysics);
    if (Ward->GetController())
    {
        auto View=Ward->GetController()->GetControlRotation();
        View.Yaw+=B.Yaw-OldYaw;
        Ward->GetController()->SetControlRotation(View);
    }
    if (ClearChannel) UseStation(SeaRoute::Vessel,Ward);
}
