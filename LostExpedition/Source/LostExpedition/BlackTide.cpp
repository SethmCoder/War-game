#include "ExpeditionGameMode.h"
#include "MissionLedger.h"
#include "ExpeditionSaveGame.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "FieldKit.h"
#include "ProceduralMeshComponent.h"
#include "BlackTideRules.h"
#include "ArchiveGuard.h"
#include "ArchiveDoor.h"
#include "Camera/CameraActor.h"
#include "ExpeditionGameInstance.h"
#include "ExpeditionCharacter.h"
#include "ExpeditionPickup.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "GameFramework/Controller.h"
#include "Engine/PointLight.h"
#include "Components/LightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "ExpeditionPlayerController.h"

namespace
{
    const FVector Pass(1000,-480,112), Files(4420,0,112);

    BlackTide::Phase Stage(const UExpeditionGameInstance& State)
    {
        return BlackTide::Current(State.CollectedPickups.Contains("BT.Pass"),
            State.CollectedPickups.Contains("BT.Files"), State.CompletedObjectives.Contains("BT.Extracted"));
    }

    void Paint(UStaticMeshComponent* Mesh, FLinearColor Tint)
    {
        if (auto* Mat = Mesh->CreateDynamicMaterialInstance(0))
            Mat->SetVectorParameterValue(TEXT("Color"), Tint);
    }
}

void AExpeditionGameMode::InitGame(const FString& MapName,const FString& Options,FString& ErrorMessage)
{
    Super::InitGame(MapName,Options,ErrorMessage);
    if (GetWorld()->GetMapName().EndsWith(TEXT("Entry")))
        GetWorld()->SpawnActor<APlayerStart>(FVector(0,0,100),FRotator::ZeroRotator);
}

