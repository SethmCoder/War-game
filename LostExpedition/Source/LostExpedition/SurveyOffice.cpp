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

namespace
{
    const FVector Office(15000,0,0);
}
void AExpeditionGameMode::BuildStaging()
{
    using namespace Namarra;
    const FVector Base=Landing+Office;
    auto Box=[&](FVector P,FVector Size,FName Model=NAME_None)
    {
        auto* A=GetWorld()->SpawnActor<AStaticMeshActor>();
        auto* Mesh=A->GetStaticMeshComponent();
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetStaticMesh(Block);
        Mesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
        A->SetActorLocation(Base+P);
        A->SetActorScale3D(Size/100.);
        if (Model.IsNone()) Surface(Mesh,Size,false);
        else FieldKit::Attach(Mesh,Model);
        return A;
    };
    Box({0,0,-25},{4050,2440,50});
    Box({0,0,390},{4050,2440,25});
    const char* Rooms[]={"Operations","Personnel","Signals","Equipment","Records","Medical","Planning","Quarters"};
    const char* Props[]={"BriefingBoard","Locker","SwitchRack","StoresChest","StoresRack","BarracksCot","FieldDesk","BarracksCot"};
    for (int Side:{-1,1})
    {
        Box({0,Side*1200.,190},{4050,40,380});
        Box({Side*2000.,0,190},{40,2400,380});
        for (int j=0;j<4;++j)
        {
            const int Room=j+(Side>0?4:0);
            double X=-1500+j*1000;
            if (j) Box({X-500,Side*750.,190},{24,900,380});
            for (int Edge:{-1,1}) Box({X+Edge*320,Side*300.,190},{360,24,380});
            auto* Beam=Box({X,Side*300.,325},{300,25,105});
            auto* Sign=NewObject<UTextRenderComponent>(Beam);
            Beam->AddInstanceComponent(Sign);
            Sign->SetMobility(EComponentMobility::Movable);
            Sign->SetText(FText::FromString(UTF8_TO_TCHAR(Rooms[Room])));
            Sign->SetHorizontalAlignment(EHTA_Center);
            Sign->SetWorldSize(33);
            Sign->RegisterComponent();
            Sign->SetWorldLocationAndRotation(Base+FVector(X,Side*282.,337),FRotator(0,-Side*90,0));
            auto* Lamp=GetWorld()->SpawnActor<APointLight>(Base+FVector(X,Side*570.,325),FRotator::ZeroRotator);
            Lamp->GetLightComponent()->SetMobility(EComponentMobility::Movable);
            Lamp->GetLightComponent()->SetIntensity(4400);
            const double Height=Room==2?330:Room==5||Room==7?66:185;
            Box({X+320,Side*560.,Height*.5},{222,145,Height},FName(UTF8_TO_TCHAR(Props[Room])));
        }
    }
    for (int i=0;i<Total;++i)
    {
        const auto& S=Sites[i];
        const FVector Origin=i==Canopy ? Landing+FVector(Island::Fort,0,0) :
            i>=Scout && i<=Report ? Landing+FVector(Island::Shore,0,0) : Base;
        const bool Tall=i==Voss || i==Depart || i==Leave || i==Canopy || i==Report;
        const FVector At=Origin+FVector(S.X,S.Y,Tall?68:108);
        if (!Tall)
        {
            auto* Table=Box(At-Base-FVector(0,0,64),{92,81,88});
            if (i>=Binder) OfficeCast.Add(Table);
        }
        FTransform Pose(FRotator::ZeroRotator,At,Tall ? FVector(.74,.84,1.36) : FVector(.5,.56,.4));
        auto* A=GetWorld()->SpawnActorDeferred<AExpeditionPickup>(AExpeditionPickup::StaticClass(),Pose);
        A->PersistentId=FName(UTF8_TO_TCHAR(S.Key));
        A->ItemId=FName(UTF8_TO_TCHAR(S.Label));
        A->Mesh->SetStaticMesh(Block);
        A->Mesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
        A->FinishSpawning(Pose);
        FieldKit::Attach(A->Mesh,FName(UTF8_TO_TCHAR(S.Model)));
        SurveyProps.Add(A);
    }
    // Only the return visit shows abandoned material in the common passage.
    for (int j=0;j<4;++j)
    {
        auto* Discard=Box({-1140.+j*710,204,21},{58,46,42},j==1 ? FName("Receiver") : FName("ColdChain"));
        Discard->SetActorRotation(FRotator(0,32*j,0));
        OfficeCast.Add(Discard);
    }
    for (int i=0;i<3;++i)
    {
        auto* Person=GetWorld()->SpawnActor<AArchiveGuard>();
        Person->Deploy(NAME_None,Base+(i==0 ? FVector(330,900,90) : i==1 ? FVector(335,-930,90) : FVector(-740,-665,90)),0,1,false);
        Person->SetActorEnableCollision(false);
        Person->SetActorRotation(FRotator(0,i==0?-62:58,0));
        OfficeCast.Add(Person);
    }
}

