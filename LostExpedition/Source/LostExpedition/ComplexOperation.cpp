#include "ExpeditionGameMode.h"
#include "ExpeditionGameInstance.h"
#include "ExpeditionCharacter.h"
#include "ExpeditionPickup.h"
#include "ExpeditionPlayerController.h"
#include "ArchiveGuard.h"
#include "FieldKit.h"
#include "Namarra.h"
#include "IslandRules.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/PointLight.h"
#include "Components/LightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "ComplexRules.h"

void AExpeditionGameMode::BeginComplex()
{
    auto* Ward=Cast<AExpeditionCharacter>(UGameplayStatics::GetPlayerPawn(this,0));
    if (!Ward) return;
    auto* State=GetGameInstance<UExpeditionGameInstance>();
    State->CompletedObjectives.AddUnique("HC.Arrived");
    RefreshSea();
    State->OnCampaignChanged.Broadcast();
    Ward->SetActorLocationAndRotation(SeaOrigin()+FVector(-380,310,104),FRotator::ZeroRotator);
    Ward->Viewfinder=false;
    Ward->GetController()->SetControlRotation(FRotator(-9,-25,0));
    Ward->GetCharacterMovement()->StopMovementImmediately();
    Ward->ResetAction();
    Checkpoint();
    BeginScene(RaidCombat::Scene::IntakeRun);
}

void AExpeditionGameMode::UseComplex(int Index,AExpeditionCharacter* Ward)
{
    using namespace Underworks;
    if (!Ward || InScene() || BuiltZone!=SeaRoute::Complex || !ComplexSites.IsValidIndex(Index)) return;
    auto* State=GetGameInstance<UExpeditionGameInstance>();
    auto& Done=State->CompletedObjectives;
    if (!Read(Done).Ready(Index)) { Notify(TEXT("Station unavailable")); return; }
    if (Index==Dispatch && DispatchTravel>0) { Notify(TEXT("Wait for the dispatch lift")); return; }
    const auto& Site=Sites[Index];
    const FVector At=ComplexSites[Index]->GetActorLocation();
    if (FVector::Dist(At,Ward->GetActorLocation())>(Index==Underworks::Photograph ? 2600 : 360)) return;
    if (Dial(Index))
    {
        const int Side=Index-WestDial;
        Advance(Done,Side);
        SyncComplex();
        Sound("Receiver",At);
        Notify(FString::Printf(TEXT("West 04:%02d    /    East 04:%02d    /    Compare at the center console"),
            Minute(Done,0),Minute(Done,1)));
        Checkpoint();
        return;
    }
    const FString Where=UTF8_TO_TCHAR(Rooms[Room(Site.X,Site.Y)]);
    const FName File(UTF8_TO_TCHAR(Site.File));
    if (Index==Underworks::Photograph)
    {
        if (!CaptureField(File,Where)) return;
    }
    else if (!File.IsNone()) State->Records.File(File,Where);
    Done.AddUnique(FName(UTF8_TO_TCHAR(Site.Key)));
    if (Index==Drain || Index==Rescue) DispatchTravel=208;
    if (Index==Compare)
    {
        for (FName Record:{FName("Western orders"),FName("Eastern intercept")})
        {
            State->Records.Analyzed.AddUnique(Record);
            State->Records.Pins.AddUnique(Record);
        }
        State->Records.Links.Add(TEXT("Eastern intercept|Western orders"),2);
    }
    SyncComplex();
    State->OnCampaignChanged.Broadcast();
    Sound(Index==Tape ? "Pattern" : Index==Compare ? "Impact" : "Receiver",At);
    Notify(UTF8_TO_TCHAR(Site.Line));
    Checkpoint();
    using Scene=RaidCombat::Scene;
    if (Index==Film) BeginScene(Scene::Reel);
    else if (Index==Echo) BeginScene(Scene::Recall);
    else if (Index==Compare) BeginScene(Scene::Overload);
    else if (Index==Exit) BeginScene(Scene::Withdrawal);
    else if (!File.IsNone() && Index!=Tape)
    {
        if (auto* PC=Cast<AExpeditionPlayerController>(Ward->GetController())) PC->ReadFile(File);
    }
}

