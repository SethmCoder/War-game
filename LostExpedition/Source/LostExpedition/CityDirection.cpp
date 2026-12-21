#include "ExpeditionGameMode.h"
#include "CityRelief.h"
#include "ExpeditionCharacter.h"
#include "ExpeditionGameInstance.h"
#include "Engine/World.h"
#include "ExpeditionPlayerController.h"
#include "CityPlan.h"
#include "ArchiveGuard.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"

void AExpeditionGameMode::StartCityShot(int Chapter,const char* Event)
{
    auto* PC=UGameplayStatics::GetPlayerController(this,0);
    auto* Ward=PC ? Cast<AExpeditionCharacter>(PC->GetPawn()) : nullptr;
    if (!Ward || !ShotCamera || InScene()) return;
    ShotEvent=FName(UTF8_TO_TCHAR(Event));
    ShotStart=Ward->GetActorLocation();
    ShotDuration=ShotLeft=ShotEvent=="Arrival" ? 15.f : ShotEvent=="Depart" ? 14.f : ShotEvent=="Analysis" || ShotEvent=="OldLine" ? 7.f : 4.5f;
    Ward->ResetAction();
    Ward->GetCharacterMovement()->StopMovementImmediately();
    Ward->DisableInput(PC);
    if (ShotEvent=="Depart") Ward->GetCharacterMovement()->DisableMovement();
    Subtitle=UTF8_TO_TCHAR(Aegis::Chapters[Chapter-1].Title);
    for (const auto& Site:Aegis::Sites)
        if (std::string_view(Site.Event)==Event &&
            (Site.Type!=Aegis::Quiet || GetGameInstance<UExpeditionGameInstance>()->CompletedObjectives.Contains(
                FName(*(FString(TEXT("Quiet."))+UTF8_TO_TCHAR(Event))))))
        {
            Subtitle=UTF8_TO_TCHAR(Site.Response);
            if (Site.Type==Aegis::Quiet) break;
        }
    if (ShotEvent=="Arrival" && Locals.Num()>=3)
    {
        for (int i=1;i<=2;++i)
        {
            Locals[i]->SetActorHiddenInGame(false);
            Locals[i]->SetActorLocationAndRotation(SeaOrigin()+FVector(65,i==1 ? -110 : 120,90),
                FRotator(0,i==1 ? 40 : -40,0));
        }
        Sound("Pattern",ShotStart);
    }
    CityShotTick(0);
    PC->SetViewTargetWithBlend(ShotCamera,.32f,VTBlend_Cubic);
}

