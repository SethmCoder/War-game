#include "ExpeditionGameMode.h"
#include "LandingPath.h"
#include "ForestRules.h"
#include "ArchiveGuard.h"
#include "ExpeditionCharacter.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/AudioComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundWaveProcedural.h"

void AExpeditionGameMode::BuildTransport()
{
    Transport=GetWorld()->SpawnActor<AActor>();
    auto* Root=NewObject<USceneComponent>(Transport);
    Transport->SetRootComponent(Root);
    Root->RegisterComponent();
    auto* Box=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto* Round=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    const FLinearColor Hull(.085,.11,.072),Trim(.024,.029,.028),Glass(.025,.067,.092),Band(.73,.46,.085);
    auto Part=[&](USceneComponent* Parent,FVector Offset,FVector Size,FLinearColor Color,
                  bool Curved=false,FRotator Angle=FRotator::ZeroRotator)
    {
        auto* C=NewObject<UStaticMeshComponent>(Transport);
        C->SetupAttachment(Parent);
        C->SetMobility(EComponentMobility::Movable);
        C->SetStaticMesh(Curved ? Round : Box);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetRelativeLocationAndRotation(Offset,Angle);
        C->SetRelativeScale3D(Size/100.);
        Transport->AddInstanceComponent(C);
        C->RegisterComponent();
        if(auto* Mat=C->CreateDynamicMaterialInstance(0))Mat->SetVectorParameterValue("Color",Color);
    };
    auto Pivot=[&](FVector At)
    {
        auto* C=NewObject<USceneComponent>(Transport);
        C->SetupAttachment(Root);
        C->SetRelativeLocation(At);
        Transport->AddInstanceComponent(C);
        C->RegisterComponent();
        return C;
    };
    Part(Root,{0,0,62},{545,239,53},Hull);
    Part(Root,{-218,0,158},{315,259,245},Hull,true);
    Part(Root,{183,0,158},{331,255,235},Hull,true);
    Part(Root,{220,0,191},{244,259,147},Glass,true);
    Part(Root,{253,0,145},{190,254,66},Hull,true);
    Part(Root,{303,0,216},{12,11,126},Hull,false,FRotator(30,0,0));
    Part(Root,{0,0,259},{510,245,25},Hull);
    Part(Root,{-13,-117,167},{220,9,178},Trim);
    Part(Root,{-550,0,189},{495,58,65},Hull,false,FRotator(-9,0,0));
    Part(Root,{-802,0,289},{67,22,210},Hull,false,FRotator(22,0,0));
    Part(Root,{-711,0,231},{61,310,10},Hull);
    for(int Side:{-1,1})
    {
        const double Y=Side*104.;
        Part(Root,{93,Y,168},{20,30,192},Hull);
        Part(Root,{-32,Y*.6,288},{348,98,85},Hull,true);
        Part(Root,{-181,Y*.6,295},{80,70,51},Trim,true);
        Part(Root,{3,Y,9},{489,15,18},Trim);
        Part(Root,{263,Y,20},{65,15,16},Trim,false,FRotator(24,0,0));
        for(double X:{-148.,144.})Part(Root,{X,Y,36},{16,17,60},Hull);
        Part(Root,{-20,Y*1.28,40},{187,38,7},Trim);
        Part(Root,{56,Y*1.23,260},{14,12,11},Side>0 ? FLinearColor::Green : FLinearColor::Red,true);
    }
    CabinDoor=Pivot({-17,129,166});
    Part(CabinDoor,{0,0,0},{212,9,180},Hull);
    Part(CabinDoor,{0,6,28},{162,6,75},Glass);
    Part(CabinDoor,{75,7,-24},{26,4,6},Band);
    Part(Root,{0,0,343},{25,25,83},Trim);
    MainRotor=Pivot({0,0,382});
    TailRotor=Pivot({-811,31,319});
    for(double A:{0.,90.,180.,270.})
    {
        const FRotator Spin(0,A,0),Tail(A,0,0);
        Part(MainRotor,Spin.Vector()*365,{730,33,6},Trim,false,Spin);
        Part(MainRotor,Spin.Vector()*713,{31,34,7},Band,false,Spin);
        Part(TailRotor,Tail.Vector()*62,{118,7,14},Trim,false,Tail);
    }
    // Original turbine and rotor pulses. The component stops immediately on skip.
    auto* Loop=NewObject<USoundWaveProcedural>(Transport);
    constexpr int Rate=24000;
    Loop->SetSampleRate(Rate);
    Loop->NumChannels=1;
    Loop->Duration=TideInsertion::Duration;
    TArray<int16> Samples;
    Samples.Reserve(Rate*16);
    FRandomStream Air(1927);
    float Gust=0;
    for(int i=0;i<Rate*16;++i)
    {
        const double Time=double(i)/Rate,Phase=2.*PI*Time;
        Gust=.94f*Gust+.06f*Air.FRandRange(-1.f,1.f);
        const double Pulse=std::pow(.5+.5*std::cos(Phase*18.),7.);
        Samples.Add(int16((.28+Pulse)*(9000.*Gust+4700.*std::sin(Phase*72.))+800.*std::sin(Phase*464.)));
    }
    Loop->QueueAudio(reinterpret_cast<uint8*>(Samples.GetData()),Samples.Num()*sizeof(int16));
    RotorSound=NewObject<UAudioComponent>(Transport);
    RotorSound->SetAutoActivate(false);
    RotorSound->SetSound(Loop);
    RotorSound->RegisterComponent();
    RotorSound->Play();
}

