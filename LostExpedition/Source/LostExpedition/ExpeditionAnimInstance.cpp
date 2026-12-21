#include "ExpeditionAnimInstance.h"
#include "ExpeditionCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"

void UExpeditionAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
    Super::NativeUpdateAnimation(DeltaSeconds);
    Pose=FHalePose();
    const auto* Hale=Cast<AExpeditionCharacter>(TryGetPawnOwner());
    if (!Hale) return;
    const auto Velocity=Hale->GetVelocity();
    Pose.Speed=Velocity.Size2D();
    Pose.LocalVelocity=Hale->GetActorRotation().UnrotateVector(Velocity);
    Pose.bAirborne=Hale->GetCharacterMovement()->IsFalling();
    Pose.bCrouched=Hale->bIsCrouched;
    if (Pose.bAirborne) Pose.Motion=Velocity.Z>0 ? EHaleMotion::Jump : EHaleMotion::Fall;
    else if (Hale->LandingPulse>0) Pose.Motion=EHaleMotion::Land;
    else if (Pose.bCrouched) Pose.Motion=EHaleMotion::Crouch;
    else if (Pose.Speed>520) Pose.Motion=EHaleMotion::Sprint;
    else if (Pose.Speed>260) Pose.Motion=EHaleMotion::Run;
    else if (Pose.Speed>3) Pose.Motion=EHaleMotion::Walk;
    Pose.Weapon=Hale->EquippedWeapon;
    Pose.AimOffset=(Hale->GetBaseAimRotation()-Hale->GetActorRotation()).GetNormalized();
    Pose.bAiming=Hale->bAiming;
    Pose.bFiring=Hale->Gun.Delay>0 && !Hale->Gun.Reloading;
    Pose.bReloading=Hale->Gun.Reloading;
    Pose.bBlocking=Hale->Blade.Blocking;
    Pose.bParried=Hale->ParryPulse>0;
    Pose.bHit=Hale->HitFlash>0;
    Pose.bDodging=Hale->Evasion.Active();
    if (Pose.bDodging) Pose.DodgeDirection=Hale->GetActorRotation().UnrotateVector(Hale->DodgeDirection);
    Pose.bWindingUp=Hale->Blade.Pending;
    if (Hale->Blade.Remaining>0) Pose.CutDirection=Hale->Blade.Direction;
}