void AExpeditionGameMode::SyncStaging()
{
    using namespace Namarra;
    const auto& Done=GetGameInstance<UExpeditionGameInstance>()->CompletedObjectives;
    const bool Search=Done.Contains("NE.Search");
    for (AActor* A:OfficeCast)
    {
        const bool Actor=A->IsA<AArchiveGuard>();
        A->SetActorHiddenInGame(Actor ? !Done.Contains("NE.Preparing") : !Search);
        A->SetActorEnableCollision(!Actor && Search);
    }
    for (int i=0;i<SurveyProps.Num();++i)
    {
        const bool Show=i<=Depart ? Done.Contains("NE.Preparing") :
            i<=Report ? Done.Contains("WR.Landed") && !AtFort :
            i==Canopy ? Done.Contains("FA.Offline") && !Done.Contains("FA.Return") : Search;
        SurveyProps[i]->SetActorHiddenInGame(!Show);
        SurveyProps[i]->SetActorEnableCollision(Show);
    }
}

void AExpeditionGameMode::EnterStaging(bool Search)
{
    auto* Ward=CastChecked<AExpeditionCharacter>(UGameplayStatics::GetPlayerPawn(this,0));
    auto& Done=GetGameInstance<UExpeditionGameInstance>()->CompletedObjectives;
    Done.AddUnique(Search ? FName("NE.Search") : FName("NE.Preparing"));
    Ward->GetCharacterMovement()->StopMovementImmediately();
    Ward->SetActorLocation(Landing+Office+FVector(-1760,0,102));
    Ward->GetController()->SetControlRotation(FRotator(-8,0,0));
    RestoreIsland();
    Muster();
    Checkpoint();
    if (!Search) BeginScene(RaidCombat::Scene::Selection);
    else Notify(TEXT("Find Out What Happened   /   The evacuation left the duty files behind."));
}

FString AExpeditionGameMode::SurveyOrder() const
{
    using namespace Namarra;
    const auto& Done=GetGameInstance<UExpeditionGameInstance>()->CompletedObjectives;
    if (Done.Contains("NE.Search"))
    {
        return Next(Done)==Leave ? TEXT("Preserve the recovered records and withdraw") :
            TEXT("Reconstruct the revised bearing and identify who received it");
    }
    if (Done.Contains("NE.Preparing") || !AtFort)
    {
        const int Step=Next(Done);
        if(Step>=Scout && Step<Report)return TEXT("Investigate the watch, buried equipment and radio traffic");
        if(Done.Contains("NE.Preparing") && Step<Depart)return TEXT("Account for the survey party and establish its orders");
        return Step==Total ? TEXT("Inspect the marked rock before withdrawal") : FString(UTF8_TO_TCHAR(Sites[Step].Label));
    }
    if (Done.Contains("FA.Offline") && !Done.Contains("NE.Leave"))
        return TEXT("Canopy Array   /   Follow the staging route from the east console");
    return {};
}

