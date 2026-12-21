#include "ExpeditionGameMode.h"
#include "ArchiveGuard.h"
#include "ExpeditionCharacter.h"
#include "ExpeditionGameInstance.h"
#include "IslandRules.h"
#include "Namarra.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "Engine/PointLight.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/LightComponent.h"

FVector AExpeditionGameMode::RegionOrigin() const
{
    return Landing + FVector(!RaidOver ? 0 : AtFort ? Island::Fort : Island::Shore,0,0);
}

FString AExpeditionGameMode::IslandTask(FVector& Goal) const
{
    const auto& Taken = GetGameInstance<UExpeditionGameInstance>()->CollectedPickups;
    const auto Step = Island::Next(AtFort,Taken.Contains("FA.Blade"),Taken.Contains("FA.Kit"),
        Taken.Contains("FA.Plan"),Taken.Contains("FA.Fuse"),Taken.Contains("FA.Radio"),Taken.Contains("FA.Relay"));
    const auto& Site = Island::Sites[static_cast<int>(Step)];
    Goal = RegionOrigin()+FVector(Site.X,Site.Y,115);
    if (Step==Island::Goal::Clear && GetGameInstance<UExpeditionGameInstance>()->CompletedObjectives.Contains("FA.Return"))
        return PortTask(Goal);
    return FString(UTF8_TO_TCHAR(Site.Task));
}

void AExpeditionGameMode::RestoreIsland()
{
    auto* State = GetGameInstance<UExpeditionGameInstance>();
    const auto& Found = State->CollectedPickups;
    KnownItems = Found.Num();
    Suspicion = 0;
    Sight={};
    UnderAim = false;
    Rain->SetVisibility(false);
    BurstLight->GetLightComponent()->SetIntensity(0);
    AtFort = State->CompletedObjectives.Contains("FA.Awake");
    SyncStaging();
    ApplyFortLighting();
    SyncPort();
    PrisonGuard->Deploy("PK.Watch",Landing+FVector(Island::Fort+12740,-350,90),0,
        State->CompletedObjectives.Contains("PK.EarlyWarning") ? 1.45f : .85f,
        State->CompletedObjectives.Contains("PK.Watch"));
    const FVector Shore = Landing+FVector(Island::Shore,0,0);
    for (int i=0;i<Team.Num();++i)
    {
        const FVector Offset = i<13 ? FVector(380+(i%7)*285,i<7 ? -295 : 370,90) :
            FVector(2880,i==13 ? -1280 : 1280,90);
        auto* Actor = Team[i].Get();
        Actor->Deploy(i<13 ? NAME_None : FName("WR.Attacker"),Shore+Offset,0,1,false);
        Actor->SetActorRotation(FRotator(0,i<13 ? 0 : i==13 ? 115 : -115,0));
        Actor->SetActorEnableCollision(false);
        if (i<13 && Namarra::CastOrder[i]>=Namarra::Military)
            Actor->SetCivilian(FLinearColor(.17f+.09f*(i-9),.34,.32));
        Actor->SetActorHiddenInGame(!RaidOver || AtFort || i>=13 || State->CompletedObjectives.Contains("NE.Preparing"));
    }
    const bool Off = Found.Contains("FA.Relay");
    Antenna->SetActorHiddenInGame(Off);
    RadioLight->SetActorHiddenInGame(!Found.Contains("FA.Radio"));
    Lookout->Deploy("FA.Watch",Landing+FVector(Island::Fort+4630,0,90),390,.95f,
        !AtFort || Off || State->CompletedObjectives.Contains("FA.Watch"));
}

