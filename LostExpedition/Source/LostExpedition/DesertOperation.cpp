#include "WorkRules.h"
#include "ExpeditionGameMode.h"
#include "ExpeditionGameInstance.h"
#include "ExpeditionCharacter.h"
#include "ExpeditionPickup.h"
#include "ExpeditionPlayerController.h"
#include "ArchiveGuard.h"
#include "FieldKit.h"
#include "Namarra.h"
#include "IslandRules.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/PointLight.h"
#include "Components/LightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "InputCoreTypes.h"

void AExpeditionGameMode::BeginDesert()
{
    auto* Ward=Cast<AExpeditionCharacter>(UGameplayStatics::GetPlayerPawn(this,0));
    auto* State=GetGameInstance<UExpeditionGameInstance>();
    if(!Ward || !State->CompletedObjectives.Contains("HC.Exit") || State->CampaignPart()==4) return;
    State->CompletedObjectives.AddUnique("DB.Arrived");
    RefreshSea();
    Ward->SetActorLocationAndRotation(SeaOrigin()+FVector(-6050,-4300,110),FRotator::ZeroRotator);
    Ward->GetController()->SetControlRotation(FRotator(-8,0,0));
    State->OnCampaignChanged.Broadcast();
    Checkpoint();
    BeginScene(RaidCombat::Scene::SaltRoad);
}

void AExpeditionGameMode::SyncDesert()
{
    const auto P=DryLake::Read(GetGameInstance<UExpeditionGameInstance>()->CompletedObjectives);
    DesertBarrier->SetActorHiddenInGame(P.Has(DryLake::Gatehouse));
    DesertBarrier->SetActorEnableCollision(!P.Has(DryLake::Gatehouse));
    SurveyPlane=DryLake::Plane(P.East()?2:P.Trained()?1:0);
    SurveyPlane.Bank=P.Broken()?8:0;
    Cockpit=false;
    PosePlane();
    auto* Step=DesertSites[DryLake::Board].Get();
    Step->SetActorLocation(SeaOrigin()+FVector(SurveyPlane.X*100,-235,36));
    auto* Kit=DesertSites[DryLake::Rig].Get();
    Kit->SetActorLocation(SeaOrigin()+(P.East()?FVector(409500,970,60):FVector(-180,-460,60)));
    for(int i=0;i<DesertSites.Num();++i)
    {
        const bool Hide=(i==DryLake::Board && !P.Ready(i)) || (i==DryLake::Survivor && P.Has(i));
        DesertSites[i]->SetActorHiddenInGame(Hide);
        DesertSites[i]->SetActorEnableCollision(!Hide);
    }
    const FVector Posts[]={{-4200,-4600,95},{-4400,-4700,95},{-4600,-4750,95},{2320,-2960,95},
        {410140,1250,95},{-3450,-3940,95},{-1960,-4850,95},{1300,-3040,95}};
    for(int i=0;i<8;i++)
    {
        FVector At=Posts[i];
        if(i<3 && P.Has(DryLake::Gatehouse)) At=FVector(4650+i*220,-3200,95);
        if(i==4 && P.Has(DryLake::Survivor)) At=FVector(4100,-3000,95);
        Locals[i]->SetActorLocationAndRotation(SeaOrigin()+At,FRotator(0,90,0));
        Locals[i]->SetActorHiddenInGame(i==4 && P.Has(DryLake::Survivor) && P.East());
    }
}

