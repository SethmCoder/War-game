#include "ExpeditionGameMode.h"
#include "ExpeditionGameInstance.h"
#include "ExpeditionCharacter.h"
#include "ExpeditionScenery.h"
#include "ForestRules.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "ProceduralMeshComponent.h"

namespace
{
    using namespace TideForest;
    constexpr int Grid=16;
    constexpr double Step=Tile/Grid;
    // Match the two planar triangles used by collision, including across tile boundaries.
    double Ground(double X,double Y)
    {
        const double A=std::floor(X/Step)*Step,B=std::floor(Y/Step)*Step;
        const double U=(X-A)/Step,V=(Y-B)/Step;
        return U+V<=1 ? Height(A,B)*(1-U-V)+Height(A+Step,B)*U+Height(A,B+Step)*V :
            Height(A+Step,B+Step)*(U+V-1)+Height(A+Step,B)*(1-V)+Height(A,B+Step)*(1-U);
    }

    void Surface(AActor* Owner,FVector Origin,FIntPoint Cell,bool Road)
    {
        auto* Mesh=NewObject<UProceduralMeshComponent>(Owner);
        Owner->AddInstanceComponent(Mesh);
        if(!Road) Owner->SetRootComponent(Mesh);
        Mesh->RegisterComponent();
        Mesh->SetWorldLocation(Origin);
        Mesh->SetCollisionEnabled(Road?ECollisionEnabled::NoCollision:ECollisionEnabled::QueryAndPhysics);
        Mesh->SetCollisionResponseToAllChannels(ECR_Block);
        Mesh->bUseComplexAsSimpleCollision=true;
        TArray<FVector> Points,Normals;
        TArray<int32> Triangles;
        TArray<FVector2D> UV;
        TArray<FColor> Colors;
        TArray<FProcMeshTangent> Tangents;
        const int Width=Road?2:Grid+1;
        for(int I=0;I<=Grid;++I)
        for(int J=0;J<Width;++J)
        {
            const double X=Cell.X*Tile+Step*I;
            const double Y=Road?Trail(X)+(J?230.:-230.):Cell.Y*Tile+Step*J;
            Points.Add(FVector(X,Y,Road?-3.:Height(X,Y)));
            Normals.Add(FVector(Height(X-5,Y)-Height(X+5,Y),Height(X,Y-5)-Height(X,Y+5),10).GetSafeNormal());
            const double Slope=Road?(Trail(X+5)-Trail(X-5))*.1:0.;
            Tangents.Add(FProcMeshTangent(FVector(1,Slope,Road?0.:(Height(X+5,Y)-Height(X-5,Y))*.1).GetSafeNormal(),false));
            Colors.Add(FColor(uint8(Moisture(X,Y)*255.),0,0,255));
            UV.Add({X/400.,Road?double(J):Y/400.});
            if(I<Grid && J<Width-1)
            {
                const int N=I*Width+J;
                Triangles.Append({N,N+1,N+Width,N+1,N+Width+1,N+Width});
            }
        }
        Mesh->CreateMeshSection(0,Points,Triangles,Normals,UV,Colors,Tangents,!Road);
        const TCHAR* Path=Road?TEXT("/Game/Expedition/Shared/Scenery/Materials/M_muddy_tracks.M_muddy_tracks"):
            TEXT("/Game/Expedition/Shared/Scenery/Materials/M_forest_floor.M_forest_floor");
        if(auto* M=LoadObject<UMaterialInterface>(nullptr,Path))Mesh->SetMaterial(0,M);
    }

