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
    auto Box=[&](FVector At,FVector Size,FLinearColor Color,bool Solid=true,FName Model=NAME_None)->AActor*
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
    Box({200000,0,-94},{560000,210000,180},Sand);
    for(int i=0;i<48;++i)
    {
        const double X=i*10500.-40000;
        for(int side:{-1,1})
        {
            const double H=3500+(i*3171)%12900;
            Box({X,side*(53000.+(i*3521)%33000),H*.45},{21600,22000,H},Clay,false,i%2?"Basalt":"Tuff");
        }
        if(i<18) Box({i*890.-7400,3700.+(i*327)%2600,52},{180,175,112},Clay,false,"BirdsNest");
    }
    for(double Start:{-10000.,255000.})
    {
        Box({Start+90000,0,-2},{180000,4600,8},Tar);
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
    Box({0,-4250,-2},{14800,4200,8},Steel);
    Box({0,-4000,4},{14800,18,2},Gold,false);
    for(int Side:{-1,1}) Box({-3260,-4200+Side*1620.,177},{65,2520,356},Clay);
    DesertBarrier=Box({-3260,-4200,165},{55,720,330},Gold);
    const TCHAR* Names[]={TEXT("TOWER"),TEXT("HANGAR 09"),TEXT("INTEL"),TEXT("TRIALS"),TEXT("OPS"),TEXT("COMMAND")};
    for(int i=0;i<6;++i)
    {
        const double X=-2400+i*1580;
        const double H=i==1?900:i==3?420:540;
        Box({X,-6300,H/2},{1500,55,H},i==3?Clay:Steel);
        for(int Side:{-1,1}) Box({X+Side*728,-5340,H/2},{44,1940,H},i==3?Clay:White);
        auto* Roof=Box({X,-5350,H},{1500,2000,55},i==3?Clay:Steel);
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
    Box({-2400,-5460,1270},{520,540,1470},Clay);
    Box({-2400,-5460,2090},{1120,1050,310},Steel);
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
    Box({410000,2850,220},{1150,650,440},Clay);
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
    };
    Part({0,0,0},{670,104,105},Steel);
    Part({357,0,0},{10,18,278},Tar);
    Part({-15,0,173},{204,120,9},Steel);
    Part({-341,0,35},{40,298,8},White);
    for(int Side:{-1,1}) Part({-55,Side*397.,-12},{35,310,9},Gold);
    Part({58,0,83},{9,9,58},Tar);
    Part({52,-37,82},{10,10,34},Gold);
    Part({20,0,-18},{136,1150,20},White);
    Part({-291,0,34},{64,310,10},Steel);
    Part({-290,0,92},{80,12,142},Gold);
    Part({-65,0,89},{22,81,86},Tar);
    Part({103,0,83},{21,105,58},Tar);
    for(int Side:{-1,1})
    {
        Part({0,Side*94.,-90},{14,14,135},Steel);
        Part({0,Side*94.,-142},{48,24,48},Tar);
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