void AExpeditionGameMode::UseDesert(int Index,AExpeditionCharacter* Ward)
{
    auto* State=GetGameInstance<UExpeditionGameInstance>();
    auto& Done=State->CompletedObjectives;
    const auto P=DryLake::Read(Done);
    if(!Ward || BuiltZone!=SeaRoute::Desert || InAircraft || InScene() || !P.Ready(Index) ||
        FVector::Dist(Ward->GetActorLocation(),DesertSites[Index]->GetActorLocation())>350) return;
    auto* PC=CastChecked<AExpeditionPlayerController>(Ward->GetController());
    const auto& S=DryLake::Stops[Index];
    if(Index==DryLake::Board)
    {
        Checkpoint();
        Ward->ResetAction();
        Ward->Viewfinder=false;
        Ward->GetCharacterMovement()->DisableMovement();
        Ward->DisableInput(PC);
        Ward->SetActorHiddenInGame(true);
        Ward->SetActorEnableCollision(false);
        InAircraft=true;
        DesertSites[Index]->SetActorHiddenInGame(true);
        DesertSites[Index]->SetActorEnableCollision(false);
        PosePlane();
        PC->SetViewTarget(ShotCamera);
        return;
    }
    if(Index==DryLake::Rig) Done.Remove(FName("DB.Damage"));
    Done.AddUnique(FName(UTF8_TO_TCHAR(S.Key)));
    const FName File(UTF8_TO_TCHAR(S.Record));
    State->Records.File(File,P.East()?TEXT("East strip"):TEXT("Desert station"));
    if(Index==DryLake::Compare)
    {
        for(FName Id:{FName("Observer statement"),FName("Raw vector")})
        {
            State->Records.Analyzed.AddUnique(Id);
            State->Records.Pins.AddUnique(Id);
        }
        State->Records.Links.Add(TEXT("Observer statement|Raw vector"),2);
    }
    SyncDesert();
    State->OnCampaignChanged.Broadcast();
    if(Index==DryLake::Mentor && Done.Contains("DB.Note6"))
        Notify(TEXT("Sen    You read my log. Keep your eyes on the strip if the tower calls a turn."));
    else if(Index==DryLake::Orders && Done.Contains("DB.Note8"))
        Notify(TEXT("Imani    Your chart checks out. Hold east even if the beacon orders you north."));
    else if(Index==DryLake::Compare && Done.Contains("DB.Note10"))
        Notify(TEXT("Cross    The timing was altered. Refusing the delay was the commander's own decision."));
    else Notify(UTF8_TO_TCHAR(S.Reply));
    Sound(Index==DryLake::Lab?"Pattern":"Receiver",Ward->GetActorLocation());
    Checkpoint();
    if(Index==DryLake::Depart) BeginScene(RaidCombat::Scene::Narrows);
    else PC->ReadFile(File);
}

void AExpeditionGameMode::PosePlane()
{
    const auto& F=SurveyPlane;
    const FRotator Attitude(F.Pitch,F.Heading,F.Bank);
    const FVector At=SeaOrigin()+FVector(F.X*100,F.Y*100,170+F.Z*100);
    Airframe[0]->SetActorLocationAndRotation(At,Attitude);
    Airframe[2]->SetActorRelativeLocation(FVector(InAircraft?-15:-195,0,173));
    Airframe[PanelNeedle]->SetActorRelativeRotation(FRotator(0,0,-60+120*F.Speed/55));
    Airframe[PanelNeedle+1]->SetActorRelativeRotation(FRotator(0,0,-60+120*F.Z/380));
    Airframe[PanelNeedle+2]->SetActorHiddenInGame(!F.Battery || (F.Engine && (!F.Air || F.Speed>=24)));
    Airframe[PanelNeedle+3]->SetActorHiddenInGame(!F.Engine);
    Airframe[PanelNeedle+4]->SetActorHiddenInGame(!F.Engine);
    Airframe[3]->SetActorRelativeRotation(FRotator(-F.Pitch,0,0));
    for(int i=4;i<6;++i) Airframe[i]->SetActorRelativeRotation(FRotator((i==4?1:-1)*F.Bank,0,0));
    Airframe[6]->SetActorRelativeRotation(FRotator(F.Pitch,0,F.Bank));
    Airframe[7]->SetActorRelativeRotation(FRotator(50*F.Throttle,0,0));
    if(!InAircraft) return;
    const FVector Offset=Cockpit?FVector(-24,0,146):FVector(-1570,0,525);
    ShotCamera->SetActorLocationAndRotation(At+Attitude.RotateVector(Offset),Attitude+FRotator(Cockpit?-8:-12,0,0));
    ShotCamera->GetCameraComponent()->SetFieldOfView(Cockpit?86:75);
}