void AExpeditionGameMode::StartPlay()
{
    Super::StartPlay();
    auto* World = GetWorld();
    auto* Player = Cast<AExpeditionCharacter>(UGameplayStatics::GetPlayerPawn(this,0));
    if (!Player || !Block || !World->GetMapName().EndsWith(TEXT("Entry"))) return;
    Landing = Player->GetActorLocation() - FVector(0,0,100);
    auto Box = [&](FVector Center, FVector Size, FLinearColor Tint, bool Solid = true,bool Door = false)
    {
        AStaticMeshActor* Actor = Door ? World->SpawnActor<AArchiveDoor>() : World->SpawnActor<AStaticMeshActor>();
        auto* Mesh = Actor->GetStaticMeshComponent();
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetStaticMesh(Block);
        Mesh->SetCollisionProfileName(Solid ? TEXT("BlockAllDynamic") : TEXT("NoCollision"));
        Actor->SetActorLocation(Landing + Center);
        Actor->SetActorScale3D(Size / 100.);
        if (Tint==FLinearColor(.29,.32,.31) && Cement) Surface(Mesh,Size,false);
        else Paint(Mesh,Tint);
        return Actor;
    };
    const FLinearColor Concrete(.29,.32,.31), Steel(.08,.12,.13), Amber(1,.53,.05);
    World->SpawnActor<ASkyAtmosphere>();
    auto* Sun = World->SpawnActor<ADirectionalLight>(FVector(0,0,4000),FRotator(-48,35,0));
    Sun->GetLightComponent()->SetMobility(EComponentMobility::Movable);
    Sun->GetLightComponent()->SetIntensity(6);
    if (auto* Light = Cast<UDirectionalLightComponent>(Sun->GetLightComponent()))
    {
        Light->SetLightColor(FLinearColor(1,.91,.77));
        Light->SetDynamicShadowDistanceMovableLight(8500.f);
        Light->SetDynamicShadowCascades(3);
    }
    auto* Mist = World->SpawnActor<AExponentialHeightFog>(Landing,FRotator::ZeroRotator);
    auto* Humidity = Mist->GetComponent();
    Humidity->SetMobility(EComponentMobility::Movable);
    Humidity->SetFogDensity(.033f);
    Humidity->SetFogHeightFalloff(.19f);
    Humidity->SetStartDistance(1150.f);
    Humidity->SetFogInscatteringColor(FLinearColor(.47,.58,.62));
    BuildIsland();
    BuildStaging();
    Box({2200,0,-60},{6000,3200,120},Concrete);
    Box({0,0,1},{540,540,2},Amber,false);
    for (int Side : {-1,1})
    {
        Box({2200,Side*1550.,200},{6000,100,400},Steel);
        Box({4200,Side*820.,220},{1700,60,440},Concrete);
        Box({3380,Side*490.,220},{60,680,440},Concrete);
        FieldKit::Attach(Box({2200+Side*380.,Side*450.,85},{380,420,170},Steel)->GetStaticMeshComponent(),"ArchiveFreight");
    }
    Box({-750,0,200},{100,3100,400},Steel);
    Box({5150,0,200},{100,3100,400},Steel);
    Box({4200,0,460},{1800,1750,40},Steel);
    auto* GateProxy = Box({3380,0,220},{50,300,440},Amber,true,true);
    Gate=GateProxy;
    if (auto* Panel=FieldKit::Build(GateProxy->GetStaticMeshComponent(),"ArchiveGate"))
    {
        Panel->SetRelativeLocationAndRotation(FVector(0,0,-50),FRotator(0,90,0));
        GateProxy->GetStaticMeshComponent()->SetVisibility(false,false);
    }
    Scanner = Box({2200,0,3},{1600,250,5},FLinearColor(1,.04,.015),false);
    auto* Light = World->SpawnActor<APointLight>(Landing+FVector(4150,0,350),FRotator::ZeroRotator);
    Light->GetLightComponent()->SetMobility(EComponentMobility::Movable);
    Light->GetLightComponent()->SetIntensity(4500);
    auto Pickup = [&](FVector At, FName Id, FName Item)
    {
        Box(At-FVector(0,0,65),{95,125,94},Steel);
        FTransform Transform(FRotator::ZeroRotator,Landing+At,FVector(.38,.52,.36));
        auto* Object = World->SpawnActorDeferred<AExpeditionPickup>(
            AExpeditionPickup::StaticClass(),Transform,nullptr,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
        Object->ItemId = Item;
        Object->PersistentId = Id;
        Object->Mesh->SetStaticMesh(Block);
        Paint(Object->Mesh,Amber);
        Object->FinishSpawning(Transform);
    };
    // Two side wings open west onto the perimeter lane. Leave the patrol corridor clear.
    auto Prop=[&](FVector Floor,FVector Size,FName Model)
    {
        auto* Proxy=Box(Floor+FVector(0,0,Size.Z*.5),Size,Steel);
        FieldKit::Attach(Proxy->GetStaticMeshComponent(),Model);
    };
    for (int Side : {-1,1})
    {
        const double Y=Side*1170.;
        Box({4230,Y,375},{1700,680,30},Steel);
        Box({3380,Y+Side*228,180},{40,200,360},Concrete);
        Box({3380,Y-Side*228,180},{40,200,360},Concrete);
        auto* Lamp=World->SpawnActor<APointLight>(Landing+FVector(4120,Y,298),FRotator::ZeroRotator);
        Lamp->GetLightComponent()->SetMobility(EComponentMobility::Movable);
        Lamp->GetLightComponent()->SetIntensity(3500);

        // Staggered checkpoint parapets leave the central fire lane and both flanks open.
        Box({730,Side*570.,52},{46,355,104},Concrete);
        Prop({3040,Side*1300.,0},{215,132,108},"StoresChest");
    }
    for (int i=0;i<4;++i) Prop({3620.+350*i,1390,0},{220,100,66},"BarracksCot");
    Prop({290,-1260,0},{495,224,250},"SaltwaterTruck");
    Prop({4780,930,0},{130,70,192},"Locker");
    Prop({4880,-1410,0},{195,78,330},"SwitchRack");
    Prop({3720,-1330,0},{154,76,128},"FieldDesk");
    Prop({4670,-990,0},{74,84,164},"BriefingBoard");
    Prop({2960,-1430,0},{44,44,840},"LatticeMast");
    Prop({2960,-1430,745},{80,470,170},"RelayArray");
    Box({2780,-1140,325},{490,660,24},Steel);
    Box({2990,-1130,156},{40,652,312},Concrete);
    Prop({4750,-585,0},{74,84,155},"Microscope");
    Prop({4810,560,0},{154,76,128},"FieldDesk");
    Box({4330,-610,140},{22,370,280},Concrete);
    auto Station=[&](FName Id,FName Model,FVector Foot,FVector Size)
    {
        const FTransform Pose(FRotator::ZeroRotator,Landing+Foot+FVector(0,0,Size.Z*.5),Size/100.);
        auto* Site=World->SpawnActorDeferred<AExpeditionPickup>(AExpeditionPickup::StaticClass(),
            Pose,nullptr,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
        Site->ItemId=Id;
        Site->PersistentId=Id;
        Site->Mesh->SetStaticMesh(Block);
        Site->Mesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
        Site->FinishSpawning(Pose);
        FieldKit::Attach(Site->Mesh,Model);
    };
    Station("BT.Kit","StoresChest",{190,390,0},{220,132,108});
    Station("BT.Observed","Dispatch",{865,905,0},{74,84,137});
    Station("BT.Bypass","SignalDesk",{2750,-1080,0},{74,84,136});
    Station("BT.Research","Terminal",{4020,-560,0},{74,84,136});
    Pickup(Pass,"BT.Pass","Archive pass");
    Pickup(Files,"BT.Files","Namarra dossier");
    Pickup({800,480,112},"BT.Med","Field dressing");
    FieldKit::Attach(Box({480,-260,68},{85,235,136},Steel)->GetStaticMeshComponent(),"FuelBank");
    ShotCamera = World->SpawnActor<ACameraActor>();
    for (int Index=0; Index<3; ++Index)
        Guards.Add(World->SpawnActor<AArchiveGuard>());
    for (int Index=0;Index<7;++Index)
        Squad.Add(World->SpawnActor<AArchiveGuard>());
    SyncWorld();
    if (auto* PC = Cast<AExpeditionPlayerController>(Player->GetController())) PC->ShowPanel("Title");
}

FVector AExpeditionGameMode::Target() const
{
    const auto Route=Passage();
    if (Route.Zone==SeaRoute::Desert)
    {
        if(!JointSites.IsEmpty()) return JointSites[Narrows::Read(GetGameInstance<UExpeditionGameInstance>()->CompletedObjectives).Next()]->GetActorLocation();
        const int i=DryLake::Read(GetGameInstance<UExpeditionGameInstance>()->CompletedObjectives).Next();
        return DesertSites.IsValidIndex(i) ? DesertSites[i]->GetActorLocation() : SeaOrigin();
    }
    if (Route.Zone==SeaRoute::Complex) return SeaOrigin();
    if (Route.Zone!=SeaRoute::Port || Route.Report)
    {
        const auto& S=SeaRoute::Sites[Route.Linked ? SeaRoute::Board : Route.Next()];
        return SeaOrigin()+FVector(S.X,S.Y,125);
    }
    if (RaidOver) { FVector Point; IslandTask(Point); return Point; }
    const auto* State=GetGameInstance<UExpeditionGameInstance>();
    const auto& Order=BlackTide::Briefs[int(BlackTide::Next(State->CollectedPickups,State->CompletedObjectives))];
    return Landing+FVector(Order.X,Order.Y,110);
}

FString AExpeditionGameMode::Objective() const
{
    const auto Route=Passage();
    const auto& Found=GetGameInstance<UExpeditionGameInstance>()->CollectedPickups;
    if (Route.Zone==SeaRoute::Complex || Route.Zone==SeaRoute::Desert)
    {
        const auto* State=GetGameInstance<UExpeditionGameInstance>();
        return State->CampaignTitle()+TEXT("   /   ")+State->CampaignLead();
    }
    if (Route.Linked)
    {
        const auto* State=GetGameInstance<UExpeditionGameInstance>();
        const auto& T=State->CityTrail();
        if (T.Mission>Aegis::MissionCount) return TEXT("Open water    /    Aegis silenced");
        if (T.Mission==5 && T.Has("Issue") && !T.Has("Reload"))
            return T.Has("Hit") ? TEXT("First Shot    /    Complete a reload") : TEXT("First Shot    /    Shoot the orange sentry control in the south lane");
        if (T.Mission==11 && T.Has("Regroup") && !T.Has("Clear"))
            return FString::Printf(TEXT("Shelter    /    %d of 2 groups safe    /    Stay near evacuees"),int(T.Has("Homes"))+int(T.Has("Clinic")));
        return State->CampaignTitle()+TEXT("    /    ")+State->CampaignLead();
    }
    if (Route.Zone==SeaRoute::AegisDock)
        return Route.Freight && Route.Terminal ? TEXT("Establish how the two cargo services are connected") :
            TEXT("Determine how Aegis receives military freight");
    if (Route.Zone==SeaRoute::Blackwater && GetGameInstance<UExpeditionGameInstance>()->Records.Helming) return TEXT("Hold W for power, A/D to steer between the offshore lights");
    if (Route.Zone==SeaRoute::Blackwater)
        return Route.Released ? TEXT("Leave the archipelago with the evidence") : TEXT("Break regional command and identify the offshore route");
    if (Route.Zone==SeaRoute::Graycap) return TEXT("Account for the sealed freight leaving Graycap");
    if (Route.Zone==SeaRoute::Glass) return Route.Research ? TEXT("Trace the shipment beyond Glass") : TEXT("Establish the purpose of the trial equipment");
    if (Route.Report) return TEXT("Investigate the missing freight at Glass Facility");
    if (PortOpen)
    {
        if (Found.Contains("PK.Rook")) return TEXT("Establish who had access to expedition coordinates");
        if (Found.Contains("PK.Safe") || Found.Contains("PK.Courier")) return TEXT("Bring the captive technician to safety");
        return TEXT("Identify who moved the disputed freight");
    }
    if (RaidOver && !PortOpen)
    {
        const FString Order=SurveyOrder();
        if (!Order.IsEmpty()) return Order;
    }
    if (AtFort)
    {
        if (!Found.Contains("FA.Radio") || !Found.Contains("FA.Blade") || !Found.Contains("FA.Kit"))
            return TEXT("Secure supplies, protection and contact at Fort Ardent");
        return Found.Contains("FA.Relay") ? TEXT("Reestablish a safe base of operations") :
            TEXT("End Directorate surveillance of the perimeter");
    }
    if (RaidOver) return TEXT("Investigate signs of weapons testing");
    const auto Task=BlackTide::Next(Found,GetGameInstance<UExpeditionGameInstance>()->CompletedObjectives);
    if (Task==BlackTide::Task::Breach && GetGameInstance<UExpeditionGameInstance>()->CompletedObjectives.Contains("BT.Bypass"))
        return TEXT("Unlock the archive door while the scanner is offline");
    return UTF8_TO_TCHAR(LedgerRules::RaidGoals[int(Task)]);
}

bool AExpeditionGameMode::ImportBlackTide()
{
    FString File=FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectDir(),
        TEXT("../BlackTide/Saved/SaveGames/BlackTide_Standalone_1.sav")));
    FPaths::CollapseRelativeDirectories(File);
    TArray<uint8> Data;
    const auto* Prior=FFileHelper::LoadFileToArray(Data,*File)
        ? Cast<UExpeditionSaveGame>(UGameplayStatics::LoadGameFromMemory(Data)) : nullptr;
    if(!Gate || !Prior || Prior->Version!=1 || !Prior->CompletedObjectives.Contains("BT.Extracted") ||
        !Prior->CompletedObjectives.Contains("BT.Vault") || !Prior->CollectedPickups.Contains("BT.Files"))
    {
        Feedback=TEXT("Complete extraction in the adjacent BlackTide project first.");
        return false;
    }
    StartRaid(Prior);
    return true;
}

