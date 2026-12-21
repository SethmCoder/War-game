#include "FieldCare.h"
#include "ExpeditionGameInstance.h"
#include "ExpeditionPlayerController.h"
#include "ExpeditionCharacter.h"
#include "ArchiveGuard.h"
#include "ExpeditionGameMode.h"
#include "GameFramework/Controller.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "EngineUtils.h"
#include "Engine/World.h"

namespace
{
    bool CanTrack(AExpeditionCharacter* Hale,AArchiveGuard* Enemy,float Range)
    {
        if (!IsValid(Enemy) || Enemy->IsHidden() || !Enemy->GetActorEnableCollision() ||
            Enemy->Brain.State==RaidCombat::Mode::Down) return false;
        const FVector Spot=Enemy->GetActorLocation()+FVector(0,0,22);
        if (FVector::DistSquared(Hale->GetActorLocation(),Spot)>Range*Range) return false;
        FCollisionQueryParams Params(NAME_None,false,Hale);
        Params.AddIgnoredActor(Enemy);
        return !Hale->GetWorld()->LineTraceTestByChannel(Hale->GetPawnViewLocation(),Spot,ECC_Visibility,Params);
    }
}

void AExpeditionCharacter::Landed(const FHitResult& Hit)
{
    const float FallSpeed=-GetVelocity().Z;
    Super::Landed(Hit);
    if (FallSpeed>1050) Wound(FMath::Min(68.f,(FallSpeed-950)*.09f),Care::Trauma::Impact);
    LandingPulse=.16f;
}

void AExpeditionCharacter::Wound(float Amount,Care::Trauma Type)
{
    if (Amount<=0) return;
    Health=FMath::Max(0.f,Health-Amount);
    Care::Hit(GetGameInstance<UExpeditionGameInstance>()->Records,Amount,Type);
    HitFlash=.38f;
    if (auto* PC=Cast<AExpeditionPlayerController>(Controller))
        if (!PC->Panel.IsNone() && PC->Panel!="Title") PC->CloseMenu();
}

void AExpeditionCharacter::Dodge()
{
    if (Stamina<24)
        if (auto* Raid=GetWorld()->GetAuthGameMode<AExpeditionGameMode>()) Raid->Notify(TEXT("Dodge requires 24 stamina"));
    if (!Controller || !Evasion.Start(Stamina,GetCharacterMovement()->IsMovingOnGround(),
        bIsCrouched || Gun.Reloading || Blade.Remaining>0)) return;
    Lower();
    DodgeDirection=GetPendingMovementInputVector().GetSafeNormal2D();
    if (DodgeDirection.IsNearlyZero()) DodgeDirection=GetLastMovementInputVector().GetSafeNormal2D();
    if (DodgeDirection.IsNearlyZero()) DodgeDirection=-GetActorForwardVector().GetSafeNormal2D();
    GetCharacterMovement()->StopMovementImmediately();
}

void AExpeditionCharacter::ReleaseLock()
{
    Locked.Reset();
    bUseControllerRotationYaw=bAiming || Blade.Blocking;
    GetCharacterMovement()->bOrientRotationToMovement=!bUseControllerRotationYaw;
}

void AExpeditionCharacter::LockTarget()
{
    if (Locked.IsValid()) { ReleaseLock(); return; }
    if (EquippedWeapon!="Machete" || !Controller) return;
    const auto Forward=Controller->GetControlRotation().Vector().GetSafeNormal2D();
    double Best=0;
    for (TActorIterator<AArchiveGuard> It(GetWorld());It;++It)
    {
        if (!CanTrack(this,*It,1200)) continue;
        const auto Gap=It->GetActorLocation()-GetActorLocation();
        const double Score=FVector::DotProduct(Forward,Gap.GetSafeNormal2D())-Gap.Size2D()/2400.;
        if (Score>Best) { Best=Score; Locked=*It; }
    }
    if (Locked.IsValid())
    {
        bUseControllerRotationYaw=true;
        GetCharacterMovement()->bOrientRotationToMovement=false;
    }
}

void AExpeditionCharacter::UpdateCombat(float Delta)
{
    LandingPulse=FMath::Max(0.f,LandingPulse-Delta);
    ParryPulse=FMath::Max(0.f,ParryPulse-Delta);
    HitFlash=FMath::Max(0.f,HitFlash-Delta);
    const float Travel=Evasion.Travel(Delta);
    if (Travel>0)
    {
        FHitResult Contact;
        AddActorWorldOffset(DodgeDirection*Travel,true,&Contact);
        if (Contact.bBlockingHit) Evasion.Time=RaidCombat::Evasion::Recovery;
    }
    if (Locked.IsStale()) ReleaseLock();
    if (!Locked.IsValid()) return;
    if (!Controller || EquippedWeapon!="Machete" || !CanTrack(this,Locked.Get(),1450))
    {
        ReleaseLock();
        return;
    }
    FRotator Target=(Locked->GetActorLocation()-GetActorLocation()).Rotation();
    Target.Pitch=-9;
    Controller->SetControlRotation(FMath::RInterpTo(Controller->GetControlRotation(),Target,Delta,12));
}
