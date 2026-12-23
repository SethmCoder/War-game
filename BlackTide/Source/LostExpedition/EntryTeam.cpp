#include "ExpeditionGameMode.h"
#include "ArchiveGuard.h"
#include "ForestRules.h"
#include "BlackTideRules.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ExpeditionCharacter.h"
#include "ExpeditionGameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

namespace
{
    FName Casualty(int Index,bool Down)
    {
        return FName(*FString::Printf(TEXT("BT.Detail.%d.%s"),Index,Down ? TEXT("Down") : TEXT("Hit")));
    }

    void Outfit(AArchiveGuard* Ally,int Index)
    {
        if (Ally->ActorHasTag("BT.Uniform")) return;
        Ally->Tags.Add("BT.Uniform");
        const int RGB=BlackTide::Team[Index].Color;
        const auto Color=FLinearColor::FromSRGBColor(FColor(uint8(RGB>>16),uint8(RGB>>8),uint8(RGB)));
        auto Add=[&](FVector Pos,FVector Size,FLinearColor Tint)
        {
            auto* Piece=NewObject<UStaticMeshComponent>(Ally);
            Piece->SetupAttachment(Ally->GetRootComponent());
            Piece->SetMobility(EComponentMobility::Movable);
            Piece->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
            Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Piece->SetRelativeLocation(Pos);
            Piece->SetRelativeScale3D(Size/100.);
            Ally->AddInstanceComponent(Piece);
            Piece->RegisterComponent();
            if (auto* M=Piece->CreateDynamicMaterialInstance(0)) M->SetVectorParameterValue("Color",Tint);
        };
        Add({0,0,70},{27,30,5},Color);
        Add({-21,0,20},{14,35,Index==5 ? 54. : 36.},Color);
        if (Index==0)
        {
            Add({-29,0,20},{2,19,6},FLinearColor::White);
            Add({-29,0,20},{2,6,19},FLinearColor::White);
        }
        if (Index==4) Add({-23,12,60},{2,2,66},FLinearColor::Black);
        if (Index==2 || Index==5) Add({0,-25,4},{21,12,18},Color);
        if (Index==3 || Index==6) Add({15,0,65},{8,29,10},FLinearColor::Black);
    }

    FVector YardPost(int Index,float X,bool Open);
    FVector TeamPost(int Index,FVector Local,bool Open)
    {
        const double X=Local.X;
        if(Local.Z < -1000)
            return FVector(FMath::Clamp(X-170.-95.*(Index/2),615.,4800.),(Index%2?1.:-1.)*105.,-1910);
        if(!TideForest::Compound(X,Local.Y))
        {
            const double L=X-180.-120.*(Index/2);
            const double Y=Local.Y+(Index%2?1.:-1.)*(100.+45.*(Index/2));
            return FVector(L,Y,TideForest::Height(L,Y)+90);
        }
        return YardPost(Index,X,Open);
    }
    FVector YardPost(int Index,float X,bool Open)
    {
        if (Index<3)
            return FVector(TideTeam::Line(X,Index,Open),Index==1 ? 82 : -82,90);
        // Recon and support pairs watch the flanks without entering the scanner lane.
        return FVector(Index<5 ? 300 : 1170,Index%2 ? -790 : 790,90);
    }
}

void AExpeditionGameMode::Muster()
{
    Orders={};
    auto* State=GetGameInstance<UExpeditionGameInstance>();
    Orders.Hold=State->CompletedObjectives.Contains("BT.Hold");
    const auto* Hale=UGameplayStatics::GetPlayerPawn(this,0);
    const FVector Local=Hale ? Hale->GetActorLocation()-Landing : FVector::ZeroVector;
    for (int i=0;i<Squad.Num();++i)
    {
        auto* Ally=Squad[i].Get();
        Ally->Deploy(NAME_None,Landing+TeamPost(i,Local,State->CompletedObjectives.Contains("BT.Access")),0,1,false);
        Outfit(Ally,i);
        if (State->CompletedObjectives.Contains(Casualty(i,true))) Ally->Brain.Hit(100);
        else if (State->CompletedObjectives.Contains(Casualty(i,false))) Ally->Brain.Hit(50);
        Ally->SetActorRotation(FRotator::ZeroRotator);
        Ally->SetActorEnableCollision(false);
        Ally->SetActorHiddenInGame(RaidOver);
    }
}

void AExpeditionGameMode::CommandSquad()
{

    if (RaidOver || InScene()) return;
    Orders.Hold=!Orders.Hold;
    auto& Done=GetGameInstance<UExpeditionGameInstance>()->CompletedObjectives;
    if (Orders.Hold) Done.AddUnique("BT.Hold");
    else Done.Remove("BT.Hold");
    if (Squad[1]->Brain.State==RaidCombat::Mode::Down)
    {
        Feedback=Orders.Hold ? TEXT("Ward    Hold here.") : TEXT("Ward    On me.");
        return;
    }
    Feedback=Orders.Hold ? TEXT("Arlen    Holding here. We'll cover the lane.") :
        TEXT("Arlen    Moving up behind you.");
}