void AExpeditionGameMode::StartRaid(const UExpeditionSaveGame* Prior)
{
    if (!Gate) return;
    auto* State = GetGameInstance<UExpeditionGameInstance>();
    auto* P = CastChecked<AExpeditionCharacter>(UGameplayStatics::GetPlayerPawn(this,0));
    if (InAircraft || DrivingAid)
    {
        InAircraft=false;
        P->SetActorHiddenInGame(false);
        P->SetActorEnableCollision(true);
        P->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
        UGameplayStatics::GetPlayerController(this,0)->SetViewTarget(P);
    }
    State->Baseline=nullptr;
    State->CollectedPickups.Reset();
    State->CompletedObjectives.Reset();
    State->DiscoveredLocations.Reset();
    State->Explored.Reset();
    State->ResetTrail();
    P->Inventory.Reset();
    P->SetGear(NAME_None);
    P->EquippedWeapon = "Carbine";
    P->AddItem("Carbine");
    P->Gun = {};
    P->Gun.Spare=24;
    GetGameInstance<UExpeditionGameInstance>()->Records.Recover();
    P->Health = P->Stamina = 100;
    P->UnCrouch();
    P->SetActorLocationAndRotation(Landing+FVector(0,0,100),FRotator::ZeroRotator);
    P->GetController()->SetControlRotation(FRotator(-10,0,0));
    for (TActorIterator<AExpeditionPickup> It(GetWorld()); It; ++It) It->SetCollected(false);
    Feedback.Empty();
    Notice.Empty();
    if(Prior)
    {
        for(FName Key:Prior->CompletedObjectives)
            if(Key.ToString().StartsWith(TEXT("BT.")))State->CompletedObjectives.AddUnique(Key);
        State->CollectedPickups.AddUnique("BT.Files");
        State->CollectedPickups.AddUnique("BT.Pass");
        State->DiscoveredLocations.AddUnique("Namarra Archipelago");
        P->AddItem("Namarra dossier");
        P->AddItem("Archive pass");
        for(TActorIterator<AExpeditionPickup> It(GetWorld());It;++It)
            if(State->CollectedPickups.Contains(It->PersistentId))It->SetCollected(true);
        SyncWorld();
        EnterStaging(false);
        return;
    }
    SyncWorld();
    BeginScene(RaidCombat::Scene::Contact);
}

