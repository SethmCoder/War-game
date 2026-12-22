#include "ExpeditionGameMode.h"
#include "FieldKit.h"
#include "NamarraFinish.h"
#include "ExpeditionCharacter.h"
#include "ExpeditionGameInstance.h"
#include "ExpeditionPickup.h"
#include "ArchiveGuard.h"
#include "IslandRules.h"
#include "KestrelRules.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace
{
    Kestrel::Progress ReadPort(const UExpeditionGameInstance& State)
    {
        Kestrel::Progress Progress;
        for (int i=0;i<Kestrel::Count;++i)
            if (State.CollectedPickups.Contains(FName(UTF8_TO_TCHAR(Kestrel::Places[i].Id))))
                Progress.Bits |= 1u<<i;
        Progress.Override=State.CompletedObjectives.Contains("PK.Override");
        Progress.WatchClear=State.CompletedObjectives.Contains("PK.Watch");
        return Progress;
    }
    bool Person(int Index)
    {
        return Index==Kestrel::Imani || Index==Kestrel::Courier || Index==Kestrel::Prison ||
            Index==Kestrel::Repair || Index==Kestrel::Report;
    }
}

void AExpeditionGameMode::BuildPort()
{
    auto* World = GetWorld();
    const FVector Base = Landing+FVector(Island::Fort,0,0);
    const FLinearColor Lime(.61,.55,.39), Tin(.14,.23,.23), Clay(.44,.15,.07),
        Plank(.29,.17,.09), Signal(.96,.56,.12), White(.78,.79,.69);
    auto Paint = [](UStaticMeshComponent* Mesh,FLinearColor Color)
    {
        if (auto* Mat=Mesh->CreateDynamicMaterialInstance(0)) Mat->SetVectorParameterValue("Color",Color);
    };
    auto Box = [&](FVector P,FVector Size,FLinearColor Color,bool Solid=true)
    {
        auto* A = World->SpawnActor<AStaticMeshActor>();
        auto* Mesh = A->GetStaticMeshComponent();
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetStaticMesh(Block);
        Mesh->SetCollisionProfileName(Solid ? TEXT("BlockAllDynamic") : TEXT("NoCollision"));
        A->SetActorLocation(Base+P);
        A->SetActorScale3D(Size/100.);
        Paint(Mesh,Color);
        return A;
    };
    auto* Street = Box({10300,0,-55},{7800,4800,110},Lime);
    Surface(Street->GetStaticMeshComponent(),{7800,4800,110},false);
    NamarraFinish::Apply(Street,TEXT("gravel_embedded_concrete"),360);
    // The rear market arcade connects to the lane behind the clinic.
    auto Timber=[&](FVector P,FVector Size,const TCHAR* Finish)
    {
        NamarraFinish::Apply(Box(P,Size,Plank),Finish,185);
    };
    Timber({7440,-1720,3},{1600,870,6},TEXT("weathered_planks"));
    for(double X:{6710.,7450.,8180.})
    {
        for(double Y:{-2110.,-1320.})
            Timber({X,Y,164},{26,26,320},TEXT("distressed_painted_planks"));
        Timber({X,-1715,316},{36,855,23},TEXT("blue_painted_planks"));
    }
    Timber({7440,-1720,342},{1680,935,30},TEXT("worn_corrugated_iron"));
    for(double X:{7070.,7810.})
    {
        Timber({X,-2040,55},{280,105,98},TEXT("blue_painted_planks"));
        Timber({X,-2040,111},{290,116,14},TEXT("weathered_brown_planks"));
    }
    Box({10300,-2350,190},{7800,100,400},Tin);
    Box({14150,0,190},{100,4800,400},Tin);
    Box({10300,2380,47},{7800,40,94},Plank);
    auto* Boundary = Box({10300,2380,260},{7800,40,400},Tin);
    Boundary->SetActorHiddenInGame(true);
    Box({10200,6000,-80},{15200,7300,46},FLinearColor(.03,.18,.21),false);
    Timber({10340,1900,6},{720,930,12},TEXT("weathered_planks"));
    for (double X : {9970.,10710.})
        for (double Y : {1500.,1920.,2290.}) FieldKit::Attach(Box({X,Y,54},{36,36,108},Tin)->GetStaticMeshComponent(),"PierBollard");
    // Open storefronts face the promenade. Only the resistance room is locked.
    auto Room = [&](double X,double Y,FLinearColor Walls)
    {
        const double Front = Y>0 ? -1 : 1;
        // Preserve the existing room openings, roof trim and locked-door actors.
        auto Wall=[&](FVector At,FVector Size)
        {
            auto* Panel=Box(At,Size,Walls);
            if (Walls==White || Walls==Lime) Surface(Panel->GetStaticMeshComponent(),Size,false);
            NamarraFinish::Apply(Panel,Walls==White?TEXT("white_plaster_02"):
                Walls==Lime?TEXT("blue_plaster_weathered"):Walls==Tin?TEXT("plastered_wall_03"):TEXT("painted_plaster_wall"));
        };
        Wall({X,Y-Front*400,176},{968,36,352});
        for (double Side : {-1.,1.})
        {
            Wall({X+Side*466,Y,176},{36,800,352});
            Wall({X+Side*318,Y+Front*400,176},{330,36,352});
        }
        NamarraFinish::Apply(Box({X,Y,364},{1040,950,32},Tin),TEXT("grey_roof_tiles"));
        Box({X,Y+Front*485,290},{1050,218,18},Clay);
    };
    Room(8890,-1130,White);
    Room(9360,1020,Lime);
    Room(13440,-940,Tin);
    Room(13020,1050,Clay);
    auto* SafeDoorProxy=Box({9360,620,173},{308,36,346},Plank);
    SafeDoor=SafeDoorProxy;
    FieldKit::Attach(SafeDoorProxy->GetStaticMeshComponent(),"SafehouseDoor");
    auto* PrisonDoorProxy=Box({13440,-540,173},{308,36,346},Plank);
    PrisonDoor=PrisonDoorProxy;
    FieldKit::Attach(PrisonDoorProxy->GetStaticMeshComponent(),"DetentionDoor");
    ClinicSign=Box({9210,-700,215},{140,16,140},FLinearColor(.13,.55,.23),false);
    Box({8620,-703,208},{120,15,32},Clay,false);
    Box({8620,-703,208},{32,15,120},Clay,false);
    for (int i=0;i<3;++i)
    {
        const double X=6890.+i*477;
        FieldKit::Attach(Box({X,-710,53},{400,160,106},Plank)->GetStaticMeshComponent(),"MarketCounter");
        FieldKit::Attach(Box({X,-710,293},{440,310,18},i==1 ? Clay : Lime)->GetStaticMeshComponent(),"CanvasAwning");
        for (double Side : {-185.,185.}) Box({X+Side,-745,150},{14,14,300},Tin);
    }
    for (int i=0;i<4;++i)
        FieldKit::Attach(Box({10060.+i*450,-1070,110},{307,362,220},i%2 ? Plank : Tin)->GetStaticMeshComponent(),
            i%2 ? FName("BondedFreight") : FName("SteelFreight"));
    Box({11910,0,89},{420,315,178},Tin);
    Box({12450,-1350,89},{276,475,178},Clay);
    PrisonGuard=World->SpawnActor<AArchiveGuard>();
    for (int i=0;i<Kestrel::Count;++i)
    {
        const auto& Site=Kestrel::Places[i];
        const FVector Spot=Base+FVector(Site.X,Site.Y,0);
        const bool Human=Person(i);
        if (!Human) Box({double(Site.X),double(Site.Y),48},{118,104,96},Plank);
        const FTransform Pose(FRotator::ZeroRotator,Spot+FVector(0,0,Human ? 98 : 115),
            Human ? FVector(.62,.62,1.65) : FVector(.57,.61,.38));
        auto* Point=World->SpawnActorDeferred<AExpeditionPickup>(AExpeditionPickup::StaticClass(),
            Pose,nullptr,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
        Point->PersistentId=FName(UTF8_TO_TCHAR(Site.Id));
        Point->ItemId=FName(UTF8_TO_TCHAR(Site.Prompt));
        Point->Mesh->SetStaticMesh(Block);
        if (Human) Point->Mesh->SetVisibility(false);
        else Paint(Point->Mesh,Signal);
        Point->FinishSpawning(Pose);
        Contacts.Add(Point);
        AArchiveGuard* Local=nullptr;
        if (Human)
        {
            Local=World->SpawnActor<AArchiveGuard>();
            Local->Deploy(NAME_None,Spot+FVector(0,0,90),0,1,false);
            Local->SetActorRotation(FRotator(0,Site.Y>0 ? -90 : 90,0));
            Local->SetCivilian(i==Kestrel::Imani ? Clay : i==Kestrel::Courier ? Lime : Tin);
        }
        Residents.Add(Local);
    }
}

void AExpeditionGameMode::SyncPort()
{
    const auto& State=*GetGameInstance<UExpeditionGameInstance>();
    const auto Path=ReadPort(State);
    PortOpen=State.CompletedObjectives.Contains("FA.Return");
    PortChoice=PortOpen && Path.Choose();
    auto Door=[](AActor* A,bool Open)
    {
        A->SetActorHiddenInGame(Open);
        A->SetActorEnableCollision(!Open);
    };
    Door(PortGate,PortOpen);
    Door(SafeDoor,Path.Has(Kestrel::Clinic) && Path.Has(Kestrel::Courier));
    Door(PrisonDoor,Path.Access());
    ClinicSign->SetActorHiddenInGame(!Path.Has(Kestrel::Clinic));
    for (int i=0;i<Kestrel::Count;++i)
    {
        const bool Enabled=PortOpen && Path.Open(Kestrel::Stop(i));
        Contacts[i]->SetCollected(!Enabled);
        if (Residents[i]) Residents[i]->SetActorHiddenInGame(!Enabled && i!=Kestrel::Imani &&
            !(i==Kestrel::Report && Path.Has(Kestrel::Report)));
    }
}

FString AExpeditionGameMode::PortTask(FVector& Goal) const
{
    const auto Path=ReadPort(*GetGameInstance<UExpeditionGameInstance>());
    const auto Next=Path.Next();
    if (Next==Kestrel::Count) return TEXT("Manifest decoded   /   Glass Facility located");
    const auto& Place=Kestrel::Places[Next];
    Goal=RegionOrigin()+FVector(Place.X,Place.Y,105);
    return Path.Has(Kestrel::Prison) ? TEXT("Establish who copied the coordinates") :
        TEXT("Identify the source of the altered freight records");
}

bool AExpeditionGameMode::UsePort(AExpeditionPickup* Point,AExpeditionCharacter* Hale)
{
    auto* State=GetGameInstance<UExpeditionGameInstance>();
    const int Index=Contacts.IndexOfByKey(Point);
    if (!PortOpen || Index==INDEX_NONE || !ReadPort(*State).Open(Kestrel::Stop(Index))) return false;
    if (Index==Kestrel::Clinic && !Hale->Inventory.Contains("Clinic shipment")) return false;
    State->CollectedPickups.AddUnique(Point->PersistentId);
    KnownItems=State->CollectedPickups.Num();
    switch (Index)
    {
        case Kestrel::Imani: State->DiscoveredLocations.AddUnique("Harbor market"); break;
        case Kestrel::Cargo: Hale->AddItem("Clinic shipment"); break;
        case Kestrel::Clinic:
            Hale->Inventory.Remove("Clinic shipment");
            Hale->AddItem("Field dressing",State->CollectedPickups.Contains("PK.Courier") ? 1 : 3);
            Hale->RestoreHealth(25);
            break;
        case Kestrel::Courier:
            Hale->AddItem("Courier route card");
            if (!State->CollectedPickups.Contains("PK.Clinic"))
            {
                State->CompletedObjectives.AddUnique("PK.EarlyWarning");
                PrisonGuard->DelayAttack(1.45f);
            }
            break;
        case Kestrel::Safehouse: State->DiscoveredLocations.AddUnique("Kestrel safe room"); break;
        case Kestrel::Prison: State->CompletedObjectives.AddUnique("PK.Rescued"); break;
        case Kestrel::Repair: State->CompletedObjectives.AddUnique("FA.ReceiverUpgrade"); break;
        case Kestrel::Ledger: Hale->AddItem("Transit ledger"); break;
        case Kestrel::Report:
            State->DiscoveredLocations.AddUnique("Glass Facility");
            RefreshSea();
            break;
    }
    SyncPort();
    Checkpoint();
    Feedback=FString(UTF8_TO_TCHAR(Kestrel::Places[Index].Line))+TEXT("    /    ")+Feedback;
    return true;
}

void AExpeditionGameMode::PortTick(float Delta,AExpeditionCharacter* Hale)
{
    const FVector Here=Hale->GetActorLocation();
    for (AArchiveGuard* NPC : Residents)
        if (NPC && !NPC->IsHidden() && FVector::Dist2D(Here,NPC->GetActorLocation())<480)
            NPC->SetActorRotation((Here-NPC->GetActorLocation()).GetSafeNormal2D().Rotation());
    if (FVector::Dist2D(Here,PrisonGuard->GetActorLocation())<1800 || PrisonGuard->Brain.State!=RaidCombat::Mode::Patrol)
        PrisonGuard->AdvanceBlade(Delta,Hale);
    if(PortOpen && PrisonDoor && !PrisonDoor->IsHidden() &&
       ReadPort(*GetGameInstance<UExpeditionGameInstance>()).Access()) SyncPort();
    if (Hale->Health<=0)
    {
        GetGameInstance<UExpeditionGameInstance>()->Records.Recover();
        Hale->Health=100;
        Hale->ResetAction();
        Hale->GetCharacterMovement()->StopMovementImmediately();
        Hale->SetActorLocation(RegionOrigin()+FVector(0,0,108));
        RestoreIsland();
        Feedback=TEXT("Regrouped at Fort Ardent");
    }
}
