#include "ExpeditionGameMode.h"
#include "ComplexRules.h"
#include "NamarraFinish.h"
#include "Engine/StaticMesh.h"
#include "FieldKit.h"
#include "ExpeditionPickup.h"
#include "ExpeditionCharacter.h"
#include "ExpeditionGameInstance.h"
#include "ArchiveGuard.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/PointLight.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"

void AExpeditionGameMode::BuildComplex()
{
    const FVector Origin=SeaOrigin();
    const FLinearColor Iron(.065,.11,.13),Stone(.26,.20,.14),Safety(.86,.36,.072),Aqua(.035,.21,.23);
    auto Fixture=[&](FVector Position,FVector Size,FLinearColor Tint,bool Solid=true,FName Model=NAME_None)
    {
        auto* A=GetWorld()->SpawnActor<AStaticMeshActor>();
        SeaActors.Add(A);
        auto* Mesh=A->GetStaticMeshComponent();
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetStaticMesh(Block);
        Mesh->SetCollisionProfileName(Solid ? TEXT("BlockAllDynamic") : TEXT("NoCollision"));
        A->SetActorLocation(Origin+Position);
        A->SetActorScale3D(Size/100.);
        if (!Model.IsNone()) FieldKit::Attach(Mesh,Model);
        else if (auto* Paint=Mesh->CreateDynamicMaterialInstance(0)) Paint->SetVectorParameterValue("Color",Tint);
        return A;
    };
    // Batch pipes, ties, floor stripes and masonry ribs separately from blocking walls.
    auto* DetailRoot=GetWorld()->SpawnActor<AActor>();
    SeaActors.Add(DetailRoot);
    TMap<FColor,UInstancedStaticMeshComponent*> Finishes;
    auto Detail=[&](FVector At,FVector Size,FLinearColor Tint)
    {
        auto*& Batch=Finishes.FindOrAdd(Tint.ToFColor(false));
        if (!Batch)
        {
            Batch=NewObject<UInstancedStaticMeshComponent>(DetailRoot);
            Batch->SetMobility(EComponentMobility::Movable);
            Batch->SetStaticMesh(Block);
            Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Batch->SetCastShadow(false);
            DetailRoot->AddInstanceComponent(Batch);
            Batch->RegisterComponent();
            if (auto* M=Batch->CreateDynamicMaterialInstance(0)) M->SetVectorParameterValue("Color",Tint);
        }
        Batch->AddInstance(FTransform(FRotator::ZeroRotator,Origin+At,Size/100.),true);
    };
    // Room order follows Underworks::Rooms. Perimeter seams land on the structural grid.
    static const TCHAR* const Deck[]={
        TEXT("dirty_concrete"),TEXT("asphalt_pit_lane"),TEXT("concrete_tiles_02"),
        TEXT("grey_tiles"),TEXT("dashed_anti_skid_tiles"),TEXT("worn_tile_floor"),
        TEXT("cracked_concrete_02"),TEXT("concrete_floor_worn_001"),TEXT("concrete_floor"),
        TEXT("concrete_tiles"),TEXT("stone_tiles_03"),TEXT("granite_tile_03"),
        TEXT("worn_concrete_floor"),TEXT("blue_floor_tiles_01"),TEXT("large_grey_tiles"),
        TEXT("interior_tiles"),TEXT("granite_tile_04"),TEXT("slate_floor_02"),
    };
    static const TCHAR* const Lining[]={
        TEXT("factory_brick"),TEXT("concrete_block_wall_03"),TEXT("brick_wall_006"),
        TEXT("blue_plaster_wall"),TEXT("rebar_reinforced_concrete"),TEXT("hacked_concrete"),
        TEXT("wood_textured_concrete"),TEXT("worn_brick_wall"),TEXT("dark_brick_wall"),
        TEXT("concrete_wall_007"),TEXT("rock_wall_07"),TEXT("rough_concrete"),
        TEXT("broken_brick_wall"),TEXT("whitewashed_brick"),TEXT("damaged_plaster"),
        TEXT("worn_cracked_plaster"),TEXT("rock_wall_10"),TEXT("old_stone_wall_02"),
    };
    static const TCHAR* const Soffit[]={
        TEXT("brushed_concrete_03"),TEXT("concrete_layers"),TEXT("concrete_wall_001"),
        TEXT("concrete_wall_003"),TEXT("concrete_layers_02"),TEXT("cracked_concrete"),
        TEXT("concrete_wall_004"),TEXT("concrete_wall_005"),TEXT("concrete_wall_006"),
        TEXT("concrete_wall_008"),TEXT("concrete_wall_009"),TEXT("plaster_stone_wall_02"),
        TEXT("brushed_concrete_04"),TEXT("rough_plaster_broken"),TEXT("rusty_metal_grid"),
        TEXT("white_plaster_rough_01"),TEXT("stone_brick_wall_001"),TEXT("old_stone_wall"),
    };
    Underworks::Layout([&](int X,int Y,int Z,int W,int D,int H,Underworks::Gate Barrier)
    {
        // The four continuous exterior walls are built in room-sized spans below.
        if (W==9600 || D==4240) return;
        const FVector Size(W,D,H);
        auto* A=Fixture(FVector(X,Y,Z),Size,Barrier!=Underworks::Open ? Safety : X>5500 ? Stone : Iron);
        if (Barrier!=Underworks::Open)
        {
            ComplexDoors.Add(A);
            DoorRules.Add(int(Barrier));
            for (int Side:{-1,1}) Detail(FVector(X,Y+Side*202,180),{70,26,360},Safety);
        }
        else NamarraFinish::Apply(A,Lining[Underworks::Room(X,Y)],335);
    });
    for (int i=0;i<18;++i)
    {
        const int Col=i%6;
        const FVector Center(Col*1600,(i/6-1)*1400,0);
        const bool Old=Col>=4;
        auto* Floor=Fixture(Center-FVector(0,0,22),{1600,1400,44},Old ? Stone : Iron);
        NamarraFinish::Apply(Floor,Deck[i],300);
        auto* Roof=Fixture(Center+FVector(0,0,408),{1600,1400,56},Iron);
        NamarraFinish::Apply(Roof,Soffit[i],380);
        if (i<6 || i>=12)
            NamarraFinish::Apply(Fixture({Center.X,i<6?-2100.:2100.,190},{1600,40,380},Stone),Lining[i],335);
        if (Col==0 || Col==5)
            NamarraFinish::Apply(Fixture({Col==0?-800.:8800.,Center.Y,190},{40,1400,380},Stone),Lining[i],335);
        auto* Lamp=GetWorld()->SpawnActor<APointLight>(Origin+Center+FVector(0,0,310),FRotator::ZeroRotator);
        Lamp->GetLightComponent()->SetMobility(EComponentMobility::Movable);
        Lamp->GetLightComponent()->SetCastShadows(false);
        if (auto* Light=Cast<UPointLightComponent>(Lamp->GetLightComponent())) Light->SetAttenuationRadius(1090);
        ComplexLighting.Add(Lamp);
        SeaActors.Add(Lamp);
        for (int Side:{-1,1})
        {
            Detail(Center+FVector(0,Side*315,345),{1600,Old?46.:22.,32},Old?Stone:Aqua);
            if (Old)
            {
                for (int j=-3;j<=3;++j)
                    Detail(Center+FVector(j*210,Side*646,188),{125,54,374},Stone*.62f);
            }
            else Detail(Center+FVector(0,Side*232,1),{1580,7,1},Safety);
        }
        auto* Label=NewObject<UTextRenderComponent>(Floor);
        Floor->AddInstanceComponent(Label);
        Label->SetMobility(EComponentMobility::Movable);
        Label->SetText(FText::FromString(UTF8_TO_TCHAR(Underworks::Rooms[i])));
        Label->SetWorldSize(35);
        Label->SetHorizontalAlignment(EHTA_Center);
        Label->RegisterComponent();
        Label->SetWorldLocationAndRotation(Origin+Center+FVector(-640,0,322),FRotator(0,180,0));
        Detail(Center+FVector(-636,0,307),{6,425,65},Iron);
    }
    // The wire archive uses twin spool transports. Recess the motor housing
    // into the wall and leave the aisle open for the recorder and film stations.
    if (auto* Cylinder=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder")))
    {
        auto ReelPiece=[&](FVector At,double Diameter,double Depth,FLinearColor Color)
        {
            auto* Part=Fixture(At,{Diameter,Diameter,Depth},Color,false);
            Part->GetStaticMeshComponent()->SetStaticMesh(Cylinder);
            Part->SetActorRotation(FRotator(0,0,90));
        };
        // Twin sump pumps. Collision is confined to the raised plinth and motor envelope.
        for (double X:{7580.,8150.})
        {
            Fixture({X,-1950,25},{300,228,50},Stone);
            Fixture({X,-1980,115},{154,140,130},Iron);
            ReelPiece({X,-1940,136},166,154,Aqua);
            ReelPiece({X,-1858,136},175,12,Iron);
            ReelPiece({X,-1849,136},140,8,Stone);
            ReelPiece({X,-1841,136},58,12,Iron);
            for (int Bolt=0;Bolt<12;++Bolt)
            {
                const double Angle=Bolt*PI/6.;
                Detail({X+77*FMath::Cos(Angle),-1849,136+77*FMath::Sin(Angle)},{9,9,9},Safety);
            }
            for (int Side:{-1,1})
            {
                const double Pipe=X+Side*115;
                Detail({Pipe,-1980,231},{42,42,192},Aqua);
                Detail({X+Side*84,-1980,136},{94,42,42},Aqua);
                for (int Band:{177,190,291}) Detail({Pipe,-1980,double(Band)},{54,54,8},Safety);
            }
        }
        Detail({7865,-1980,328},{1040,56,56},Iron);
        for (int Side:{-1,1})
        {
            const double X=Side>0 ? 3570. : 4900.;
            Detail({X,Side*2035.,144},{280,45,276},Iron);
            Detail({X,Side*2008.,166},{252,14,166},Stone);
            for (double Center:{X-63,X+63})
            {
                ReelPiece({Center,Side*1987.,179},104,20,Iron);
                ReelPiece({Center,Side*1975.,179},98,5,Safety);
                ReelPiece({Center,Side*1971.,179},89,5,Iron);
                ReelPiece({Center,Side*1965.,179},22,12,Stone);
                for(int Hole=0;Hole<6;++Hole)
                {
                    const double Angle=Hole*PI/3.;
                    ReelPiece({Center+31*FMath::Cos(Angle),Side*1967.,179+31*FMath::Sin(Angle)},15,4,Aqua);
                }
            }
            Detail({X,Side*1972.,128},{132,5,3},Safety);
            for (int Lamp=0;Lamp<7;++Lamp)
                Detail({X-90.+Lamp*30,Side*1995.,64},{18,8,11},Lamp==Side+3 ? Safety : Aqua);
        }
    }
    // Broken ventilation grilles, clipped cable runs and water staining along the service wall.
    for (int c=0;c<6;++c)
    {
        const double X=c*1600.;
        for (int i=0;i<7;++i)
            Detail({X+260+i*20,2074,275},{12,10,76},Iron*.5f);
        for (int i=0;i<3;++i)
            Detail({X,-2058,236+i*10.},{1598,9,6},i==1 ? Safety : Iron);
        for (int i=-2;i<=2;++i)
            Detail({X+i*320.,-2050,246},{14,18,47},Stone);
        if (c==2 || c==5)
        {
            for (int i=0;i<10;++i)
            {
                const double Height=55.+(i*71)%168;
                Detail({X-270+i*14.,-2076,Height*.5},{14,12,Height},Aqua*.4f);
                Detail({X-290+i*29.,-1990+(i*57)%150,5},{10.+i,17,10},Stone);
            }
        }
    }
    for (int j=0;j<72;++j) Detail({-730.+j*132,0,2},{18,250,3},Stone);
    for (int Side:{-1,1}) Detail({4000,Side*96.,5},{9550,8,8},Iron);
    // Water remains cosmetic. Damage is evaluated in the visible rail trench only.
    ComplexWater.Add(Fixture({5650,0,8},{5840,1060,14},Aqua,false));
    ComplexWater.Add(Fixture({3310,-1470,5},{1400,1080,10},Aqua,false));
    auto Prop=[&](double X,double Y,FVector Size,FName Name)
    {
        Fixture({X,Y,Size.Z*.5},Size,Iron,true,Name);
    };
    Prop(90,1860,{220,135,108},"StoresChest");
    Prop(2090,1020,{220,98,65},"BarracksCot");
    Prop(1070,-1870,{225,185,176},"StoresRack");
    Prop(3530,-1840,{225,185,176},"StoresRack");
    Prop(4260,1800,{195,80,330},"SwitchRack");
    Prop(5160,1800,{195,80,330},"SwitchRack");
    Prop(6860,1820,{72,82,140},"Microscope");
    Prop(8500,-1840,{84,226,136},"FuelBank");
    Prop(3280,471,{220,132,108},"StoresChest");
    for (int i=0;i<Underworks::Count;++i)
    {
        const auto& Site=Underworks::Sites[i];
        const FName Model(UTF8_TO_TCHAR(Site.Model));
        const bool Table=Model=="Pass" || Model=="Ledger" || Model=="Note" || Model=="Receiver" ||
            Model=="Chart" || Model=="Dossier" || Model=="Relay";
        if (Table) Fixture({double(Site.X),double(Site.Y),43},{92,78,86},Iron);
        const FVector Size=Table ? FVector(55,60,42) : Model=="FieldDesk" ? FVector(154,76,130) :
            Model=="Breaker" ? FVector(48,25,68) : FVector(74,84,136);
        const FTransform Pose(FRotator::ZeroRotator,Origin+FVector(Site.X,Site.Y,(Table?86:0)+Size.Z*.5),Size/100.);
        auto* A=GetWorld()->SpawnActorDeferred<AExpeditionPickup>(AExpeditionPickup::StaticClass(),Pose);
        A->PersistentId=FName(UTF8_TO_TCHAR(Site.Key));
        A->ItemId=FName(UTF8_TO_TCHAR(Site.Action));
        A->Mesh->SetStaticMesh(Block);
        A->Mesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
        A->FinishSpawning(Pose);
        if (i==Underworks::Dispatch)
        {
            // Only the document carriage moves. The hoist guides stay fixed.
            for (int Side:{-1,1}) Fixture({1500+Side*55.,480,231},{9,80,290},Safety);
            Fixture({1500,480,364},{124,85,26},Iron);
            A->Mesh->SetMobility(EComponentMobility::Movable);
            Fixture({1500,480,83},{105,80,6},Iron,false)->AttachToActor(A,FAttachmentTransformRules::KeepWorldTransform);
        }
        if (Underworks::Dial(i))
        {
            // The new consoles face the trench. Their controls retain the normal trace proxy.
            if (auto* Paint=A->Mesh->CreateDynamicMaterialInstance(0)) Paint->SetVectorParameterValue("Color",Iron);
            const double X=Site.X;
            for (double Edge:{-32.,32.}) Detail({X+Edge,366,70},{4,4,126},Safety);
            Detail({X,365,97},{58,5,66},Stone);
            Detail({X,361,97},{54,5,62},Iron);
            for (int Mark=0;Mark<6;++Mark)
                Detail({X-20+Mark*8,356,58},{3,5,9},Safety);
            auto* Display=NewObject<UTextRenderComponent>(A);
            A->AddInstanceComponent(Display);
            Display->SetMobility(EComponentMobility::Movable);
            Display->SetHorizontalAlignment(EHTA_Center);
            Display->SetVerticalAlignment(EVRTA_TextCenter);
            Display->SetWorldSize(14);
            Display->SetTextRenderColor(FColor(255,201,90));
            Display->RegisterComponent();
            Display->SetWorldLocationAndRotation(Origin+FVector(X,356,100),FRotator(0,-90,0));
        }
        else FieldKit::Attach(A->Mesh,Model);
        ComplexSites.Add(A);
        SeaActors.Add(A);
    }
    for (int i=0;i<3;++i)
    {
        if (!Locals.IsValidIndex(i)) Locals.Add(GetWorld()->SpawnActor<AArchiveGuard>());
        auto* Person=Locals[i].Get();
        Person->Deploy(NAME_None,Origin,0,1,false);
        Person->SetCivilian(i==0 ? FLinearColor(.09,.25,.2) : i==1 ? FLinearColor(.12,.43,.51) : FLinearColor(.57,.29,.08));
        SeaActors.Add(Person);
    }
    SeaGuard=GetWorld()->SpawnActor<AArchiveGuard>();
    SeaActors.Add(SeaGuard);
}

void AExpeditionGameMode::SyncComplex()
{
    const auto& Done=GetGameInstance<UExpeditionGameInstance>()->CompletedObjectives;
    const auto P=Underworks::Read(Done);
    for(int Side=0;Side<2;++Side)
    {
        auto* Clock=ComplexSites[Underworks::WestDial+Side].Get();
        if (auto* Display=Clock->FindComponentByClass<UTextRenderComponent>())
        {
            const int Reading=P.Has(Underworks::Compare) ? (Side ? 12 : 13) : Underworks::Minute(Done,Side);
            Display->SetText(FText::FromString(FString::Printf(TEXT("%s\n04:%02d"),Side ? TEXT("EAST") : TEXT("WEST"),Reading)));
            Display->SetTextRenderColor(P.Has(Underworks::Compare) ? FColor(107,240,193) : FColor(255,201,90));
        }
    }
    for (int i=0;i<ComplexDoors.Num();++i)
    {
        const bool Closed=P.Closed(Underworks::Gate(DoorRules[i]));
        ComplexDoors[i]->SetActorHiddenInGame(!Closed);
        ComplexDoors[i]->SetActorEnableCollision(Closed);
    }
    for (int i=0;i<ComplexLighting.Num();++i)
    {
        auto* Light=ComplexLighting[i]->GetLightComponent();
        Light->SetLightColor(P.Crisis() ? FLinearColor(1,.18,.05) :
            i%6>=4 ? FLinearColor(1,.62,.31) : FLinearColor(.52,.84,1));
        Light->SetIntensity(i%6>=4 ? 4900 : 7100);
    }
    if (!P.Stable()) DispatchTravel=0;
    ComplexSites[Underworks::Dispatch]->SetActorLocation(SeaOrigin()+FVector(1500,480,107+(P.Stable()?DispatchTravel:208.f)));
    ComplexWater[0]->SetActorHiddenInGame(!P.Crisis());
    ComplexWater[1]->SetActorHiddenInGame(!P.Has(Underworks::Rescue));
    const bool Post=P.Has(Underworks::Base)&&!P.Has(Underworks::Dispatch);
    for (int i=0;i<Locals.Num();++i)
    {
        auto* Person=Locals[i].Get();
        Person->SetActorHiddenInGame(false);
        const FVector At=Post ? FVector(1120+i*220,1260,90) : FVector(-405,-340+i*270,90);
        Person->SetActorLocationAndRotation(SeaOrigin()+At,FRotator(0,Post?-90:0,0));
    }
    const bool Duty=!WorkComplete(3012) && P.Has(Underworks::Card) && !P.Has(Underworks::Seal) && !Done.Contains("HC.Watch");
    if (SeaGuard->Id!="HC.Watch" || SeaGuard->IsHidden()==Duty)
        SeaGuard->Deploy("HC.Watch",SeaOrigin()+FVector(3150,0,90),0,1.25f,!Duty);
}
