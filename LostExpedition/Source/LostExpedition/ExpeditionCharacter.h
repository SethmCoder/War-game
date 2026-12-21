#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "RaidCombat.h"
#include "FieldCare.h"
#include "ExpeditionCharacter.generated.h"

class UCameraComponent;
class USpringArmComponent;

UCLASS()
class LOSTEXPEDITION_API AExpeditionCharacter : public ACharacter
{
    GENERATED_BODY()
public:
    AExpeditionCharacter();
    AActor* InteractionTarget() const;
    mutable FVector LastEye=FVector::ZeroVector;
    mutable FVector LastView=FVector::ZeroVector;
    mutable FVector LastForward=FVector::ZeroVector;
    mutable float NextProbe=0;
    bool FocusPrompt(struct FExpeditionPrompt& Info);
    mutable uint64 FocusFrame = MAX_uint64;
    mutable TWeakObjectPtr<AActor> FocusActor;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Inventory") FName EquippedGear;
    UPROPERTY(VisibleAnywhere,Category="Inventory") TObjectPtr<class USpotLightComponent> Headlamp;
    bool SetGear(FName Item);
    RaidCombat::Carbine Gun;
    RaidCombat::Blade Blade;
    RaidCombat::Evasion Evasion;
    FVector DodgeDirection = FVector::ZeroVector;
    TWeakObjectPtr<class AArchiveGuard> Locked;
    float HitFlash = 0;
    float LandingPulse = 0;
    float ParryPulse = 0;
    virtual void Landed(const FHitResult& Hit) override;
    void Wound(float Amount,Care::Trauma Type=Care::Trauma::Cut);
    UPROPERTY(Transient) TObjectPtr<class UTextureRenderTarget2D> Portrait;
    UPROPERTY(Transient) TObjectPtr<class USceneCaptureComponent2D> PortraitLens;
    bool Viewfinder=false;
    float Focal=54;
    int32 LoadUnits() const;
    bool CanCarry(FName Key,int32 Count=1) const;
    void SwitchWeapon();
    void Dodge();
    void SquadOrder();
    void LockTarget();
    void UpdateCombat(float Delta);
    void ReleaseLock();
    void Swing(int32 Axis);
    void TickBlade(float Seconds);
    void AnimateStride(float Delta, float Speed);
    UPROPERTY() TObjectPtr<class USceneComponent> Torso;
    UPROPERTY() TObjectPtr<class UStaticMeshComponent> LeftThigh;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> RightThigh;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> LeftShin;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> RightShin;
    bool bAiming = false;
    void Fire();
    void Reload();
    void Aim();
    void Lower();
    void ResetAction();
    UPROPERTY() TObjectPtr<class UStaticMeshComponent> WeaponMesh;
    UPROPERTY() TObjectPtr<class UProceduralMeshComponent> RifleVisual;
    UPROPERTY() TObjectPtr<class UProceduralMeshComponent> BladeVisual;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> BootLeft;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> BootRight;
    float Gait = 0;
    bool Exhausted = false;
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void SetupPlayerInputComponent(UInputComponent* Input) override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Camera") TObjectPtr<USpringArmComponent> CameraBoom;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Camera") TObjectPtr<UCameraComponent> FollowCamera;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vitals", meta=(ClampMin="0", ClampMax="100")) float Health = 100.f;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Vitals") float Stamina = 100.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Inventory") TMap<FName, int32> Inventory;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Inventory") FName EquippedWeapon = NAME_None;
    UFUNCTION(BlueprintCallable, Category="Vitals") void RestoreHealth(float Amount);
    UFUNCTION(BlueprintCallable, Category="Vitals") bool ConsumeStamina(float Amount);
    UFUNCTION(BlueprintCallable, Category="Inventory") void AddItem(FName ItemId, int32 Quantity = 1);
    UFUNCTION(BlueprintCallable, Category="Interaction") void Interact();
    void StopSprint();
    void CameraEvidence();
    float ReachTime=0;
    UPROPERTY() TObjectPtr<class UStaticMeshComponent> WorkingArm;
protected:
    void StickYaw(float Value);
    void StickPitch(float Value);
    void TurnView(float Value);
    void PitchView(float Value);
    void MoveForward(float Value);
    void MoveRight(float Value);
    void StartSprint();
    void StartCrouch();
    void StopCrouch();
    void ZoomCamera(float Value);
    bool bSprintRequested = false;
};
