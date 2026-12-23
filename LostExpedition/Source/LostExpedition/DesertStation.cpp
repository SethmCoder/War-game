#include "NamarraFinish.h"
#include "Engine/StaticMesh.h"
#include "ExpeditionGameMode.h"
#include "ExpeditionGameInstance.h"
#include "ExpeditionPickup.h"
#include "ArchiveGuard.h"
#include "FieldKit.h"
#include "Engine/World.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

void AExpeditionGameMode::BuildDesert()
{
    const FVector Base=SeaOrigin();
    const FLinearColor Sand(.67,.42,.21),Clay(.36,.19,.08),Steel(.16,.20,.19),White(.89,.85,.72),Gold(1,.46,.025),Tar(.075,.08,.085);
    auto Box=[&](FVector At,FVector Size,FLinearColor Color,bool Solid=true,FName Model=NAME_None)->AStaticMeshActor*
    {
        auto* A=GetWorld()->SpawnActor<AStaticMeshActor>();
        auto* Mesh=A->GetStaticMeshComponent();
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetStaticMesh(Block);
        Mesh->SetCollisionProfileName(Solid ? TEXT("BlockAllDynamic"):TEXT("NoCollision"));
        A->SetActorLocation(Base+At);
        A->SetActorScale3D(Size/100.);
        if (!Model.IsNone()) FieldKit::Attach(Mesh,Model);
        else if (auto* Material=Mesh->CreateDynamicMaterialInstance(0)) Material->SetVectorParameterValue("Color",Color);
        SeaActors.Add(A);
        return A;
    };
    static const TCHAR* const Pavement[]={
        TEXT("clean_asphalt"),TEXT("asphalt_01"),TEXT("asphalt_03"),TEXT("asphalt_04"),
        TEXT("asphalt_05"),TEXT("asphalt_06"),TEXT("asphalt_07"),TEXT("road_damaged_clean"),
    };
    static const TCHAR* const Shoulder[]={
        TEXT("gravel_concrete"),TEXT("gravel_concrete_02"),TEXT("gravel_concrete_03"),TEXT("gravel_concrete_04"),
        TEXT("gravel_embedded_concrete_02"),TEXT("granular_concrete"),TEXT("damaged_concrete_floor_02"),TEXT("damaged_concrete_floor_03"),
    };
    static const TCHAR* const Deck[]={
        TEXT("concrete_floor_01"),TEXT("concrete_floor_02"),TEXT("concrete_floor_03"),TEXT("concrete_rock_path"),
        TEXT("concrete_pavement_02"),TEXT("concrete_pavement_03"),
    };
    static const TCHAR* const Face[]={
        TEXT("grey_plaster"),TEXT("clay_block_wall"),TEXT("plastered_wall"),TEXT("red_sandstone_wall"),
        TEXT("plastered_wall_04"),TEXT("concrete_tile_facade"),
    };
    static const TCHAR* const Sidewall[]={
        TEXT("grey_plaster_02"),TEXT("concrete_brick_wall_001"),TEXT("plastered_wall_02"),TEXT("plaster_stone_wall_01"),
        TEXT("grey_plaster_03"),TEXT("clay_plaster"),
    };
    static const TCHAR* const Cover[]={
        TEXT("concrete"),TEXT("gravel_floor_02"),TEXT("gravel_floor_03"),TEXT("gravel_floor_04"),
        TEXT("gravel_ground_01"),TEXT("gravel_stones"),
    };
    static const TCHAR* const Basin[]={
        TEXT("aerial_sand"),TEXT("dense_sand"),TEXT("dirt_aerial_02"),TEXT("dirt_aerial_03"),
        TEXT("brown_mud_dry"),TEXT("dry_mud_field_001"),TEXT("dry_riverbed_rock"),TEXT("dry_river_pebbles"),
        TEXT("dry_ground_01"),TEXT("dry_ground_rocks"),TEXT("red_laterite_soil_stones"),TEXT("red_dirt_mud_01"),
        TEXT("red_mud_stones"),TEXT("red_sand"),TEXT("gravelly_sand"),TEXT("bicolour_gravel"),
    };
    static const TCHAR* const Trim[]={
        TEXT("brown_leather"),TEXT("leather_white"),TEXT("rusty_metal_02"),TEXT("road_damaged"),
        TEXT("road_damaged_2"),TEXT("red_plaster_weathered"),TEXT("red_sandstone_pavement"),TEXT("red_sandstone_tiles"),
    };
    static const TCHAR* const Ridge[]={
        TEXT("aerial_rocks_01"),TEXT("aerial_rocks_02"),TEXT("aerial_rocks_04"),TEXT("dark_rock"),
        TEXT("dark_rock_02"),TEXT("gray_rocks"),TEXT("rock_01"),TEXT("rock_04"),
        TEXT("rock_05"),TEXT("rock_06"),TEXT("rock_08"),TEXT("rock_2"),
        TEXT("rock_3"),TEXT("rock_boulder_cracked"),TEXT("rock_boulder_dry"),TEXT("rock_face"),
        TEXT("rock_face_03"),TEXT("rock_face_04"),TEXT("rock_ground"),TEXT("rock_ground_02"),
        TEXT("rock_path"),TEXT("rock_surface"),TEXT("rock_wall"),TEXT("rock_wall_02"),
        TEXT("rock_wall_04"),TEXT("rock_wall_05"),TEXT("rock_wall_06"),TEXT("rock_wall_08"),
        TEXT("rock_wall_09"),TEXT("rock_wall_11"),TEXT("rock_wall_12"),TEXT("rock_wall_13"),
        TEXT("rock_wall_14"),TEXT("rock_wall_15"),TEXT("rock_wall_16"),TEXT("rock_wall_17"),
        TEXT("rocks_ground_01"),TEXT("rocks_ground_02"),TEXT("rocks_ground_03"),TEXT("rocks_ground_04"),
    };

    auto* Round=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    auto* Wheel=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    // Continuous collision under the salt flats. Visual bands follow the two approaches.
    auto* Ground=Box({200000,0,-95},{560000,210000,180},Sand);
    Ground->GetStaticMeshComponent()->SetVisibility(false);
    for(int i=0;i<16;++i)
    {
        auto* Surface=Box({-62500.+i*35000,0,-6},{35000,210000,4},Sand,false);
        NamarraFinish::Apply(Surface,Basin[i],2700);
    }
    for(int i=0;i<48;++i)
    {
        const double X=i*10500.-40000;
        for(int side:{-1,1})
        {
            const double H=3500+(i*3171)%12900;
            // Paired outcrops share a stratum across each short reach of the valley.
            const double Y=side*(53000.+(i*3521)%33000);
            for(int j=0;j<3;++j)
            {
                auto* Spur=Box({X+j*2970,Y-side*j*4530,H*.16},{18200.-j*2210,23600.,H*(1.3-.32*j)},Clay,false);
                if(Round) Spur->GetStaticMeshComponent()->SetStaticMesh(Round);
                Spur->SetActorRotation(FRotator((i%7)*4-11,side*(i*17%65),side*13));
                NamarraFinish::Apply(Spur,Ridge[(side>0?20:0)+i*20/48],5100);
            }
        }
        if(i<18) Box({i*890.-7400,3700.+(i*327)%2600,52},{180,175,112},Clay,false,"BirdsNest");
    }
    for(double Start:{-10000.,255000.})
    {
        for(int n=0;n<4;++n)
        {
            const int Index=n+(Start>0?4:0);
            const double X=Start+22500+n*45000;
            NamarraFinish::Apply(Box({X,0,-2},{45000,4600,8},Tar),Pavement[Index],900);
            for(int Side:{-1,1})
            {
                NamarraFinish::Apply(Box({X,Side*2630.,-3},{45000,660,6},Clay,false),Shoulder[Index],440);
                // Threshold piano keys and touchdown aiming points at both ends.
                if(n==0 || n==3)
                {
                    const double End=n==0?Start:Start+180000;
                    const double Dir=n==0?1.:-1.;
                    for(int j=0;j<6;++j)
                        Box({End+Dir*2600,Side*(310.+j*310),5},{3000,170,2},White,false);
                    Box({End+Dir*19500,Side*820.,5},{3500,450,2},White,false);
                }
            }
        }
        for(int side:{-1,1}) Box({Start+90000,side*2160.,4},{180000,24,2},White,false);
        for(int i=0;i<45;++i) Box({Start+i*4000+700,0,5},{1200,38,2},White,false);
    }
    for(int side:{-1,1})
    {
        for(double X:{4500.,85000.,110000.,300000.,405500.})
            Box({X,side*1850.,114},{70,70,230},Gold,false);
        for(double X:{60000.,205000.})
        {
            Box({X,side*8700.,1500},{150,150,3000},Steel,false,"LatticeMast");
            Box({X,side*8700.,3050},{360,360,160},Gold,false);
        }
    }
    NamarraFinish::Apply(Box({0,-4250,-2},{14800,4200,8},Steel),Trim[3],500);
    NamarraFinish::Apply(Box({410000,4400,-2},{12400,4200,8},Steel),Trim[4],500);
    Box({0,-4000,4},{14800,18,2},Gold,false);
    for(int Side:{-1,1}) Box({-3260,-4200+Side*1620.,177},{65,2520,356},Clay);
    DesertBarrier=Box({-3260,-4200,165},{55,720,330},Gold);
    const TCHAR* Names[]={TEXT("TOWER"),TEXT("HANGAR 09"),TEXT("INTEL"),TEXT("TRIALS"),TEXT("OPS"),TEXT("COMMAND")};
    for(int i=0;i<6;++i)
    {
        const double X=-2400+i*1580;
        const double H=i==1?900:i==3?420:540;
        NamarraFinish::Apply(Box({X,-6300,H/2},{1500,55,H},i==3?Clay:Steel),Face[i],340);
        NamarraFinish::Apply(Box({X,-5340,3},{1450,1940,2},Steel,false),Deck[i],350);
        for(int Side:{-1,1}) NamarraFinish::Apply(Box({X+Side*728,-5340,H/2},{44,1940,H},i==3?Clay:White),Sidewall[i],340);
        auto* Roof=Box({X,-5350,H},{1500,2000,55},i==3?Clay:Steel);
        NamarraFinish::Apply(Roof,Cover[i],480);
        auto* Sign=NewObject<UTextRenderComponent>(Roof);
        Roof->AddInstanceComponent(Sign);
        Sign->SetMobility(EComponentMobility::Movable);
        Sign->SetText(FText::FromString(Names[i]));
        Sign->SetWorldSize(90);
        Sign->SetHorizontalAlignment(EHTA_Center);
        Sign->RegisterComponent();
        Sign->SetWorldLocationAndRotation(Base+FVector(X,-4310,H-15),FRotator(0,90,0));
        Box({X+450,-5900,95},{195,150,190},Steel,true,i==1?"StoresRack":"SwitchRack");
    }
    NamarraFinish::Apply(Box({-2400,-5460,1270},{520,540,1470},Clay),Trim[5],360);
    NamarraFinish::Apply(Box({-2400,-5460,2090},{1120,1050,310},Steel),Trim[6],360);
    Box({-2400,-5460,2290},{1220,1150,90},White);
    Box({-2400,-5460,2580},{580,480,500},Steel,false,"RelayArray");
    for(int i=0;i<5;++i)
    {
        Box({-2400.+i*500,-7550,180},{460,880,360},Sand);
        Box({-2400.+i*500,-7150,68},{100,186,126},Steel,true,"BarracksCot");
        Box({3500.+i*460,-7410,120},{130,100,238},Steel,true,"RangePlate");
    }
    Box({1200,-7950,220},{1500,530,440},White,true,"FuelBank");
    ServiceTruck=Box({-1860,-3650,130},{570,215,260},Steel,false,"SaltwaterTruck");
    NamarraFinish::Apply(Box({410000,2850,220},{1150,650,440},Clay),Trim[7],360);
    Box({410000,2860,870},{250,250,900},Steel,false,"LatticeMast");
    for(int i=0;i<DryLake::Count;++i)
    {
        const auto& S=DryLake::Stops[i];
        const FVector Size=i==DryLake::Board?FVector(92,62,64):FVector(88,72,112);
        const FTransform Pose(FRotator::ZeroRotator,Base+FVector(S.X,S.Y,Size.Z*.5+4),Size/100.);
        auto* A=GetWorld()->SpawnActorDeferred<AExpeditionPickup>(AExpeditionPickup::StaticClass(),Pose);
        A->PersistentId=FName(UTF8_TO_TCHAR(S.Key));
        A->ItemId=FName(UTF8_TO_TCHAR(S.Task));
        A->Mesh->SetStaticMesh(Block);
        A->Mesh->SetMobility(EComponentMobility::Movable);
        A->Mesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
        A->FinishSpawning(Pose);
        if(i!=DryLake::Board) FieldKit::Attach(A->Mesh,UTF8_TO_TCHAR(S.Model));
        else if(auto* Mat=A->Mesh->CreateDynamicMaterialInstance(0)) Mat->SetVectorParameterValue("Color",Gold);
        DesertSites.Add(A);
        SeaActors.Add(A);
    }
    for(int i=0;i<8;++i)
    {
        if(!Locals.IsValidIndex(i)) Locals.Add(GetWorld()->SpawnActor<AArchiveGuard>());
        auto* Person=Locals[i].Get();
        Person->Deploy(NAME_None,Base,0,1,false);
        Person->SetCivilian(i==1?FLinearColor(.1,.39,.48):i==2?Clay:i==3?Gold:Steel);
        SeaActors.Add(Person);
    }
    // Root, propeller, canopy, elevator, ailerons, stick and power lever.
    auto Part=[&](FVector Offset,FVector Size,FLinearColor Tint)
    {
        auto* A=Box(FVector(0,0,170)+Offset,Size,Tint,Airframe.IsEmpty());
        if(!Airframe.IsEmpty()) A->AttachToActor(Airframe[0],FAttachmentTransformRules::KeepWorldTransform);
        Airframe.Add(A);
        return A;
    };
    // Unit-scale pivot keeps cockpit instruments and animated surfaces in centimetres.
    auto* Pivot=Part({0,0,0},{100,100,100},Steel);
    Pivot->GetStaticMeshComponent()->SetVisibility(false);
    Pivot->SetActorEnableCollision(false);
    Part({357,0,0},{10,18,278},Tar);
    Part({-15,0,173},{204,120,9},Steel);
    Part({-341,0,35},{40,298,8},White);
    for(int Side:{-1,1}) Part({-55,Side*397.,-12},{35,310,9},Gold);
    Part({58,0,83},{9,9,58},Tar);
    Part({52,-37,82},{10,10,34},Gold);
    auto Oval=[&](FVector At,FVector Span,FLinearColor Paint)
    {
        auto* Shell=Part(At,Span,Paint);
        if(Round) Shell->GetStaticMeshComponent()->SetStaticMesh(Round);
        return Shell;
    };
    auto* Body=Oval({15,0,0},{664,115,129},Steel);
    Body->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAllDynamic"));
    Oval({-143,0,19},{395,74,68},White)->SetActorRelativeRotation(FRotator(-6,0,0));
    Oval({315,0,0},{78,88,92},Gold);
    Oval({362,0,0},{42,34,34},White);
    for(int Side:{-1,1})
    {
        Oval({23,Side*258.,-18},{169,672,25},White);
        Oval({14,Side*540.,-18},{98,97,19},Gold);
        for(int Vent=0;Vent<6;++Vent)
            Part({162.+Vent*16,Side*(53.-Vent*1.6),9},{8,4,24},Tar);
    }
    Part({-291,0,34},{64,310,10},Steel);
    Part({-290,0,92},{80,12,142},Gold);
    NamarraFinish::Apply(Part({-65,0,89},{22,81,86},Tar),Trim[0],60);
    NamarraFinish::Apply(Part({-21,0,58},{68,78,11},White),Trim[1],60);
    NamarraFinish::Apply(Box({-890,-6030,95},{290,138,186},Steel),Trim[2],160);
    Part({103,0,83},{21,105,58},Tar);
    for(int Side:{-1,1})
    {
        Part({0,Side*94.,-90},{14,14,135},Steel);
        for(int Hub=0;Hub<2;++Hub)
        {
            const double D=Hub?24.:48.;
            auto* Tire=Part({0,Side*94.,-142},{D,D,Hub?26.:22.},Hub?Steel:Tar);
            if(Wheel) Tire->GetStaticMeshComponent()->SetStaticMesh(Wheel);
            Tire->SetActorRelativeRotation(FRotator(0,0,90));
        }
        Part({90,Side*50.,129},{8,8,94},Steel);
        Part({91,Side*22.,96},{5,25,17},Side>0?Gold:FLinearColor(.1,.65,.55));
    }
    Part({-294,0,-135},{27,15,62},Tar);
    for(int Side:{-1,1})
    {
        Part({75,Side*18.,59},{14,18,6},White);
        Part({-30,Side*59.,76},{184,6,40},Steel);
    }
    PanelNeedle=Airframe.Num();
    for(int Side:{-1,1}) Part({87,Side*22.,96},{2,2,16},White);
    Part({87,0,102},{4,9,9},FLinearColor(1,.02,.01));
    Part({20,-577,0},{17,12,11},FLinearColor(1,.02,.01));
    Part({20,577,0},{17,12,11},FLinearColor(.04,.9,.1));
}