void AExpeditionGameMode::CityShotTick(float Delta)
{
    ShotLeft-=Delta;
    if (ShotLeft<=0) { EndCityShot(); return; }
    const double T=1-ShotLeft/ShotDuration;
    auto* Lens=ShotCamera->GetCameraComponent();
    auto* Ward=UGameplayStatics::GetPlayerPawn(this,0);
    const bool Memory=ShotEvent=="Analysis" || ShotEvent=="OldLine";
    Lens->PostProcessSettings.bOverride_ColorSaturation=Memory;
    Lens->PostProcessSettings.ColorSaturation=FVector4(1,1,1,.16);
    Lens->SetFieldOfView(Memory ? 51 : 68);
    FVector Focus=ShotStart+FVector(0,0,37),Offset(265,-180+300*T,92);
    const auto* State=GetGameInstance<UExpeditionGameInstance>();
    const auto& Done=State->CompletedObjectives;
    const auto Relief=Aegis::ReadRelief(Done);
    if (ShotEvent=="Arrival")
    {
        if (Locals.Num()>=3)
        {
            Locals[1]->Pose(Delta,0,T>=.28 && T<.61);
            Locals[2]->Pose(Delta,0,T<.28 || (T>=.61 && T<.81));
        }
        const FVector Dock=SeaOrigin();
        if (T<.28)
        {
            Focus=Dock+FVector(110,0,126);
            Offset=FVector(240,-320+300*T,132);
            Subtitle=TEXT("Rook    The last sounding on the Blackwater chart matches that pulse. Aegis.");
        }
        else if (T<.61)
        {
            Focus=Dock+FVector(11200,0,620);
            Offset=FVector(-17000+5400*T,-6900+4040*T,3900+1700*T);
            Subtitle=TEXT("Imani    Those are apartments. Our missing passengers could still be here.");
        }
        else
        {
            Focus=Dock+FVector(2530,0,175);
            Offset=FVector(-3610+2300*T,1180-860*T,1400-1060*T);
            Subtitle=T<.81 ? TEXT("Rook    No reply from harbor control. We have one freight window.") :
                TEXT("Ward    We'll follow the cargo number. Get both copies before that gate shuts.");
        }
    }
    else if (ShotEvent=="Depart")
    {
        const FVector Shift(-6900*T*T,Done.Contains("City.Pilot") ? -780*T : 130*T,-430*T*T);
        for (UInstancedStaticMeshComponent* Part:HullParts) Part->SetRelativeLocation(Shift);
        Ward->SetActorLocation(ShotStart+Shift);
        for (int i=0;i<3;++i)
        {
            Locals[i]->SetActorHiddenInGame(false);
            Locals[i]->SetActorLocation(SeaOrigin()+Shift+FVector(40+125*i,170,90));
            Locals[i]->Pose(Delta,0,false);
        }
        Focus=SeaOrigin()+Shift+FVector(0,0,180);
        Offset=FVector(-1850,-1250+1070*T,590+340*T);
        int Index=0;
        for (UInstancedStaticMeshComponent* Part:CityParts)
        {
            const double Drop=FMath::Clamp(2.4*T-.75-.09*(Index++%6),0.,1.);
            Part->SetRelativeLocation(FVector(0,0,-(420+310*Relief.Risk())*Drop*Drop));
        }
        Subtitle=T<.25 ? (Done.Contains("Rescue.Overflow") ?
            TEXT("Imani    We got them inside. The late group is still in overflow.") :
            TEXT("Imani    Both groups made the shelter before the crossing closed.")) :
            T<.49 ? (Done.Contains("Rescue.Dependent") ? TEXT("Imani    Nia and her son have separate places now.") :
            TEXT("Imani    The shelter list still counts households. We'll need another census.")) :
            T<.72 ? (Relief.BackupLights() ? TEXT("Rook    Emergency lights are holding. The workers kept their word.") :
            TEXT("Rook    The public bus is dark. They're signaling by hand.")) :
            TEXT("Ward    That inland receipt points to a hidden complex. Keep the original dry.");
    }
    else if (Memory)
    {
        const bool Sample=ShotEvent=="Analysis";
        Offset=FVector(148-T*59,65-110*T,28);
        Subtitle=T<.5 ? (Sample ? TEXT("Nadir    Elias, put your watch beside it. Keep both in the frame.") :
            TEXT("Nadir    Wait. Listen to the space between the pulses.")) :
            (Sample ? TEXT("Ward    The second hand hadn't moved. The reading had.") :
            TEXT("Ward    She made me count it twice. Same interval down here."));
        if (T>.5) Offset=FVector(-130,60,35);
    }
    else if (ShotEvent=="Imani" || ShotEvent=="Cross" || ShotEvent=="Rook")
    {
        auto* Ally=Locals[ShotEvent=="Cross" ? 0 : ShotEvent=="Imani" ? 1 : 2].Get();
        if (FVector::Dist(Ally->GetActorLocation(),ShotStart)>650)
            Ally->SetActorLocation(ShotStart+Ward->GetActorForwardVector()*148);
        Ally->SetActorRotation(FRotator(0,(ShotStart-Ally->GetActorLocation()).Rotation().Yaw,0));
        Ally->Pose(Delta,0,true);
        Focus=Ally->GetActorLocation()+FVector(0,0,51);
        Offset=Ally->GetActorRotation().RotateVector(FVector(186-56*T,77,25));
    }
    else if (ShotEvent=="DefenseOff" || ShotEvent=="Regroup")
    {
        const auto& Home=Aegis::Zones[Aegis::Residential];
        Focus=SeaOrigin()+FVector(Home.X,Home.Y,Home.Z+115);
        Offset=FVector(720-1440*T,1090,1220);
        Subtitle=Relief.NeedSecurity() ? TEXT("Imani    Dispatch is down. A local watch refused the recall. Keep the families together.") :
            Relief.BackupLights() ? TEXT("Imani    The stewards have lights. Bring the clinic and the families down separately.") :
            TEXT("Imani    Power failed on the shelter bridge. Follow the outside gallery.");
    }
    else if (ShotEvent=="Saran" || T>.53)
    {
        Focus.Z+=100;
        Offset=FVector(510,-330,500+340*T);
    }
    FHitResult Hit;
    FCollisionQueryParams Query(NAME_None,false,Ward);
    if (ShotEvent!="Depart" && ShotEvent!="Arrival" && GetWorld()->LineTraceSingleByChannel(Hit,Focus,Focus+Offset,ECC_Visibility,Query))
        Offset*=FMath::Max(.08f,Hit.Time-.06f);
    ShotCamera->SetActorLocationAndRotation(Focus+Offset,(-Offset).Rotation());
}

void AExpeditionGameMode::EndCityShot()
{
    ShotLeft=0;
    Subtitle.Empty();
    ShotCamera->GetCameraComponent()->PostProcessSettings.bOverride_ColorSaturation=false;
    auto* PC=Cast<AExpeditionPlayerController>(UGameplayStatics::GetPlayerController(this,0));
    if (!PC || !PC->GetPawn()) return;
    auto* Ward=CastChecked<AExpeditionCharacter>(PC->GetPawn());
    Ward->EnableInput(PC);
    PC->SetViewTargetWithBlend(Ward,.32f,VTBlend_Cubic,0,true);
    if (ShotEvent=="Arrival")
    {
        for (int i=1;i<=2 && i<Locals.Num();++i)
        {
            Locals[i]->SetActorHiddenInGame(true);
            Locals[i]->SetActorLocation(SeaOrigin());
        }
    }
    if (ShotEvent=="Depart")
    {
        for (UInstancedStaticMeshComponent* Part:HullParts) Part->SetRelativeLocation(FVector::ZeroVector);
        for (UInstancedStaticMeshComponent* Part:CityParts) Part->SetRelativeLocation(FVector::ZeroVector);
        for (int i=0;i<3;++i) Locals[i]->SetActorHiddenInGame(true);
        Ward->SetActorLocation(ShotStart);
        Ward->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
        ShotEvent=NAME_None;
        BeginComplex();
        return;
    }
    ShotEvent=NAME_None;
}