void AExpeditionGameMode::SquadTick(float Delta,AExpeditionCharacter* Hale)
{
    Orders.Update(Delta);
    auto* State=GetGameInstance<UExpeditionGameInstance>();
    const FVector Here=Hale->GetActorLocation();
    const float X=Here.X-Landing.X;
    const bool Open=State->CompletedObjectives.Contains("BT.Access");
    auto Report=[&](int Slot,FName Flag,const TCHAR* Line)
    {
        if (Squad[Slot]->Brain.State==RaidCombat::Mode::Down || State->CompletedObjectives.Contains(Flag)) return;
        State->CompletedObjectives.Add(Flag);
        Notify(Line);
    };
    if (X>1480 && !Open && TideForest::Compound(X,Here.Y-Landing.Y)) Report(5,"BT.Stacks",TEXT("Shaw    I've got the stacks. Keep the lane clear and I can cover you."));
    if (X<2300 && State->CompletedObjectives.Contains("BT.Concussion"))
        Report(6,"BT.Pad",TEXT("Cole    Pad secure. Same way back, Captain. Keep coming west."));
    const int Start=Orders.NextShooter;
    for (int Slot=0;Slot<Squad.Num();++Slot)
    {
        const int i=(Slot+Start)%Squad.Num();
        auto* Ally=Squad[i].Get();
        if (Ally->Brain.State==RaidCombat::Mode::Down) { Ally->Pose(Delta,0,false); continue; }
        const FVector To=Landing+TeamPost(i,Here-Landing,Open)-Ally->GetActorLocation();
        float Speed=0;
        if (!Orders.Hold && To.Size2D()>6)
        {
            const FVector Step=To.GetClampedToMaxSize(760*Delta);
            Ally->AddActorWorldOffset(Step);
            Ally->SetActorRotation(Step.Rotation());
            Speed=Step.Size2D()/FMath::Max(Delta,.001f);
        }
        bool Firing=false;
        if (Orders.Cooldown<=0)
        {
            for (AArchiveGuard* Guard : Guards)
            {
                if (Guard->Brain.State!=RaidCombat::Mode::Recover) continue;
                const FVector Target=Guard->GetActorLocation()+FVector(0,0,26);
                const FVector Eye=Ally->GetActorLocation()+FVector(0,0,26);
                const FVector Gap=Target-Eye;
                if (Gap.Size()>2250) continue;
                FCollisionQueryParams Params(NAME_None,false,Ally);
                Params.AddIgnoredActor(Guard);
                const bool Clear=!GetWorld()->LineTraceTestByChannel(Eye,Target,ECC_Visibility,Params)
                    && FMath::PointDistToSegment(Here,Eye,Target)>85;
                if (!Orders.Support(Guard->Senses.Confirmed,Clear,Gap.Size())) continue;
                Ally->SetActorRotation(Gap.Rotation());
                Ally->Pose(0,0,true);
                RaidTracer(GetWorld(),Ally->Muzzle(),Target);
                Guard->Strike(24);
                Feedback=FString(UTF8_TO_TCHAR(BlackTide::Team[i].Name))+
                    (Gap.Y<0 ? TEXT("    Contact on the left!") : TEXT("    Contact on the right!"));
                Firing=true;
                break;
            }
        }
        Ally->Pose(Delta,Speed,Firing);
    }
    if (Squad[0]->Brain.State==RaidCombat::Mode::Down) return;
    const FVector Medic=Squad[0]->GetActorLocation()+FVector(0,0,35);
    const bool Near=FVector::Dist2D(Here,Medic)<260 &&
        !GetWorld()->LineTraceTestByChannel(Medic,Here,ECC_Visibility,FCollisionQueryParams(NAME_None,false,Hale));
    const bool Safe=!UnderAim && Suspicion<.3f && Exposure==0 && Hale->GetVelocity().Size2D()<25;
    if (Orders.Treat(Delta,Hale->Health,Near,Safe,State->CompletedObjectives.Contains("BT.Treated")))
    {
        Hale->RestoreHealth(35);
        State->CompletedObjectives.AddUnique("BT.Treated");
        Feedback=TEXT("Medic    Dressing on. That's the last one.");
    }
}

// A confirmed burst can switch to an exposed soldier closer in the same firing arc.
bool AExpeditionGameMode::EngageDetail(AArchiveGuard* Shooter,FVector Target)
{
    if (RaidOver || !Guards.Contains(Shooter)) return false;
    const FVector Start=Shooter->Muzzle();
    double Nearest=FVector::Dist(Start,Target);
    int Victim=INDEX_NONE;
    for (int i=0;i<Squad.Num();++i)
    {
        const auto* Ally=Squad[i].Get();
        if (Ally->IsHidden() || Ally->Brain.State==RaidCombat::Mode::Down) continue;
        const FVector Chest=Ally->GetActorLocation()+FVector(0,0,24);
        const FVector Gap=Chest-Start;
        if (Gap.Size()>=Nearest || FVector::DotProduct(Gap.GetSafeNormal(),(Target-Start).GetSafeNormal())<.84) continue;
        if (GetWorld()->LineTraceTestByChannel(Start,Chest,ECC_Visibility,FCollisionQueryParams(NAME_None,false,Shooter))) continue;
        Nearest=Gap.Size();
        Victim=i;
    }
    if (Victim==INDEX_NONE) return false;
    auto* Ally=Squad[Victim].Get();
    const FVector Hit=Ally->GetActorLocation()+FVector(0,0,24);
    Shooter->SetActorRotation((Hit-Start).Rotation());
    RaidTracer(GetWorld(),Start,Hit);
    Ally->Brain.Hit(50);
    const bool Down=Ally->Brain.State==RaidCombat::Mode::Down;
    GetGameInstance<UExpeditionGameInstance>()->CompletedObjectives.AddUnique(Casualty(Victim,Down));
    Notify(FString(UTF8_TO_TCHAR(BlackTide::Team[Victim].Name))+(Down ? TEXT(" down") : TEXT(" wounded")));
    return true;
}