void AExpeditionGameMode::Arrive(bool Fort)
{
    auto* Hale = CastChecked<AExpeditionCharacter>(UGameplayStatics::GetPlayerPawn(this,0));
    auto* State = GetGameInstance<UExpeditionGameInstance>();
    if (Fort)
    {
        State->CompletedObjectives.AddUnique("FA.Awake");
        State->DiscoveredLocations.AddUnique("Fort Ardent");
        Hale->Inventory.Reset();
        Hale->SetGear(NAME_None);
        Hale->EquippedWeapon = NAME_None;
        Hale->Gun.Loaded = Hale->Gun.Spare = 0;
        Feedback=TEXT("Ward    My head is bandaged. Someone got me out. Where is everyone?");
        Hale->Health=75;
    }
    else
    {
        State->CompletedObjectives.AddUnique("WR.Landed");
        State->DiscoveredLocations.AddUnique("Survey landing");
        Feedback = TEXT("Nadir    These markings are absent from our charts.");
    }
    RestoreIsland();
    Muster();
    Hale->ResetAction();
    Hale->UnCrouch();
    GetGameInstance<UExpeditionGameInstance>()->Records.Recover();
    Hale->Stamina=100;
    if (!Fort) Hale->Health=100;
    Hale->GetCharacterMovement()->StopMovementImmediately();
    Hale->SetActorLocationAndRotation(RegionOrigin()+FVector(0,0,105),FRotator::ZeroRotator,false,nullptr,ETeleportType::TeleportPhysics);
    Hale->GetController()->SetControlRotation(FRotator(-8,0,0));
    const FString Line = Feedback;
    Checkpoint();
    Feedback = Line + TEXT("    /    ") + Feedback;
}

void AExpeditionGameMode::IslandTick(float Delta,AExpeditionCharacter* Hale)
{
    auto* State = GetGameInstance<UExpeditionGameInstance>();
    const auto& Taken = State->CollectedPickups;
    if (State->CompletedObjectives.Contains("NE.Preparing") || State->CompletedObjectives.Contains("NE.Search"))
    {
        if (Hale->Health<=0) { State->Records.Recover(); Hale->Health=100; EnterStaging(AtFort); }
        return;
    }
    if (!State->CompletedObjectives.Contains("WR.Landed")) { Arrive(false); return; }
    if (Hale->Health<=0 && !PortOpen)
    {
        State->Records.Recover();
        Hale->Health=100;
        Hale->ResetAction();
        Hale->GetCharacterMovement()->StopMovementImmediately();
        Hale->SetActorLocation(RegionOrigin()+FVector(0,0,108));
        RestoreIsland();
        Feedback=AtFort ? TEXT("Regrouped at Fort Ardent") : TEXT("Regrouped at landing");
        return;
    }
    if (!AtFort)
    {
        SurveyParty(Delta,Hale);
        if (Taken.Contains("WR.Marker")) BeginScene(RaidCombat::Scene::WhiteRain);
        return;
    }
    if (PortOpen) { PortTick(Delta,Hale); return; }
    if (KnownItems != Taken.Num())
    {
        KnownItems = Taken.Num();
        const FName Latest = Taken.Last();
        if (Latest=="FA.Radio")
        {
            RadioLight->SetActorHiddenInGame(false);
            State->DiscoveredLocations.AddUnique("Port Kestrel");
            Sound("Receiver",Hale->GetActorLocation());
        }
        if (Latest=="FA.Relay")
        {
            Antenna->SetActorHiddenInGame(true);
            State->CompletedObjectives.AddUnique("FA.Offline");
            State->DiscoveredLocations.AddUnique("Canopy Array");
            SyncStaging();
            Lookout->SetActorHiddenInGame(true);
            Lookout->SetActorEnableCollision(false);
        }
        Checkpoint();
        if (Latest=="FA.Radio") Feedback += TEXT("    /    Radio    Port Kestrel clinic calling. Anyone receiving?");
        if (Latest=="FA.Tag") Feedback += TEXT("    /    Arlen's tag. He was beside me when they opened fire.");
    }
    if (Taken.Contains("FA.Relay"))
    {
        if (State->CompletedObjectives.Contains("NE.Leave") && Taken.Contains("FA.Kit") && Taken.Contains("FA.Blade") &&
            FVector::Dist2D(Hale->GetActorLocation(),RegionOrigin())<245 &&
            !State->CompletedObjectives.Contains("FA.Return"))
        {
            State->CompletedObjectives.AddUnique("FA.Return");
            SyncPort();
            Checkpoint();
        }
        return;
    }
    Lookout->AdvanceBlade(Delta,Hale);
}