void AExpeditionGameMode::ParkDesert(AExpeditionCharacter* Ward,bool Damage)
{
    auto* State=GetGameInstance<UExpeditionGameInstance>();
    auto& Done=State->CompletedObjectives;
    const int Leg=SurveyPlane.Leg;
    const bool Solo=Leg==0;
    const bool Completed=SurveyPlane.Secured();
    if(!JointSites.IsEmpty()){
        if(Damage) Done.AddUnique("JO.Damage");
        if(Completed) { Done.AddUnique("JO.3"); State->Records.File("Blind Survey",TEXT("Relay crossing")); }
    }
    else if (Damage || Completed) Done.AddUnique(FName(Damage?"DB.Damage":Solo?"DB.Solo":Leg==1?"DB.East":"DB.Home"));
    InAircraft=false;
    if(JointSites.IsEmpty()) SyncDesert(); else SyncJoint();
    auto* PC=CastChecked<AExpeditionPlayerController>(Ward->GetController());
    Ward->SetActorLocation(SeaOrigin()+FVector(SurveyPlane.X*100,-470,110));
    Ward->SetActorHiddenInGame(false);
    Ward->SetActorEnableCollision(true);
    Ward->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    PC->SetControlRotation(FRotator(-9,90,0));
    PC->SetViewTarget(Ward);
    Ward->EnableInput(PC);
    State->OnCampaignChanged.Broadcast();
    Sound(Damage?"Impact":"Receiver",Ward->GetActorLocation());
    if(!JointSites.IsEmpty() && Completed) Notify(TEXT("Sen    Trace secured. Check the mast."));
    else Notify(Damage?TEXT("Sen    Airframe grounded. Service the rig before retrying."):
        !Completed?TEXT("Check flight cancelled"):Solo?TEXT("Sen    Cleared for East. Take the rescue call at the radio."):
        Leg==1?TEXT("Imani    Find the observer by the mast."):TEXT("Cross    Take the tapes to operations."));
    Checkpoint();
}

void AExpeditionGameMode::DesertTick(float Delta,AExpeditionCharacter* Ward)
{
    auto* PC=CastChecked<AExpeditionPlayerController>(Ward->GetController());
    if(!PC->Panel.IsNone()) return;
    StationTime+=Delta;
    if(!JointSites.IsEmpty() && !InAircraft){JointTick(Delta,Ward);return;}
    const double Cycle=StationTime*.32;
    ServiceTruck->SetActorLocationAndRotation(SeaOrigin()+FVector(1250+3650*FMath::Sin(Cycle),-3640,130),
        FRotator(0,FMath::Cos(Cycle)>0?0:180,0));
    for(int i=0;i<Locals.Num();++i)
    {
        Locals[i]->Pose(Delta,i>=6?125:0,false);
        if(i>=6)
        {
            const double T=StationTime*.6+i;
            Locals[i]->SetActorLocationAndRotation(SeaOrigin()+FVector(i==6?-2500:1500,-3570+290*FMath::Sin(T),95),
                FRotator(0,FMath::Cos(T)>0?90:-90,0));
        }
    }
    if(!InAircraft)
    {
        auto* State=GetGameInstance<UExpeditionGameInstance>();
        const auto P=DryLake::Read(State->CompletedObjectives);
        const FVector D=Ward->GetActorLocation()-SeaOrigin();
        if(Ward->Health<=0 || D.Z< -200 || FMath::Abs(D.X-(P.East()?410000:0))>11000 || FMath::Abs(D.Y)>10000 ||
            (!P.Has(DryLake::Gatehouse) && D.X> -3200))
        {
            if(Ward->Health<=0) { Ward->Health=100; State->Records.Recover(); }
            Ward->SetActorLocation(SeaOrigin()+(P.East()?FVector(410000,-480,110):FVector(-4700,-4250,110)));
            Notify(TEXT("Returned to the staffed perimeter"));
        }
        for(int i=0;i<DesertSites.Num();++i)
            if(!DesertSites[i]->IsHidden() && FVector::Dist(Ward->GetActorLocation(),DesertSites[i]->GetActorLocation())<530)
                State->DiscoveredLocations.AddUnique(FName(UTF8_TO_TCHAR(DryLake::Stops[i].Key)));
        return;
    }
    auto& F=SurveyPlane;
    if(PC->WasInputKeyJustPressed(EKeys::C)) Cockpit=!Cockpit;
    if(PC->WasInputKeyJustPressed(EKeys::B) && !F.Engine) F.Battery=!F.Battery;
    if(PC->WasInputKeyJustPressed(EKeys::G)) { F.StartStop(); Sound("Receiver",Airframe[0]->GetActorLocation()); }
    if(PC->WasInputKeyJustPressed(EKeys::BackSpace)) { ParkDesert(Ward,F.Air||F.Speed>1); return; }
    auto Down=[PC](FKey Key)->double{return PC->IsInputKeyDown(Key)?1.:0.;};
    const DryLake::Controls Input{Down(EKeys::W)-Down(EKeys::S),Down(EKeys::D)-Down(EKeys::A),
        Down(EKeys::Up)-Down(EKeys::Down),PC->IsInputKeyDown(EKeys::SpaceBar)};
    for(double Remaining=FMath::Min(Delta,.25f);Remaining>0;)
    {
        const double Dt=FMath::Min(Remaining,.016);
        const auto Outcome=F.Step(Dt,Input);
        if(Outcome!=DryLake::Result::Flying)
        {
            ParkDesert(Ward,Outcome==DryLake::Result::Damaged);
            return;
        }
        Remaining-=Dt;
    }
    if(F.Engine && F.Air && !F.Passed && JointSites.IsEmpty() && F.Leg>0 &&
        F.Along()>F.Marker()-45 && F.Along()<F.Marker()+45 &&
        ExpeditionWork::SurveyGate(F.Along()-F.Marker(),F.Y,F.Z,F.Leg==1 && WorkComplete(4021),
            F.Leg==1 && WorkComplete(4022),F.Leg==2 && WorkComplete(4027)))F.Passed=true;
    if(F.Engine && F.Air && !F.Passed && F.Along()>F.Marker()+45)
    {
        ParkDesert(Ward,true);
        Notify(TEXT("Missed relay. Inspect the aircraft before another attempt."));
        return;
    }
    if(F.Engine) Airframe[1]->AddActorLocalRotation(FRotator(0,0,Delta*(550+F.Throttle*1650)));
    PosePlane();
}

