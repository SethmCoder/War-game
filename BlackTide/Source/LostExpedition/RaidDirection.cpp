#include "ExpeditionGameMode.h"
#include "ArchiveGuard.h"
#include "ForestRules.h"
#include "ExpeditionGameInstance.h"
#include "ExpeditionCharacter.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"

void AExpeditionGameMode::DeployGuards()
{
    // Each post has a clear lateral lane between the stacks or inside the door.
    const auto& Done = GetGameInstance<UExpeditionGameInstance>()->CompletedObjectives;
    auto Post = [&](int Index,FName Key,FVector Start,float Span,float Windup)
    {
        Guards[Index]->Deploy(Key,Landing+Start,Span,Windup,Done.Contains(Key));
    };
    Post(0,"BT.Sentry",{1350,-350,90},700,1.15f);
    Post(1,"BT.Yard",{2210,0,90},1150,.9f);
    Post(3,"BT.Lobby",{4520,0,90},310,.8f);
    Post(4,"BT.DetailA",{1580,0,-1910},390,.97f);
    Post(5,"BT.DetailB",{2470,0,-1910},370,.82f);
    Post(6,"BT.DetailC",{3180,0,-1910},340,.76f);
    Post(7,"BT.Scout",{1750,520,90},195,1.25f);
    Post(8,"BT.Check",{2700,430,90},190,1.1f);
    Post(9,"BT.Reserve",{3880,420,90},170,1.05f);
    Post(10,"BT.RelayWatch",{1050,-220,-1910},150,1.1f);
    Post(11,"BT.PumpWatch",{2280,-300,-1910},200,1.05f);
    Post(12,"BT.CipherWatch",{3410,355,-1910},165,1.05f);
    Post(13,"BT.Inner1",{4050,-265,-1910},220,.9f);
    Post(14,"BT.Inner2",{4620,230,-1910},170,1.1f);
    Post(15,"BT.Inner3",{5540,0,-1910},380,.94f);
    Post(16,"BT.Inner4",{6180,-250,-1910},160,1.15f);
    Post(17,"BT.Inner5",{7100,0,-1910},420,.88f);
    Post(2,"BT.Watch",{4080,0,90},580,.72f);
}

void AExpeditionGameMode::BeginScene(RaidCombat::Scene Next)
{
    auto* PC = UGameplayStatics::GetPlayerController(this,0);
    auto* Hale = PC ? Cast<AExpeditionCharacter>(PC->GetPawn()) : nullptr;
    if (!ShotCamera || !Hale) return;
    Hale->ResetAction();
    Hale->GetCharacterMovement()->StopMovementImmediately();
    Hale->DisableInput(PC);
    UnderAim = Gunshot = false;
    Sequence = Next;
    Elapsed = 0;
    Direct(0);
    PC->SetViewTargetWithBlend(ShotCamera,.28f,VTBlend_Cubic);
}

void AExpeditionGameMode::FinishScene()
{
    if (!InScene()) return;
    auto* PC = UGameplayStatics::GetPlayerController(this,0);
    if (Sequence == RaidCombat::Scene::Contact)
    {
        InsertionTruck->SetActorHiddenInGame(true);
        DeployGuards();
    }
    Sequence = RaidCombat::Scene::Gameplay;
    Subtitle.Empty();
    if (!PC || !PC->GetPawn()) return;
    PC->GetPawn()->EnableInput(PC);
    PC->SetViewTargetWithBlend(PC->GetPawn(),.35f,VTBlend_Cubic,0,true);
}

