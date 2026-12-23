#include "ExpeditionPlayerController.h"
#include "ExpeditionGameMode.h"
#include "ArchiveGuard.h"
#include "Engine/PointLight.h"
#include "Components/LightComponent.h"
#include "ExpeditionGameInstance.h"
#include "ExpeditionCharacter.h"
#include "Camera/CameraActor.h"
#include "Camera/PlayerCameraManager.h"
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
    if (Next==RaidCombat::Scene::Blast && BurstLight)
    {
        BurstLight->SetActorLocation(Hale->GetActorLocation()+FVector(50,45,100));
        BurstLight->GetLightComponent()->SetIntensity(85000);
    }
    Direct(0);
    if (Next==RaidCombat::Scene::Extraction) PlayExtractionTrack(Hale->GetActorLocation()+FVector(0,0,36));
    if (Next==RaidCombat::Scene::Sailing) PlayExtractionTrack(RegionOrigin()+FVector(490,0,102));
    PC->SetViewTargetWithBlend(ShotCamera,.28f,VTBlend_Cubic);
}

void AExpeditionGameMode::FinishScene()
{
    if (ShotLeft>0) { EndCityShot(); return; }
    if (!InScene()) return;
    auto* PC = UGameplayStatics::GetPlayerController(this,0);
    if (Sequence == RaidCombat::Scene::Contact) DeployGuards();
    const auto Previous = Sequence;
    // Firsthand scenes count only after the last line. Skips retain a shorter recollection.
    if(Elapsed>=RaidCombat::Duration(Previous) &&
       (Previous==RaidCombat::Scene::Blast || Previous==RaidCombat::Scene::Selection))
    {
        auto& R=GetGameInstance<UExpeditionGameInstance>()->Records;
        R.Recollections.Add(FName(Previous==RaidCombat::Scene::Blast?"A2":"B1"),5);
        Checkpoint();
    }
    if (Previous==RaidCombat::Scene::Extraction || Previous==RaidCombat::Scene::Sailing) StopExtractionTrack();
    if (Previous==RaidCombat::Scene::Blast && BurstLight) BurstLight->GetLightComponent()->SetIntensity(0);
    Sequence = RaidCombat::Scene::Gameplay;
    if (Previous==RaidCombat::Scene::Recollection) ClearMemory();
    if (Previous==RaidCombat::Scene::Reel || Previous==RaidCombat::Scene::Recall)
    {
        ShotCamera->GetCameraComponent()->PostProcessSettings.bOverride_ColorSaturation=false;
        SyncComplex();
    }
    if (Previous == RaidCombat::Scene::Extraction) { EnterStaging(false); return; }
    if (Previous == RaidCombat::Scene::WhiteRain) Arrive(true);
    Subtitle.Empty();
    if (!PC || !PC->GetPawn()) return;
    PC->GetPawn()->EnableInput(PC);
    if (Previous==RaidCombat::Scene::WhiteRain || Previous==RaidCombat::Scene::Extraction)
    {
        PC->SetViewTarget(PC->GetPawn());
        if (PC->PlayerCameraManager)
            PC->PlayerCameraManager->StartCameraFade(1,0,1.25f,FLinearColor::Black,false,false);
    }
    else PC->SetViewTargetWithBlend(PC->GetPawn(),.35f,VTBlend_Cubic,0,true);
    if (Previous==RaidCombat::Scene::Withdrawal) { if (auto* Controller=Cast<AExpeditionPlayerController>(PC)) Controller->ShowPanel("Title"); return; }
    if (Previous==RaidCombat::Scene::Narrows) { if(auto* Controller=Cast<AExpeditionPlayerController>(PC)) Controller->ShowPanel("Title"); return; }
    if (Previous==RaidCombat::Scene::Aftermath)
        if (auto* Controller=Cast<AExpeditionPlayerController>(PC)) Controller->ShowPanel("Title");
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
    if (Sequence==RaidCombat::Scene::Recollection) { DirectMemory(Elapsed); return; }
    if (Sequence == RaidCombat::Scene::Contact)
    {
        if (T<3.8)
        {
            Frame({245,135-32*T,170},{-140,-24,115},66);
            Subtitle=TEXT("Voss    Saltwater Archive. Confirm the transfer, Captain. No detours this time.");
        }
        else if (T<7.6)
        {
            Frame({-230,156,170},{-320,-20,131},64);
            Subtitle=TEXT("Arlen    Same split as the quay? Reyes and Bell with us, Park on the flank?");
        }
        else
        {
            Frame({160,100-13*(T-8),165},{0,0,135},46);
            Subtitle=TEXT("Ward    You know the drill. Shaw, Cole, cover Moss. Nobody crosses blind.");
        }
    }
    else if (Sequence == RaidCombat::Scene::Dossier)
    {
        const FVector Reader=Hale->GetActorLocation()-Landing;
        if (T<3.4)
        {
            Frame({4260,180-18*T,208},Reader+FVector(0,0,32),55);
            Subtitle=TEXT("Ward    Same seal. Namarra. They're drawing power from something outside the grid.");
        }
        else if (T<6.6)
        {
            Frame({3820,-224,190},{4020,-560,105},42);
            Subtitle=TEXT("Voss    Your orders were shipping records. Leave the research.");
        }
        else
        {
            Frame({3980,125,165},Reader+FVector(0,0,43),45);
            Subtitle=TEXT("Ward    It's on the same page, Commander. I'm bringing the whole thing.");
        }
    }
    else if (Sequence == RaidCombat::Scene::Blast)
    {
        const FVector Here=Hale->GetActorLocation()-Landing;
        if (BurstLight) BurstLight->GetLightComponent()->SetIntensity(85000*FMath::Max(0.,1.-T*3));
        if (T<1.4)
        {
            Frame(Here+FVector(116,60,70+12*FMath::Sin(T*36)),Here+FVector(0,0,42),65);
            ShotCamera->AddActorLocalRotation(FRotator(0,0,28*T));
        }
        else
        {
            Frame(Here+FVector(-120,60,4+T*6),Here+FVector(0,0,47),44);
            ShotCamera->AddActorLocalRotation(FRotator(0,0,39-5.5*T));
        }
        Subtitle=T<2.8 ? TEXT("Moss    Blast at the door! Captain, you hit the frame. Can you hear me?") :
            T<4.8 ? TEXT("Ward    When did we clear the lab?") :
            TEXT("Moss    You called it in twice. Fall back to the pad.");
    }
    else if (Sequence==RaidCombat::Scene::Selection)
    {
        const FVector Office(15000,0,0);
        if (T<5 || (T>=10 && T<15)) Frame(Office+FVector(-535,-475,155),Office+FVector(-740,-665,127),48);
        else Frame(Office+FVector(490,-635,150+T),Office+FVector(335,-930,128),44);
        Subtitle=T<5 ? TEXT("Serrano    Ward as my deputy? He ignored recall on the estuary survey.") :
            T<10 ? TEXT("Voss    His fireteam stayed for two missing scouts. He brought both home.") :
            T<15 ? TEXT("Serrano    And missed the tide. We spent a night exposed. I need him to call it in.") :
            T<19 ? TEXT("Voss    He mapped both approaches under fire. He'll question you. Listen.") :
            TEXT("Serrano    Agreed. Fourteen aboard. I hold field command.");
    }
    else if (Sequence==RaidCombat::Scene::Sailing)
    {
        const FVector Base=RegionOrigin()-Landing;
        if (!ExtractionPlayer) Frame(Base+FVector(-1460+166*T,620,360-12*T),Base+FVector(490,0,102),62);
        Subtitle=T<4 ? TEXT("Serrano    Locate the site. Identify the operators and trace their supply line.") :
            TEXT("Nadir    Passive readings only. Nobody connects a power source.");
    }
    else if (!JointSites.IsEmpty()) JointShot(T);
    else if (BuiltZone==SeaRoute::Desert) DesertShot(T);
    else if (BuiltZone==SeaRoute::Complex) ComplexShot(T);
    else if (Sequence == RaidCombat::Scene::WhiteRain) Ambush(Before,Elapsed);
    else
    {
        const FVector Pad = Hale->GetActorLocation()-Landing;
        if (!ExtractionPlayer) Frame({-430,370,170+32*T},Pad,60);
        Subtitle=T<3 ? TEXT("Ward    Routing copy secure. I lost a few seconds at the door.") :
            T<6 ? TEXT("Voss    Get him to medical. We still don't know what powered those trials.") :
            TEXT("Voss    Prepare a reconnaissance request for Namarra. Fourteen personnel.");
    }
    if (Elapsed >= RaidCombat::Duration(Sequence)) FinishScene();
}
