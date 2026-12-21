#include "ExpeditionGameMode.h"
#include "ArchiveGuard.h"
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
    if (Sequence == RaidCombat::Scene::Contact) DeployGuards();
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
            Frame({FMath::Clamp(Close.X,3510.,5050.),Close.Y,193},Reader+FVector(0,0,45),50);
            Subtitle = TEXT("Ward    Namarra. Six islands. Weapons trials under naval clearance.");
        }
        else
        {
            Frame({3670,120,235-10*T},{2200,0,95},62);
            Subtitle = TEXT("Radio    Copy the transit order. Get back to the landing zone.");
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
