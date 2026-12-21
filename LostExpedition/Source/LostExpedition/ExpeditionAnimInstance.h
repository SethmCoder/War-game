#pragma once
#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "ExpeditionAnimInstance.generated.h"

UENUM(BlueprintType)
enum class EHaleMotion : uint8 { Idle, Walk, Run, Sprint, Crouch, Jump, Fall, Land };

USTRUCT(BlueprintType)
struct LOSTEXPEDITION_API FHalePose
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly,Category="Locomotion") EHaleMotion Motion=EHaleMotion::Idle;
    UPROPERTY(BlueprintReadOnly,Category="Locomotion") float Speed=0;
    UPROPERTY(BlueprintReadOnly,Category="Locomotion") FVector LocalVelocity=FVector::ZeroVector;
    UPROPERTY(BlueprintReadOnly,Category="Locomotion") bool bCrouched=false;
    UPROPERTY(BlueprintReadOnly,Category="Locomotion") bool bAirborne=false;
    UPROPERTY(BlueprintReadOnly,Category="Combat") FName Weapon;
    UPROPERTY(BlueprintReadOnly,Category="Combat") FRotator AimOffset=FRotator::ZeroRotator;
    UPROPERTY(BlueprintReadOnly,Category="Combat") bool bAiming=false;
    UPROPERTY(BlueprintReadOnly,Category="Combat") bool bFiring=false;
    UPROPERTY(BlueprintReadOnly,Category="Combat") bool bReloading=false;
    UPROPERTY(BlueprintReadOnly,Category="Combat") bool bBlocking=false;
    UPROPERTY(BlueprintReadOnly,Category="Combat") bool bParried=false;
    UPROPERTY(BlueprintReadOnly,Category="Combat") bool bDodging=false;
    UPROPERTY(BlueprintReadOnly,Category="Combat") bool bHit=false;
    UPROPERTY(BlueprintReadOnly,Category="Combat") bool bWindingUp=false;
    UPROPERTY(BlueprintReadOnly,Category="Combat") int32 CutDirection=INDEX_NONE;
    UPROPERTY(BlueprintReadOnly,Category="Combat") FVector DodgeDirection=FVector::ZeroVector;
};

// Optional parent for an Animation Blueprint on Hale's inherited skeletal mesh.
// Read the copied pose in the graph. Actor access stays on the game thread.
UCLASS(Blueprintable,Transient)
class LOSTEXPEDITION_API UExpeditionAnimInstance : public UAnimInstance
{
    GENERATED_BODY()
public:
    UPROPERTY(BlueprintReadOnly,Transient,Category="Expedition") FHalePose Pose;
    virtual void NativeUpdateAnimation(float DeltaSeconds) override;
};