void AExpeditionGameMode::SyncWorld()
{
    Inquiry.Restore(GetGameInstance<UExpeditionGameInstance>()->CompletedObjectives);
    Front.Reset();
    if (!Gate) return;
    FinishScene();
    DeployGuards();
    Gunshot = UnderAim = false;
    Suspicion = 0;
    RaidOver = Stage(*GetGameInstance<UExpeditionGameInstance>()) == BlackTide::Phase::Extracted;
    RestoreIsland();
    RefreshSea();
    RestoreBoat(Cast<AExpeditionCharacter>(UGameplayStatics::GetPlayerPawn(this,0)));
    RestoreDrops();
    RefreshWork();
    if (BuiltZone!=SeaRoute::Port) RaidOver=true;
    SurveyDelay=0;
    Muster();
    const auto* State=GetGameInstance<UExpeditionGameInstance>();
    const bool Open=State->CompletedObjectives.Contains("BT.Access") || State->CollectedPickups.Contains("BT.Files");
    Gate->SetActorEnableCollision(!Open);
    Gate->SetActorHiddenInGame(Open);
    Exposure = Clock = 0;
    if (auto* P = Cast<AExpeditionCharacter>(UGameplayStatics::GetPlayerPawn(this,0)))
    {
        P->ResetAction();
        P->GetCharacterMovement()->StopMovementImmediately();
    }
}