void AExpeditionGameMode::Direct(float Delta)
{
    auto* Hale = Cast<AExpeditionCharacter>(UGameplayStatics::GetPlayerPawn(this,0));
    if (!Hale) { FinishScene(); return; }
    const float Before = Elapsed;
    Elapsed += Delta;
    const double T = Elapsed;
    auto Frame = [&](FVector From,FVector To,float Lens)
    {
        ShotCamera->SetActorLocationAndRotation(Landing+From,(To-From).Rotation());
        ShotCamera->GetCameraComponent()->SetFieldOfView(Lens);
        ShotCamera->GetCameraComponent()->bConstrainAspectRatio = false;
    };
    if (Sequence == RaidCombat::Scene::Contact)
    {
        if(Hale->GetActorLocation().X-Landing.X<-10000)
        {
            const FVector DZ(TideForest::Drop,0,0);
            InsertionTruck->SetActorLocation(Landing+DZ+FVector(-330-25*T*T,-425,119));
            if(T<2.4)Frame(DZ+FVector(260,340,520-65*T),DZ+FVector(-270,-190,95),70);
            else Frame(DZ+FVector(-580+60*T,370-65*T,700-95*T),DZ+FVector(140,0,80),65);
            Subtitle=T<2.5?TEXT("Park    Eight on the ground. Tracks east of the clearing."):
                TEXT("Ward    Follow the service trail. Find Saltwater.");
        }
        else
        {
        auto* Sentry = Guards[0].Get();
        const FVector Cover(525,-260,122);
        if (T < 2)
        {
            Sentry->Advance(Delta,Hale,false,true);
            Frame({1040,260-80*T,178},Sentry->GetActorLocation()-Landing+FVector(0,0,32),48);
            Subtitle = TEXT("Radio    Patrol crossing the yard. Stay low.");
        }
        else
        {
            const FVector Post = Sentry->GetActorLocation()-Landing;
            Sentry->SetActorRotation(FRotator(0,(Cover-Post).Rotation().Yaw,0));
            Sentry->Pose(Delta,0,true);
            for (int Shot = RaidCombat::Burst(Before,Elapsed); Shot > 0; --Shot)
                RaidTracer(GetWorld(),Sentry->Muzzle(),Landing+Cover+FVector(0,55*FMath::Sin(19*T+Shot),0));
            if (T<3.3) Frame(Post+FVector(175,-120,90),Cover,58);
            else Frame({250,-40,80+8*T},Cover,62);
            Subtitle = TEXT("Ward    Contact left! Arlen, keep the rear pair together.");
        }
    }
    }
    else if(Sequence==RaidCombat::Scene::Blast)
    {
        const FVector Head=Hale->GetActorLocation()-Landing+FVector(0,0,54);
        const double Shock=FMath::Exp(-T*1.1);
        Frame(Head+FVector(95,80+Shock*FMath::Sin(T*21)*45,35+Shock*35),Head,48+Shock*28);
        ShotCamera->AddActorLocalRotation(FRotator(0,0,Shock*FMath::Sin(T*15)*17));
        Subtitle=T<2.2?TEXT("Moss    Ward! You hit the doorframe. Look at me.") :
            T<4.5?TEXT("Ward    I gave the all clear. Why did I hear it twice?") :
            TEXT("Reyes    Stay with me, Captain. Follow my voice.");
    }
    else if (Sequence == RaidCombat::Scene::Dossier)
    {
        if (T<2.6)
        {
            const FVector Reader = Hale->GetActorLocation()-Landing;
            const FVector Side = Hale->GetActorRightVector();
            // Stay inside the archive, facing Hale over the file stand.
            const FVector Close = Reader + Hale->GetActorForwardVector()*165 + Side*(85-22*T);
            Frame({FMath::Clamp(Close.X,3510.,5050.),Close.Y,TideForest::Depth+193},Reader+FVector(0,0,45),50);
            Subtitle = TEXT("Ward    Namarra. Six islands. Weapons trials under naval clearance.");
        }
        else
        {
            Frame({3850,120,-1765-10*T},{4420,0,-1905},62);
            Subtitle = TEXT("Radio    Copy the transit order. Ride the lift back to the extraction pad.");
        }
    }
    else
    {
        const FVector Pad = Hale->GetActorLocation()-Landing;
        Frame({-430,370,170+95*T},Pad,60);
        Subtitle = TEXT("Ward    Archive secured. Get this to headquarters.");
    }
    if (Elapsed >= RaidCombat::Duration(Sequence)) FinishScene();
}
