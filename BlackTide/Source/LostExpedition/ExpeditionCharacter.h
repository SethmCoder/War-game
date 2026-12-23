#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "RaidCombat.h"
#include "ExpeditionCharacter.generated.h"

class UCameraComponent;
class USpringArmComponent;

UCLASS()
class LOSTEXPEDITION_API AExpeditionCharacter : public ACharacter
{
    GENERATED_BODY()
public:
    AExpeditionCharacter();
    virtual void BeginPlay() override;
    UPROPERTY() TObjectPtr<class UProceduralMeshComponent> RifleVisual;
    AActor* InteractionTarget() const;
    RaidCombat::Carbine Gun;
    bool bAiming = false;
    void Fire();
    void Reload();
    void Aim();
    void Lower();
    void ResetAction();
    UPROPERTY() TObjectPtr<class UStaticMeshComponent> WeaponMesh;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> BootLeft;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> BootRight;
    float Gait = 0;
    bool Exhausted = false;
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
protected:
    void MoveForward(float Value);
    void MoveRight(float Value);
    void StartSprint();
    void StopSprint();
    void StartCrouch();
    void StopCrouch();
    void ZoomCamera(float Value);
    bool bSprintRequested = false;
};