void AExpeditionGameMode::Notify(const FString& Message)
{
    Notice=Message;
    NoticeUntil=GetWorld()->GetTimeSeconds()+3.f;
}

void AExpeditionGameMode::Checkpoint()
{
    auto* State = GetGameInstance<UExpeditionGameInstance>();
    Feedback = State->SaveCampaign(Cast<AExpeditionCharacter>(UGameplayStatics::GetPlayerPawn(this,0)),1)
        ? TEXT("Checkpoint saved") : TEXT("Checkpoint failed");
}

void AExpeditionGameMode::GatherThreats(float Delta)
{
    // Update perception even when field equipment has input focus.
    UnderAim=false;
    Suspicion=0;
    bool Seen=false;
    auto Observe=[&](const AArchiveGuard* Enemy)
    {
        if (!IsValid(Enemy) || Enemy->IsHidden() || Enemy->Brain.State==RaidCombat::Mode::Down) return;
        UnderAim |= Enemy->Brain.State==RaidCombat::Mode::Aim;
        Suspicion=FMath::Max(Suspicion,Enemy->Senses.Awareness);
        Seen |= Enemy->Senses.Tracking;
    };
    for (const AArchiveGuard* Enemy:Watch) Observe(Enemy);
    if (SeaGuard) Observe(SeaGuard);
    else if (!RaidOver) for (const AArchiveGuard* Enemy : Guards) Observe(Enemy);
    else if (AtFort) Observe(PortOpen ? PrisonGuard.Get() : Lookout.Get());
    Sight.Update(Seen,Delta);
}