void AExpeditionGameMode::ComplexTick(float Delta,AExpeditionCharacter* Ward)
{
    auto* State=GetGameInstance<UExpeditionGameInstance>();
    const auto P=Underworks::Read(State->CompletedObjectives);
    const FVector D=Ward->GetActorLocation()-SeaOrigin();
    if (Ward->Health<=0 || D.Z< -200)
    {
        State->Records.Recover();
        Ward->Health=Ward->Stamina=100;
        Ward->ResetAction();
        Ward->GetCharacterMovement()->StopMovementImmediately();
        Ward->SetActorLocation(SeaOrigin()+(P.Has(Underworks::Base) ? FVector(1340,0,108) : FVector(-380,310,108)));
        SyncComplex();
        Notify(TEXT("Recovered at the last safe post"));
        return;
    }
    if (DispatchTravel>0)
    {
        DispatchTravel=FMath::Max(0.f,DispatchTravel-Delta*(WorkComplete(3028)?180.f:90.f));
        ComplexSites[Underworks::Dispatch]->SetActorLocation(SeaOrigin()+FVector(1500,480,107+DispatchTravel));
        if (DispatchTravel==0) Sound("Receiver",SeaOrigin()+FVector(1500,480,107));
    }
    ComplexPulse-=Delta;
    if (ComplexPulse<=0)
    {
        ComplexPulse=.8f;
        const int Cell=Underworks::Room(D.X,D.Y);
        if (Cell>=0 && Cell<18)
        {
            const FString RoomName=UTF8_TO_TCHAR(Underworks::Rooms[Cell]);
            State->DiscoveredLocations.AddUnique(FName(*(TEXT("HC / ")+RoomName)));
        }
        // Local hydraulic knock stops on either resolution, including a restored checkpoint.
        if (P.Crisis() && (Cell==4 || Cell==5))
            Sound("Impact",SeaOrigin()+FVector(7865,-1850,136),Cell==5?.32f:.12f);
        if (P.Crisis() && D.X>2730 && D.X<8570 && FMath::Abs(D.Y)<530 && D.Z<125)
        {
            Ward->Wound(9,Care::Trauma::Impact);
            Notify(TEXT("Flooded rail trench    /    Move to a side gallery"));
        }
    }
    for (AArchiveGuard* Person:Locals)
    {
        Person->Pose(Delta,0,false);
        const FVector Offset=Ward->GetActorLocation()-Person->GetActorLocation();
        if (Offset.SizeSquared()<700*700) Person->SetActorRotation(FRotator(0,Offset.Rotation().Yaw,0));
    }
    if (SeaGuard && !SeaGuard->IsHidden()) SeaGuard->AdvanceBlade(Delta,Ward,Gunshot);
    Gunshot=false;
    GatherThreats(Delta);
}

void AExpeditionGameMode::ComplexShot(float T)
{
    using Scene=RaidCombat::Scene;
    const auto* State=GetGameInstance<UExpeditionGameInstance>();
    const auto P=Underworks::Read(State->CompletedObjectives);
    auto* Camera=ShotCamera->GetCameraComponent();
    Camera->bConstrainAspectRatio=false;
    auto Frame=[&](FVector From,FVector To,float Lens)
    {
        ShotCamera->SetActorLocationAndRotation(SeaOrigin()+From,(To-From).Rotation());
        Camera->SetFieldOfView(Lens);
    };
    if (Sequence==Scene::IntakeRun)
    {
        if (T<10) Frame({320,-210+T*48,157},{-405,-60,137},56);
        else Frame({-150,240-T*23,216},{310,-420,58},64);
        Subtitle=T<5 ? (State->Records.Archive.Contains("Pilot soundings") ?
            TEXT("Imani    I lined up the pilot's soundings with the Aegis freight runs.") :
            TEXT("Imani    Every empty case from Aegis came back through this inlet.")) :
            T<10 ? TEXT("Rook    We followed the outfall at low tide. Freight rails under a drain cover.") :
            T<15 ? TEXT("Cross    Command paid to seal this station before Glass even opened.") :
            TEXT("Ward    Then who kept shipping equipment here? Find a dry room for the radio.");
    }
    else if (Sequence==Scene::Reel || Sequence==Scene::Recall)
    {
        Camera->PostProcessSettings.bOverride_ColorSaturation=true;
        Camera->PostProcessSettings.ColorSaturation=FVector4(0,0,0,1);
        if (Sequence==Scene::Reel)
        {
            const bool Second=T>=5;
            ComplexLighting[5]->GetLightComponent()->SetIntensity(T<3 ? 5500 : 0);
            ComplexLighting[4]->GetLightComponent()->SetIntensity(Second ? 6000 : 0);
            if (!Second) Frame({8150,-1150,182},{7650,-1520,65},49);
            else Frame({6050,-1600,180},{6540,-1040,74},50);
            Subtitle=T<3 ? TEXT("INSPECTION 11    /    Pump bridge energized") :
                T<5 ? TEXT("INSPECTION 11    /    Bridge removed") : TEXT("CLOCK LOST    /    Return indicator active across partition");
        }
        else
        {
            Frame({5790+T*19,1350,169},{6200,1620,80},46);
            Subtitle=T<4 ? TEXT("Ward    I remember Nadir counting into the silence at Glass.") :
                T<8 ? TEXT("Ward    I thought she was timing our transmitter.") :
                TEXT("Rook    The same interval on three generations of equipment. She was waiting for a reply.");
        }
    }
    else if (Sequence==Scene::Overload)
    {
        if (T<8) Frame({7630+T*31,70,228},{8250,410,98},54);
        else Frame({5350,80,302},{7090,0,0},74);
        Subtitle=T<4 ? TEXT("Cross    Two orders to hold. Two field copies saying the other side fired.") :
            T<8 ? TEXT("Imani    Same edits on three more fronts. Someone could steer a war.") :
            T<12 ? (P.Has(Underworks::Letter) ? TEXT("Ward    The colonel signed that exception himself. Keep both records.") :
                TEXT("Ward    Both commanders chose to advance without checking.")) :
            TEXT("Rook    Rail trench flooding! South pumps save the files. North radio guides the crew out.");
    }
    else
    {
        Frame({440-T*12,370-T*18,174},{-405,-70,129},64);
        Subtitle=T<5 ? (P.Has(Underworks::Rescue) ? TEXT("Imani    Three voices at the upper hatch. The vault's gone.") :
            TEXT("Imani    We kept the originals. Still no word from the crew.")) :
            T<10 ? TEXT("Cross    Cut every return line before another order goes through.") :
            T<15 ? TEXT("Rook    Last time they tried that, the pumps carried it. We need the original inputs.") :
            TEXT("Ward    The desert garrison has those tapes. We get there before they reopen the trials.");
    }
}