void AExpeditionGameMode::UseSurvey(int Index,AExpeditionCharacter* Ward)
{
    using namespace Namarra;
    auto* State=GetGameInstance<UExpeditionGameInstance>();
    auto& Done=State->CompletedObjectives;
    if (!Allowed(Index,Done)) return;
    const auto& Site=Sites[Index];
    Done.AddUnique(FName(UTF8_TO_TCHAR(Site.Key)));
    if (Index==Depart)
    {
        Done.Remove("NE.Preparing");
        State->DiscoveredLocations.AddUnique("Namarra landing");
        Arrive(false);
        BeginScene(RaidCombat::Scene::Sailing);
        return;
    }
    if (Index==Canopy) { EnterStaging(true); return; }
    if (Index==Leave)
    {
        Done.Remove("NE.Search");
        Ward->SetActorLocation(Landing+FVector(Island::Fort,0,108));
        SyncStaging();
    }
    if (Index>=Binder && Index<Leave)
    {
        const FName Document(UTF8_TO_TCHAR(Site.Label));
        Ward->AddItem(Document);
        if (Index==Recording) Sound("Pattern",Ward->GetActorLocation());
        Checkpoint();
        if (auto* PC=Cast<AExpeditionPlayerController>(Ward->GetController())) PC->ReadFile(Document);
        return;
    }
    if (Index==Scout) State->DiscoveredLocations.AddUnique("Directorate watch lane");
    if (Index==Listen) State->DiscoveredLocations.AddUnique("East cut");
    if (Index==Kit) Ward->AddItem("Field dressing");
    if (Index==Report)
    {
        Team[14]->SetActorLocation(RegionOrigin()+FVector(2880,1280,90));
        Team[14]->SetActorHiddenInGame(true);
    }
    if (Index==Listen || Index==Voss || Index==Report) Sound("Receiver",Ward->GetActorLocation());
    Checkpoint();
    Feedback=UTF8_TO_TCHAR(Site.Line);
}

void AExpeditionGameMode::SurveyParty(float Delta,AExpeditionCharacter* Ward)
{
    const FVector Base=RegionOrigin();
    const FVector Local=Ward->GetActorLocation()-Base;
    const double Lead=FMath::Clamp(Local.X,0.,2500.);
    auto& History=GetGameInstance<UExpeditionGameInstance>()->CompletedObjectives;
    auto Say=[&](FName Key,const TCHAR* Words)
    {
        if (History.Contains(Key)) return;
        History.Add(Key);
        Notify(Words);
    };
    if (Lead>220 && Lead<480) Say("NE.Check",TEXT("Silva    Ortiz, count them past me. Serrano wants a second check."));
    if (Lead>820 && Lead<1130) Say("NE.Cross",TEXT("Patel    Hold on the bank. Seo, your chart puts a bridge here."));
    if (Lead>1500 && Lead<1800) Say("NE.Vent",TEXT("Chen    Clean sample first, Pavel. That vent will ruin the control."));
    const auto& Done=GetGameInstance<UExpeditionGameInstance>()->CompletedObjectives;
    // Show a sentry crossing the far ridge before contact. His movement reverses
    // once the route is relayed. Preserve the original ambush spawn at the cut.
    if (!Done.Contains("NE.Report"))
    {
        auto* Sentry=Team[14].Get();
        Sentry->SetActorHiddenInGame(false);
        const double T=GetWorld()->GetTimeSeconds()*.55;
        const double Sign=Done.Contains("NE.Listen") ? -1. : 1.;
        Sentry->SetActorLocationAndRotation(Base+FVector(2720+Sign*420*FMath::Sin(T),1230,90),
            FRotator(0,Sign*FMath::Cos(T)>0 ? 0 : 180,0));
        Sentry->Pose(Delta,185,false);
    }
    for (int i=0;i<13;++i)
    {
        auto* Person=Team[i].Get();
        const FVector Goal=Base+FVector(FMath::Max(90.,Lead+320.-(i/2)*155.),i%2 ? 225 : -190,90);
        const FVector Step=(Goal-Person->GetActorLocation()).GetClampedToMaxSize(Delta*330);
        if (Step.Size2D()>1) Person->SetActorRotation(Step.Rotation());
        Person->AddActorWorldOffset(Step);
        Person->Pose(Delta,Step.Size2D()/FMath::Max(.001f,Delta),false);
    }
}
