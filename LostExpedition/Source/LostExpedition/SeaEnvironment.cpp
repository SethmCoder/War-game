#include "ExpeditionGameMode.h"
#include "FieldKit.h"
#include "NamarraFinish.h"
#include "Components/PointLightComponent.h"
#include "ExpeditionGameInstance.h"
#include "SeaStation.h"
#include "CityLayout.h"
#include "ArchiveGuard.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Materials/MaterialInstanceDynamic.h"

// One set of batches for the current stop. Only the changing fixtures need actors.
void AExpeditionGameMode::BuildSea(SeaRoute::Area Zone)
{
    auto* World=GetWorld();
    const FVector Base=SeaOrigin();
    const bool Cargo=Zone==SeaRoute::AegisDock;
    auto V=[](SeaRoute::Vec P){return FVector(P.X,P.Y,P.Z);};
    const FLinearColor Navy(.035,.075,.105),Steel(.17,.25,.28),White(.68,.74,.71),
        Orange(.98,.43,.045),Water(.014,.105,.145),Glass(.046,.26,.32),Red(.48,.09,.04);
    auto Setup=[&](UStaticMeshComponent* Mesh,FLinearColor Paint,bool Solid)
    {
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetStaticMesh(Block);
        Mesh->SetCollisionProfileName(Solid ? TEXT("BlockAllDynamic") : TEXT("NoCollision"));
        if (auto* Mat=Mesh->CreateDynamicMaterialInstance(0)) Mat->SetVectorParameterValue("Color",Paint);
    };
    auto Fixture=[&](FVector At,FVector Size,FLinearColor Paint,SeaRoute::Point Key=SeaRoute::Count)
    {
        AStaticMeshActor* A=Key==SeaRoute::Count ? World->SpawnActor<AStaticMeshActor>() : World->SpawnActor<ASeaStation>();
        Setup(A->GetStaticMeshComponent(),Paint,true);
        A->SetActorLocation(Base+At);
        A->SetActorScale3D(Size/100.);
        if (auto* Station=Cast<ASeaStation>(A))
        {
            Station->Station=Key;
            static const FName Models[]={"Helm","Register","Helm","Register","Helm","BriefingBoard",
                "Security","Register","Freight","Register","Helm","Dispatch","StoresChest","SwitchRack","Security"};
            static_assert(UE_ARRAY_COUNT(Models)==SeaRoute::Count);
            FieldKit::Attach(A->GetStaticMeshComponent(),Models[Key]);
            Stations.Add(Station);
        }
        SeaActors.Add(A);
        return A;
    };
    for (int i=0;i<SeaRoute::Count;++i)
    {
        const auto& S=SeaRoute::Sites[i];
        if (S.Zone!=Zone) continue;
        Fixture({double(S.X),double(S.Y),86},V(SeaRoute::StationSize),Orange,SeaRoute::Point(i));
    }
    if (Zone==SeaRoute::Port) return;
    auto* BatchOwner=World->SpawnActor<AActor>();
    SeaActors.Add(BatchOwner);
    TMap<FColor,UInstancedStaticMeshComponent*> Batches,Hull,Platforms;
    bool OnPlatform=false;
    auto Box=[&](FVector At,FVector Size,FLinearColor Paint,bool Solid=true)
    {
        FColor Key=Paint.ToFColor(false);
        Key.A=Solid ? 255 : 0;
        const bool OnVessel=Cargo && !OnPlatform && At.X<805 && Paint!=Water;
        auto& Group=OnVessel ? Hull : OnPlatform ? Platforms : Batches;
        auto*& Batch=Group.FindOrAdd(Key);
        if (!Batch)
        {
            Batch=NewObject<UInstancedStaticMeshComponent>(BatchOwner);
            Setup(Batch,Paint,Solid);
            BatchOwner->AddInstanceComponent(Batch);
            Batch->RegisterComponent();
            if (OnVessel) HullParts.Add(Batch);
            if (OnPlatform) CityParts.Add(Batch);
        }
        Batch->AddInstance(FTransform(FRotator::ZeroRotator,Base+At,Size/100.),true);
    };
    const FLinearColor Paints[]={Navy,Steel,White,Orange,Water,Glass,Red};
    // Keep bridge segments instanced. Separate batches by dimensions so that a
    // vertical panel and a floor never share incompatible UV repeat parameters.
    TMap<FString,UInstancedStaticMeshComponent*> SurfacesBySize;
    auto Clad=[&](SeaRoute::Vec P,SeaRoute::Vec Size,SeaRoute::Finish Finish,bool Solid)
    {
        if (Finish<SeaRoute::WalkTile) return false;
        static const TCHAR* Keys[]={
            TEXT("anti_skid_tiles"), // WalkTile
            TEXT("asphalt_floor"), // FlightAsphalt
            TEXT("brushed_concrete"), // Concourse
            TEXT("concrete_block_wall_02"), // Blockwork
            TEXT("concrete_floor_damaged_01"), // PumpDeck
            TEXT("concrete_floor_worn_02"), // BarracksDeck
            TEXT("concrete_slab_wall_02"), // SlabPanel
            TEXT("corrugated_iron_03"), // ShedRoof
            TEXT("defense_wall"), // BlastWall
            TEXT("exterior_wall_cladding"), // Cladding
            TEXT("factory_wall"), // PressWall
            TEXT("garage_floor"), // FreightFloor
            TEXT("grooved_concrete_driveway"), // CargoRamp
            TEXT("long_white_tiles"), // LabGlaze
            TEXT("painted_concrete_02"), // NavyPier
            TEXT("painted_metal_shutter"), // ServiceShutter
            TEXT("precast_concrete_wall"), // Precast
            TEXT("ribbed_concrete_wall"), // RibbedTower
            TEXT("rusty_metal_sheet"), // SaltSheet
            TEXT("rusty_metal_shutter"), // OldShutter
            TEXT("rusty_painted_metal"), // GangwayMetal
            TEXT("seaworn_stone_tiles"), // CoastalPier
            TEXT("smooth_concrete_floor"), // CleanFloor
            TEXT("wood_floor_deck"), // TimberDeck
            TEXT("worn_asphalt"), // Runway
        };
        static_assert(UE_ARRAY_COUNT(Keys)==SeaRoute::FinishCount-SeaRoute::WalkTile);
        const TCHAR* Surface=Keys[Finish-SeaRoute::WalkTile];
        const FString BatchKey=FString::Printf(TEXT("%s/%d/%d/%d/%d/%d"),Surface,
            int(Size.X),int(Size.Y),int(Size.Z),int(Solid),int(OnPlatform));
        auto*& Batch=SurfacesBySize.FindOrAdd(BatchKey);
        if (!Batch)
        {
            Batch=NewObject<UInstancedStaticMeshComponent>(BatchOwner);
            Setup(Batch,Steel,Solid);
            BatchOwner->AddInstanceComponent(Batch);
            Batch->RegisterComponent();
            NamarraFinish::ApplySurface(Batch,V(Size),Surface,Finish==SeaRoute::WalkTile ? 150. : 320.);
            if (OnPlatform) CityParts.Add(Batch);
        }
        Batch->AddInstance(FTransform(FRotator::ZeroRotator,Base+V(P),V(Size)/100.),true);
        return true;
    };
    if (Zone==SeaRoute::Blackwater)
    {
        PatrolBoat=World->SpawnActor<AActor>();
        SeaActors.Add(PatrolBoat);
        auto* Root=NewObject<USceneComponent>(PatrolBoat);
        PatrolBoat->SetRootComponent(Root);
        PatrolBoat->AddInstanceComponent(Root);
        Root->SetMobility(EComponentMobility::Movable);
        Root->RegisterComponent();
        PatrolBoat->SetActorLocation(Base+FVector(6710,-540,0));
        for (double Y:{550.,2250.})
        {
            Box({14800,Y,15},{155,155,330},Navy,false);
            Box({14800,Y,260},{145,145,165},Orange,false);
        }
    }
    SeaRoute::Layout(Zone,[&](SeaRoute::Vec P,SeaRoute::Vec Size,SeaRoute::Finish Finish,bool Solid=true)
    {
        if (Clad(P,Size,Finish,Solid)) return;
        if (Finish>=SeaRoute::Concrete)
        {
            static const TCHAR* Surfaces[]={TEXT("chipped_concrete"),TEXT("worn_corrugated_iron"),
                TEXT("white_plaster_02"),TEXT("dirty_tiles"),TEXT("old_linoleum_flooring_01")};
            static const FName Props[]={"BarracksCot","FieldDesk","Freight","SwitchRack"};
            static_assert(UE_ARRAY_COUNT(Surfaces)==SeaRoute::Cot-SeaRoute::Concrete);
            static_assert(UE_ARRAY_COUNT(Props)==SeaRoute::Rack-SeaRoute::Cot+1);
            auto* Part=Fixture(V(P),V(Size),Finish==SeaRoute::Plaster ? White : Steel);
            if (Finish>=SeaRoute::Cot) FieldKit::Attach(Part->GetStaticMeshComponent(),Props[Finish-SeaRoute::Cot]);
            else NamarraFinish::Apply(Part,Surfaces[Finish-SeaRoute::Concrete]);
        }
        else if (Zone==SeaRoute::Blackwater && P.X>=5900)
        {
            auto* Piece=NewObject<UStaticMeshComponent>(PatrolBoat);
            Piece->SetupAttachment(PatrolBoat->GetRootComponent());
            PatrolBoat->AddInstanceComponent(Piece);
            Setup(Piece,Paints[Finish],Solid);
            Piece->SetRelativeLocation(V(P)-FVector(6710,-540,0));
            Piece->SetRelativeScale3D(V(Size)/100.);
            Piece->RegisterComponent();
        }
        else Box(V(P),V(Size),Paints[Finish],Solid);
    });
    if (Cargo)
    {
        QuayGate=Fixture(V(SeaRoute::GateCenter),V(SeaRoute::GateSize),Red);
        LinkLamp=Fixture({-428,0,266},{24,490,26},FLinearColor(.08,.97,.55));
    }
    if (Cargo)
    {
        OnPlatform=true;
        auto* PipeMesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
        UInstancedStaticMeshComponent* Mains=nullptr;
        UInstancedStaticMeshComponent* Collars=nullptr;
        Aegis::BuildPlatforms([&](SeaRoute::Vec P,SeaRoute::Vec Size,SeaRoute::Finish Finish,bool Solid){
            if (Clad(P,Size,Finish,Solid)) return;
            const bool MainPipe=Size.X==68 && Size.Y==3080;
            const bool Coupling=Size.X==82 && Size.Y==14 && Size.Z==80;
            if (PipeMesh && !Solid && (MainPipe || Coupling))
            {
                auto*& Group=MainPipe ? Mains : Collars;
                if (!Group)
                {
                    Group=NewObject<UInstancedStaticMeshComponent>(BatchOwner);
                    Setup(Group,Paints[Finish],false);
                    Group->SetStaticMesh(PipeMesh);
                    BatchOwner->AddInstanceComponent(Group);
                    Group->RegisterComponent();
                    CityParts.Add(Group);
                }
                Group->AddInstance(FTransform(FRotator(0,0,90),Base+V(P),FVector(Size.X,Size.Z,Size.Y)/100.),true);
                return;
            }
            Box(V(P),V(Size),Paints[Finish],Solid);
        });
        // Large service pontoons outside the walking grid, grouped by finish.
        // Keep gaps at causeways and place each skyline behind its own district.
        for (int j=1;j<Aegis::DistrictCount;++j)
        {
            const auto& Deck=Aegis::Zones[j];
            if (Deck.Y==0 && j!=Aegis::Defense) continue;
            const double Side=Deck.Y<0 ? -1 : 1;
            const bool East=j==Aegis::Defense;
            const FVector Center(Deck.X+(East?3400:0),Deck.Y+(East?0:Side*3450),0);
            auto Module=[&](double U,double V,double Height,FVector Size,FLinearColor Tint)
            {
                Box(Center+FVector(East?V:U,East?U:V*Side,Height),Size,Tint,false);
            };
            Module(0,0,-270,{4400,3100,600},Navy);
            for (int k=-2;k<=2;++k)
            {
                const int Floors=j==Aegis::Residential ? 12+(k+2)%4 : j==Aegis::Industry ? 4 : j==Aegis::Aviation ? 2 : 5+(j+k+3)%4;
                const double H=330.*Floors;
                const double U=k*810,V=(k%2)*390;
                Module(U,V,H*.5,{720,720,H},j==Aegis::Research ? White : Steel);
                for (int n=0;n<Floors;++n)
                    Module(U,V,170+n*330,{746,746,104},j==Aegis::Residential ? FLinearColor(.47,.31,.15) : Glass);
                Module(U,V,H,{785,785,52},Navy);
                if (j==Aegis::Industry || j==Aegis::Defense)
                {
                    Module(U,V,H+630,{164,164,1260},Steel);
                    Module(U,V,H+1190,{180,180,96},Red);
                }
            }
        }
        BuildCity();
        OnPlatform=false;
    }
    if (SeaRoute::HasAnnex(Zone))
    {
        for (double X:{2170.,3700.,5510.})
            for (double Y:{-3100.,-5140.})
            {
                auto* Lamp=NewObject<UPointLightComponent>(BatchOwner);
                BatchOwner->AddInstanceComponent(Lamp);
                Lamp->SetMobility(EComponentMobility::Movable);
                Lamp->SetCastShadows(false);
                Lamp->SetAttenuationRadius(1120.f);
                Lamp->SetIntensity(1850.f);
                Lamp->SetLightColor(Zone==SeaRoute::Glass ? FLinearColor(.76,.93,1) : FLinearColor(1,.82,.61));
                Lamp->SetWorldLocation(Base+FVector(X,Y,365));
                Lamp->RegisterComponent();
            }
        for (int i=0;i<2;++i)
        {
            auto* Patrol=World->SpawnActor<AArchiveGuard>();
            Watch.Add(Patrol);
            SeaActors.Add(Patrol);
        }
    }
    // Distant silhouettes distinguish the platforms without simulating distant NPCs.
    FRandomStream Stream(641+int(Zone));
    for (int i=0;i<27;++i)
    {
        const double X=Stream.FRandRange(Cargo ? 23000 : 7300,Cargo ? 29000 : 13900), Y=-13900.+i*1060;
        const double H=Stream.FRandRange(780,Cargo ? 6200 : 2200);
        Box({X,Y,H*.5-150},{1560,970,H},i%3 ? Navy : Steel,false);
        for (double Z=400;Z<H-155;Z+=465)
            Box({X,Y,Z},{1570,980,84},Zone==SeaRoute::Glass ? White : Glass,false);
    }
    SeaGuard=World->SpawnActor<AArchiveGuard>();
    SeaActors.Add(SeaGuard);
}