void AExpeditionGameMode::FlyIn(AExpeditionCharacter* Player,float Delta)
{
    using namespace TideInsertion;
    if(!Transport)BuildTransport();
    const double T=Elapsed;
    const auto Path=TideInsertion::At(T);
    const FVector Clearing=Landing+FVector(TideForest::Drop,0,0);
    const FVector Body=Clearing+FVector(Path.X,Path.Y,Path.Z);
    Transport->SetActorLocationAndRotation(Body,FRotator(Path.Pitch,0,Path.Roll));
    MainRotor->SetRelativeRotation(FRotator(0,FMath::Fmod(T*1620.,360.),0));
    TailRotor->SetRelativeRotation(FRotator(FMath::Fmod(T*6450.,360.),0,0));
    CabinDoor->SetRelativeLocation(FVector(-17.-205.*Path.Door,129,166));
    RotorSound->SetVolumeMultiplier(.12+.85*Ease(T,0,5.)-.97*Ease(T,Lift,Duration));
    const double Lead=TideInsertion::Exit(T,Squad.Num());
    Player->SetActorHiddenInGame(Lead<=0);
    if(Lead>0)
    {
        const FVector Door(-177,-212,167),Step(-135,-61,90);
        const FVector Point=Lead<.45 ? FMath::Lerp(Door,Step,Lead/.45) :
            FMath::Lerp(Step,FVector(0,0,90),(Lead-.45)/.55);
        Player->SetActorLocationAndRotation(Clearing+Point,FRotator(0,(1.-Lead)*75.,0));
    }
    for(int i=0;i<Squad.Num();++i)
    {
        auto* Ally=Squad[i].Get();
        const double U=TideInsertion::Exit(T,i);
        Ally->SetActorHiddenInGame(U<=0);
        if(U<=0)continue;
        const FVector End(-180.-120.*(i/2),(i%2?1.:-1.)*(100.+45.*(i/2)),84);
        const FVector Door(-177,-212,167);
        const FVector Step(-145,-65,84);
        const FVector Point=U<.35 ? FMath::Lerp(Door,Step,U/.35) : FMath::Lerp(Step,End,(U-.35)/.65);
        Ally->SetActorLocationAndRotation(Clearing+Point,FRotator(0,U>=1 ? 0. : U<.35 ? 78. : (End-Step).Rotation().Yaw,0));
        Ally->Pose(Delta,U<1 ? 190 : 0,U>=1);
    }
    FVector Eye,Focus;
    if(T<5.7)
    {
        Eye=Body+FVector(1200.-T*68.,885.,290.-78.*T);
        Focus=Body+FVector(-105,0,121);
        Subtitle=TEXT("Park    Clearing ahead. No visual on Saltwater.");
    }
    else if(T<11.4)
    {
        Eye=Clearing+FVector(295.-32.*(T-5.7),350,98);
        Focus=Clearing+FVector(-190,-137,131);
        Subtitle=T<8.7 ? TEXT("Ward    Pairs out. Watch the tree line.") :
            TEXT("Park    Truck ruts on the east side. There's a logging spur off the road.");
    }
    else
    {
        const double Turn=Ease(T,12.,Duration);
        Eye=Clearing+FVector(-540,380.-340.*Turn,166);
        Focus=FMath::Lerp(Body+FVector(0,0,190),Clearing+FVector(610,0,145),Turn);
        Subtitle=TEXT("Ward    Follow the tracks or search the spur for a route map. Move out.");
    }
    ShotCamera->SetActorLocationAndRotation(Eye,(Focus-Eye).Rotation());
    ShotCamera->GetCameraComponent()->SetFieldOfView(T<5.7 ? 77 : 69);
    ShotCamera->GetCameraComponent()->bConstrainAspectRatio=false;
}

void AExpeditionGameMode::EndInsertion()
{
    if(RotorSound)RotorSound->Stop();
    if(Transport)Transport->Destroy();
    Transport=nullptr;
    RotorSound=nullptr;
    CabinDoor=nullptr;
    MainRotor=nullptr;
    TailRotor=nullptr;
    Muster();
}