FString AExpeditionGameMode::Instruments() const
{
    const auto& F=SurveyPlane;
    const TCHAR* Cue=!F.Battery?TEXT("B  Battery"):!F.Engine?TEXT("G  Start engine"):!F.Taxied?TEXT("W  Taxi straight past amber posts"):
        F.Landed?(F.Speed>.5?TEXT("SPACE  Brake to a stop"):TEXT("G  Shut down")):
        !F.Air?TEXT("W  Accelerate to 30 m/s then hold Up"):
        !F.Passed?TEXT("Cross beacon at 20-160 m. Aim for 35 m then level off"):
        F.Threshold()-F.Along()>300?TEXT("Level off near 35 m. Hold 40 m/s until 300 m to threshold"):
        F.Speed>29?TEXT("Reduce power to 47 percent for descent"):
        F.Speed<23?TEXT("LOW SPEED   Add power now"):
        F.CrossedThreshold()?TEXT("Wings level. Touch down at 25-27 m/s"):TEXT("Hold 26 m/s. Keep above the ground to threshold");
    return FString::Printf(TEXT("%s     %.0f%% power    %.1f m/s    %.0f m AGL    %.0f deg    offset %.0f m    %s %.0f m    /    %s"),
        F.Leg==2?TEXT("WEST"):TEXT("EAST"),F.Throttle*100,F.Speed,F.Z,F.Heading,F.Y,
        F.Passed?TEXT("Threshold"):TEXT("Beacon"),(F.Passed?F.Threshold():F.Marker())-F.Along(),Cue);
}

void AExpeditionGameMode::DesertShot(float T)
{
    const bool Opening=Sequence==RaidCombat::Scene::SaltRoad;
    const auto& K=GetGameInstance<UExpeditionGameInstance>()->CompletedObjectives;
    const FVector Eye=Opening?(T<10?FVector(21000-T*1600,9500,6900-T*340):FVector(-6990+T*50,-2400,630)):
        T<12?FVector(5500,-3950+T*30,230):FVector(5500+120*T,1200,1300);
    const FVector Aim=Opening?(T<10?FVector(0,-3100,200):FVector(-3800,-4300,136)):
        T<12?FVector(4900,-3200,142):FVector(34000,0,90);
    ShotCamera->SetActorLocationAndRotation(SeaOrigin()+Eye,(Aim-Eye).Rotation());
    ShotCamera->GetCameraComponent()->SetFieldOfView(64);
    if(Opening) Subtitle=T<5?(K.Contains("HC.Rescue")?TEXT("Imani    The crew we guided out put us on the night freight."):
        TEXT("Rook    The archive we saved had a freight timetable. Three nights in an empty tank car.")):
        T<10?TEXT("Cross    No cover past the lake. The repair shift can get us through security."):
        T<15?TEXT("Imani    The desert office kept the original orders. Why send them to an airfield?"):
        TEXT("Ward    Find out what the pilots hear before they take off.");
    else Subtitle=T<5?TEXT("Cross    Our two squadrons expect a strike at North Narrows. Their wing is escorting a relief convoy."):
        T<10?TEXT("Imani    At first light both will reach the crossing. The same correction put them there."):
        T<15?TEXT("Rook    We can show where the warnings changed. We still don't know who wanted the meeting."):
        TEXT("Ward    I saw the circuit and carried both tapes. Get me to the joint liaison team before they launch.");
}