    // Temporary articulated silhouettes. Body and head both receive carbine traces.
    void AnimalBody(AActor* A,bool Boar,FVector At)
    {
        auto* Sphere=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
        auto Part=[&](FVector Offset,FVector Size,bool Leg=false)
        {
            auto* C=NewObject<UStaticMeshComponent>(A);
            A->AddInstanceComponent(C);
            C->SetupAttachment(A->GetRootComponent());
            C->SetAbsolute(false,false,true);
            C->SetStaticMesh(Sphere);
            C->SetRelativeLocation(Offset);
            C->SetWorldScale3D(Size/100.);
            C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
            C->SetCollisionResponseToAllChannels(ECR_Ignore);
            C->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
            if(Leg)C->ComponentTags.Add("Stride");
            C->RegisterComponent();
            if(auto* M=C->CreateDynamicMaterialInstance(0))
                M->SetVectorParameterValue(TEXT("Color"),Boar?FLinearColor(.12,.075,.04):FLinearColor(.42,.22,.08));
        };
        auto* Root=NewObject<USceneComponent>(A);
        A->AddInstanceComponent(Root);
        A->SetRootComponent(Root);
        Root->RegisterComponent();
        A->SetActorLocation(At);
        Part({0,0,0},{116,Boar?55.:38.,58});
        Part({57,0,Boar?0.:39.},{54,32,34});
        if(!Boar)Part({39,0,23},{27,26,59});
        for(double Sign:{-1.,1.})
        {
            Part({48,Sign*12,Boar?17.:60.},{9,7,18});
            for(double End:{-1.,1.})
                Part({End*33,Sign*13,Boar?-28.:-42.},{11,10,Boar?44.:68.},true);
        }
    }
}

void AExpeditionGameMode::BuildGrove(FIntPoint Cell)
{
    using namespace TideForest;
    auto* Grove=GetWorld()->SpawnActor<AActor>();
    Woods.Add(Cell,Grove);
    Surface(Grove,Landing,Cell,false);
    if(Cell.Y==0 && Cell.X<0 && Cell.X>=-21)Surface(Grove,Landing,Cell,true);
    FExpeditionScenery Plants(Grove,Landing);
    FRandomStream R(int32(uint32(Cell.X)*73856093u ^ uint32(Cell.Y)*19349663u ^ 517u));
    for(int I=0;I<135;++I)
    {
        const double X=(Cell.X+R.FRand())*Tile,Y=(Cell.Y+R.FRand())*Tile;
        if((X>-950 && X<5400 && std::abs(Y)<2000) || std::hypot(X-Drop,Y)<1700 ||
           (X>Drop && X<0 && std::abs(Y-Trail(X))<330))continue;
        bool Clearing=false;
        for(const auto& Post:Sites)
            if(std::abs(X-Post.X)<490 && std::abs(Y-Post.Y)<590){Clearing=true;break;}
        if(Clearing)continue;
        const FVector Foot(X,Y,Ground(X,Y)-8);
        const double Scale=.85+R.FRand()*.8;
        const double Density=.5+.25*std::sin(X/4600.)+.25*std::cos(Y/5400.);
        if(I<22+Density*40)
        {
            if(Plants.Place(FString::Printf(TEXT("island_tree_0%d"),1+I%3),Foot,R.FRand()*360,Scale))
            {
                auto* Trunk=NewObject<UBoxComponent>(Grove);
                Grove->AddInstanceComponent(Trunk);
                Trunk->SetBoxExtent({19*Scale,19*Scale,210});
                Trunk->SetWorldLocation(Landing+Foot+FVector(0,0,210));
                Trunk->SetCollisionProfileName(TEXT("BlockAllDynamic"));
                Trunk->RegisterComponent();
            }
        }
        else if(I%23==0 && std::abs(Y-Trail(X))>700)
            Plants.Place(I%3?TEXT("rock_moss_set_01_0"):TEXT("rock_moss_set_01_3"),Foot-FVector(0,0,13),R.FRand()*360,Scale*.46);
        else Plants.Place(I%2?TEXT("fern_02_0"):TEXT("fern_02_2"),Foot,R.FRand()*360,Scale);
    }
    // Intermittent trail encounters plus roaming wildlife away from the main route.
    const bool Route=Cell.Y==0 && Cell.X< -1 && Cell.X>=-20 && Cell.X%4==0;
    if(!Route && R.FRand()>.24f)return;
    const double X=(Cell.X+.5)*Tile,Y=Route?Trail(X)+180:(Cell.Y+.5)*Tile;
    if(std::hypot(X,Y)<8000 || std::hypot(X-Drop,Y)<2000)return;
    const FName Id(*FString::Printf(TEXT("BT.Wild.%d.%d"),Cell.X,Cell.Y));
    if(GetGameInstance<UExpeditionGameInstance>()->CompletedObjectives.Contains(Id))return;
    const bool Boar=Route?Cell.X%8==0:R.FRand()<.3f;
    auto* A=GetWorld()->SpawnActor<AActor>();
    A->SetOwner(Grove);
    A->Tags.Add(Id);
    if(Boar)A->Tags.Add("Boar");
    AnimalBody(A,Boar,Landing+FVector(X,Y,Ground(X,Y)+(Boar?50:76)));
    Animals.Add(A);
}