void AExpeditionGameMode::Ambush(float Before,float Now)
{
    const FVector Base = RegionOrigin();
    const float Dt = Now-Before;
    const FVector Hale = UGameplayStatics::GetPlayerPawn(this,0)->GetActorLocation();
    for (int i=0;i<Team.Num();++i)
    {
        auto* Actor = Team[i].Get();
        if (i>=13)
        {
            Actor->SetActorHiddenInGame(false);
            Actor->Pose(Dt,0,true);
            const FVector Victim = Team[i==13 ? 5 : 12]->GetActorLocation();
            Actor->SetActorRotation((Victim-Actor->GetActorLocation()).Rotation());
            for (int j=0;j<10;++j)
            {
                const float Cue = 1.85f+.44f*j+(i==13 ? 0 : .18f);
                if (Before<Cue && Now>=Cue) RaidTracer(GetWorld(),Actor->Muzzle(),Victim);
            }
            continue;
        }
        const float FallTime = i==6 ? 7.1f : 2.35f+(i%6)*.59f;
        if (Now>=FallTime && Actor->Brain.State!=RaidCombat::Mode::Down) Actor->Brain.Hit(100);
        const bool Run = Now>1.8f && Now<FallTime;
        if (Run)
        {
            const FVector To = i==6 ? Hale : Base+FVector(1300,i<7 ? -640 : 560,90);
            const FVector Step = (To-Actor->GetActorLocation()).GetSafeNormal2D();
            Actor->SetActorRotation(Step.Rotation());
            if (FVector::Dist2D(To,Actor->GetActorLocation())>100) Actor->AddActorWorldOffset(Step*Dt*180);
        }
        Actor->Pose(Dt,Run ? 180 : 0,false);
    }
    if (Before<2.25f && Now>=2.25f) Sound("Impact",Hale);
    if (Before<7.1f && Now>=7.1f) Sound("Impact",Hale);
    const FVector From = Now<1.85f ? Base+FVector(2100,600-120*Now,290) :
        Now<4.3f ? Base+FVector(3110,-1510,236) :
        Now<7.1f ? Hale+FVector(-340,270,85) : Hale+FVector(-180,40,32-44*(Now-7.1f));
    const FVector Focus = Now<1.85f ? Hale : Now<4.3f ? Team[5]->GetActorLocation() : Team[6]->GetActorLocation();
    FRotator Rotation = (Focus-From).Rotation();
    Rotation.Roll = FMath::Clamp((Now-7.1f)*32,0.f,72.f);
    Rain->SetVisibility(true);
    Rain->SetWorldLocation(From+FVector(0,0,-FMath::Fmod(Now*950,365.f)));
    if (Now>5.4f && Now<7.1f)
    {
        auto* Ward=UGameplayStatics::GetPlayerPawn(this,0);
        if (FVector::Dist2D(Team[6]->GetActorLocation(),Hale)<170)
            Ward->AddActorWorldOffset(FVector(-Dt*115,-Dt*64,0),true);
    }
    const float Since = Now>=7.1f ? Now-7.1f : Now-2.25f;
    BurstLight->SetActorLocation(Now>=7.1f ? Hale+FVector(80,90,130) : Base+FVector(1990,-310,200));
    BurstLight->GetLightComponent()->SetIntensity(Since<0 ? 0.f : 175000.f*FMath::Max(0.f,1-Since*3.5f));
    ShotCamera->SetActorLocationAndRotation(From,Rotation);
    ShotCamera->GetCameraComponent()->SetFieldOfView(72);
    Subtitle = Now<1.85f ? TEXT("Nadir    That's the same stamp as the transit order.") :
        Now<4.3f ? TEXT("Arlen    Contact on both sides! They knew our route!") :
        Now<7.1f ? TEXT("Arlen    Ridge is cut off! Elias, down the wash. I'll cover you!") : TEXT("Ward    Survey team, respond. Anyone?");
}