void AExpeditionGameMode::Tick(float Delta)
{
    Super::Tick(Delta);
    if (!Gate) return;
    auto* P = Cast<AExpeditionCharacter>(UGameplayStatics::GetPlayerPawn(this,0));
    if (!P) return;
    const float Now=GetWorld()->GetTimeSeconds();
    if (Now>NoticeUntil) Notice.Reset();
    if (Feedback!=LastFeedback) { LastFeedback=Feedback; FeedbackUntil=Now+6.f; }
    else if (Now>FeedbackUntil) { Feedback.Reset(); LastFeedback.Reset(); }
    MixEnvironment(Delta,P->GetActorLocation());
    if (ShotLeft>0) { CityShotTick(Delta); return; }
    if (InScene()) { Direct(Delta); return; }
    Front.Tick(*this,*P,Delta);
    if (!DrivingAid && !InAircraft && Now>=NextRecall)
    {
        NextRecall=Now+.2f;
        if(CheckMemory()) return;
    }
    auto* State = GetGameInstance<UExpeditionGameInstance>();
    if (BuiltZone!=SeaRoute::Port) { SeaTick(Delta,P); return; }
    Survey(Delta,P->GetActorLocation());
    const auto Phase = Stage(*State);
    const FVector Local = P->GetActorLocation()-Landing;
    if (Phase == BlackTide::Phase::Extracted)
    {
        Scanner->SetActorHiddenInGame(true);
        IslandTick(Delta,P);
        GatherThreats(Delta);
        return;
    }
    const bool Jammed=!BlackTide::SensorActive(State->CompletedObjectives.Contains("BT.Bypass"));
    Scanner->SetActorHiddenInGame(Jammed);
    if (Phase == BlackTide::Phase::Escape && !State->CompletedObjectives.Contains("BT.Archive"))
    {
        State->CompletedObjectives.Add("BT.Archive");
        State->DiscoveredLocations.AddUnique("Namarra Archipelago");
        Checkpoint();
        BeginScene(RaidCombat::Scene::Dossier);
        return;
    }
    if (BlackTide::InjuryDue(BlackTide::Next(State->CollectedPickups,State->CompletedObjectives),Local.X))
    {
        State->CompletedObjectives.AddUnique("BT.Concussion");
        P->Health=BlackTide::BlastHealth(P->Health);
        P->Stamina=0;
        Sound("Impact",P->GetActorLocation());
        Checkpoint();
        BeginScene(RaidCombat::Scene::Blast);
        return;
    }
    if (BlackTide::CanExtract(Phase,Local.X,Local.Y,Local.Z))
    {
        State->CompletedObjectives.AddUnique("BT.Extracted");
        Exposure = 0;
        Scanner->SetActorHiddenInGame(true);
        RaidOver = true;
        BeginScene(RaidCombat::Scene::Extraction);
        return;
    }
    const float PreviousHealth = P->Health;
    for (AArchiveGuard* Guard : Guards)
    {
        if (BlackTide::Next(State->CollectedPickups,State->CompletedObjectives)==BlackTide::Task::Kit && Local.X<700)
        {
            Guard->Advance(Delta,P,false,true);
            continue;
        }
        const bool Heard = Gunshot && FVector::Dist2D(P->GetActorLocation(),Guard->GetActorLocation()) < 2600;
        Guard->CheckPost(Guards,Delta);
        Guard->Advance(Delta,P,Heard,false);
    }
    GatherThreats(Delta);
    SquadTick(Delta,P);
    Gunshot = false;
    if (P->Health < PreviousHealth) Feedback = TEXT("Taking fire   /   Break sight");
    Clock += Delta;
    const float Sweep = 1400.f * FMath::Sin(Clock * (Phase == BlackTide::Phase::Escape ? .25f : .18f));
    Scanner->SetActorLocation(Landing+FVector(2200,Sweep,3));
    // The sensor looks down the lane from the archive side. Crates interrupt its sight.
    const bool Seen = !Jammed && BlackTide::InScanner(Local.X,Local.Y,Local.Z,Sweep) &&
        !GetWorld()->LineTraceTestByChannel(Landing+FVector(3160,Sweep,150),P->GetActorLocation(),
            ECC_Visibility,FCollisionQueryParams(NAME_None,false,P));
    Exposure = BlackTide::Exposure(Exposure,Seen,Delta);
    if (Exposure >= 1)
    {
        Exposure = 0;
        P->Wound(25);
        Feedback = TEXT("Detected   /   Take cover");
    }
    if (P->Health <= 0)
    {
        GetGameInstance<UExpeditionGameInstance>()->Records.Recover();
        P->Health = 100;
        P->SetActorLocation(Landing+FVector(Phase == BlackTide::Phase::Escape ? 3900 : 0,0,100));
        SyncWorld();
        Feedback = TEXT("Regrouped");
    }
}