void AExpeditionGameMode::ResetAnimals()
{
    for(AActor* A:Animals) A->Destroy();
    Animals.Reset();
    for(auto& Pair:Woods)Pair.Value->Destroy();
    Woods.Reset();
    ForestCenter=FIntPoint(MAX_int32,MAX_int32);
    BiteDelay=0;
}

void AExpeditionGameMode::StreamForest(FVector Position)
{
    using namespace TideForest;
    const FIntPoint Center(FMath::FloorToInt(Position.X/Tile),FMath::FloorToInt(Position.Y/Tile));
    if(Center==ForestCenter)return;
    ForestCenter=Center;
    for(auto It=Woods.CreateIterator();It;++It)
    {
        const auto D=It.Key()-Center;
        if(FMath::Abs(D.X)<=2 && FMath::Abs(D.Y)<=2)continue;
        for(int I=Animals.Num()-1;I>=0;--I)
            if(Animals[I]->GetOwner()==It.Value().Get()){Animals[I]->Destroy();Animals.RemoveAtSwap(I);}
        It.Value()->Destroy();
        It.RemoveCurrent();
    }
    for(int X=-2;X<=2;++X)
    for(int Y=-2;Y<=2;++Y)
    {
        const FIntPoint Cell=Center+FIntPoint(X,Y);
        if(!Woods.Contains(Cell))BuildGrove(Cell);
    }
}

bool AExpeditionGameMode::HitWildlife(AActor* A)
{
    if(!A || !Animals.Contains(A))return false;
    GetGameInstance<UExpeditionGameInstance>()->CompletedObjectives.AddUnique(A->Tags[0]);
    Animals.RemoveSingleSwap(A);
    A->Destroy();
    Notify(TEXT("Wildlife down"));
    return true;
}

void AExpeditionGameMode::WildlifeTick(float Delta,AExpeditionCharacter* Player)
{
    using namespace TideForest;
    BiteDelay-=Delta;
    const FVector Here=Player->GetActorLocation()-Landing;
    if(Here.Z< -1000 || Compound(Here.X,Here.Y))return;
    for(AActor* A:Animals)
    {
        FVector At=A->GetActorLocation()-Landing;
        const FVector Gap=Here-At;
        const double Range=Gap.Size2D();
        if(Range>4000)continue;
        const bool Boar=A->ActorHasTag("Boar");
        const bool Quiet=Player->bIsCrouched && Player->GetVelocity().Size2D()<230;
        const auto Mode=React(Boar,Gunshot,Range,Quiet && !A->ActorHasTag("Charging"));
        if(Mode==Response::Charge && !A->ActorHasTag("Charging"))
        {
            A->Tags.Add("Charging");
            Notify(TEXT("Boar charging    /    Break away or fire"));
        }
        if(Range>1650)A->Tags.Remove("Charging");
        if(!Boar && Mode==Response::Flee && !A->ActorHasTag("Spooked"))
        {
            A->Tags.Add("Spooked");
            Notify(TEXT("Park    Deer in the brush. Stay low to slip past boars."));
        }
        if(Mode==Response::Rest)continue;
        if(Mode==Response::Bite)
        {
            if(BiteDelay<=0)
            {
                Player->Health-=5;
                BiteDelay=2;
                Notify(TEXT("Boar strike    /    Back away or fire"));
            }
            continue;
        }
        const FVector Dir=Gap.GetSafeNormal2D()*(Mode==Response::Charge?1.:-1.);
        At+=Dir*Delta*(Boar?510.:670.);
        At.Z=Ground(At.X,At.Y)+(Boar?50:76);
        FCollisionQueryParams Query(NAME_None,false,A);
        Query.AddIgnoredActor(Player);
        if(GetWorld()->LineTraceTestByChannel(A->GetActorLocation(),At+Landing,ECC_Visibility,Query))continue;
        A->SetActorLocationAndRotation(At+Landing,Dir.Rotation());
        TInlineComponentArray<UStaticMeshComponent*> Parts(A);
        for(auto* C:Parts)if(C->ComponentHasTag("Stride"))
        {
            const auto Offset=C->GetRelativeLocation();
            C->SetRelativeRotation(FRotator(30*FMath::Sin(Clock*15)*(Offset.X*Offset.Y>0?1:-1),0,0));
        }
    }
}
