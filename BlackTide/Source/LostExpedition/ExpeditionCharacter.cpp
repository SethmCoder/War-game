#include "ExpeditionCharacter.h"
#include "FieldKit.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ExpeditionGameMode.h"
#include "ArchiveGuard.h"
#include "GameFramework/PlayerController.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/InputComponent.h"
#include "ExpeditionInteractable.h"
#include "Engine/World.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

AExpeditionCharacter::AExpeditionCharacter()
{
    PrimaryActorTick.bCanEverTick = true;
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    auto Part = [&](FName Id, FVector Offset, FVector Scale)
    {
        auto* Body = CreateDefaultSubobject<UStaticMeshComponent>(Id);
        Body->SetupAttachment(RootComponent);
        Body->SetStaticMesh(Sphere.Object);
        Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Body->SetRelativeLocation(Offset);
        Body->SetRelativeScale3D(Scale);
        return Body;
    };
    Part("Helmet",{0,0,70},{.37,.35,.4});
    Part("Vest",{0,0,18},{.42,.62,.8});
    BootLeft = Part("LeftBoot",{0,-14,-54},{.25,.23,.84});
    BootRight = Part("RightBoot",{0,14,-54},{.25,.23,.84});
    Part("LeftArm",{23,-15,29},{.62,.21,.22});
    Part("RightArm",{20,32,30},{.61,.23,.22});
    Part("Ruck",{-20,0,23},{.27,.47,.55});
    Part("Bedroll",{-27,0,45},{.15,.48,.16});
    Part("Collar",{0,0,50},{.32,.38,.21});
    Part("Goggles",{14,0,71},{.16,.34,.12});
    Part("Belt",{0,0,-11},{.45,.61,.16});
    Part("Radio",{-21,25,34},{.13,.11,.25});
    Part("Aerial",{-22,25,55},{.018,.018,.35});
    WeaponMesh = Part("Carbine",{51,23,40},{.88,.095,.125});
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    WeaponMesh->SetStaticMesh(Cube.Object);
    CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
    CameraBoom->SetupAttachment(RootComponent);
    CameraBoom->TargetArmLength = 350.f;
    CameraBoom->SocketOffset = FVector(0,55,56);
    CameraBoom->bEnableCameraLag = true;
    CameraBoom->CameraLagSpeed = 14;
    CameraBoom->CameraLagMaxDistance = 75;
    CameraBoom->bUsePawnControlRotation = true;
    CameraBoom->bDoCollisionTest = true;
    FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
    FollowCamera->SetupAttachment(CameraBoom);
    bUseControllerRotationYaw = false;
    GetCharacterMovement()->bOrientRotationToMovement = true;
    GetCharacterMovement()->GetNavAgentPropertiesRef().bCanCrouch = true;
}
void AExpeditionCharacter::BeginPlay()
{
    Super::BeginPlay();
    TArray<UStaticMeshComponent*> Pieces;
    GetComponents(Pieces);
    for(auto* Piece:Pieces)
    {
        const FName Id=Piece->GetFName();
        const bool Dark=Id=="Goggles" || Id=="Radio" || Id=="Aerial" || Id=="Belt" || Id=="Carbine";
        if(auto* Mat=Piece->CreateDynamicMaterialInstance(0))
            Mat->SetVectorParameterValue("Color",Dark ? FLinearColor(.023,.031,.027) :
                Id=="Ruck" || Id=="Helmet" ? FLinearColor(.15,.17,.085) : FLinearColor(.055,.085,.063));
    }
    RifleVisual=FieldKit::Build(WeaponMesh,"Carbine");
}
void AExpeditionCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    Gun.Step(DeltaSeconds);
    const float Speed = GetVelocity().Size2D();
    const int PreviousStep=FMath::FloorToInt(Gait/PI);
    Gait += Speed*DeltaSeconds*.032f;
    if(PreviousStep!=FMath::FloorToInt(Gait/PI) && GetCharacterMovement()->IsMovingOnGround())
        if(auto* Raid=GetWorld()->GetAuthGameMode<AExpeditionGameMode>())Raid->Sound("Step",GetActorLocation());
    const float Swing = GetCharacterMovement()->IsMovingOnGround() ? FMath::Sin(Gait)*FMath::Min(32.f,Speed*.08f) : 0;
    BootLeft->SetRelativeRotation(FRotator(Swing,0,0));
    BootRight->SetRelativeRotation(FRotator(-Swing,0,0));
    if(RifleVisual)RifleVisual->SetVisibility(EquippedWeapon=="Carbine");
    WeaponMesh->SetVisibility(!RifleVisual && EquippedWeapon=="Carbine",false);
    const float Kick = Gun.Reloading ? -40*FMath::Sin(PI*Gun.Delay/1.45f) : 55*Gun.Delay;
    WeaponMesh->SetRelativeRotation(FRotator(Kick+(bAiming ? GetBaseAimRotation().GetNormalized().Pitch : -12),0,0));
    FollowCamera->SetFieldOfView(FMath::FInterpTo(FollowCamera->FieldOfView,bAiming ? 61.f : 90.f,DeltaSeconds,12.f));
    if (Stamina <= 0) Exhausted = true;
    if (Stamina >= 20) Exhausted = false;
    const bool bRunning = bSprintRequested && !bAiming && !bIsCrouched && !Exhausted && GetVelocity().SizeSquared2D() > 100.f;
    Stamina = FMath::Clamp(Stamina + (bRunning ? -16.f : 12.f) * DeltaSeconds, 0.f, 100.f);
    GetCharacterMovement()->MaxWalkSpeed = bAiming ? 245.f : bRunning ? 700.f : 420.f;
}
void AExpeditionCharacter::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    Input->BindAction("Fire",IE_Pressed,this,&AExpeditionCharacter::Fire);
    Input->BindAction("Reload",IE_Pressed,this,&AExpeditionCharacter::Reload);
    Input->BindAction("Aim",IE_Pressed,this,&AExpeditionCharacter::Aim);
    Input->BindAction("Aim",IE_Released,this,&AExpeditionCharacter::Lower);
    Input->BindAxis("MoveForward", this, &AExpeditionCharacter::MoveForward);
    Input->BindAxis("MoveRight", this, &AExpeditionCharacter::MoveRight);
    Input->BindAxis("Turn", this, &APawn::AddControllerYawInput);
    Input->BindAxis("LookUp", this, &APawn::AddControllerPitchInput);
    Input->BindAxis("Zoom", this, &AExpeditionCharacter::ZoomCamera);
    Input->BindAction("Jump", IE_Pressed, this, &ACharacter::Jump);
    Input->BindAction("Jump", IE_Released, this, &ACharacter::StopJumping);
    Input->BindAction("Sprint", IE_Pressed, this, &AExpeditionCharacter::StartSprint);
    Input->BindAction("Sprint", IE_Released, this, &AExpeditionCharacter::StopSprint);
    Input->BindAction("Crouch", IE_Pressed, this, &AExpeditionCharacter::StartCrouch);
    Input->BindAction("Crouch", IE_Released, this, &AExpeditionCharacter::StopCrouch);
    Input->BindAction("Interact", IE_Pressed, this, &AExpeditionCharacter::Interact);
}
void AExpeditionCharacter::MoveForward(float Value) { if (Controller && Value != 0.f) AddMovementInput(FRotationMatrix(FRotator(0.f, Controller->GetControlRotation().Yaw, 0.f)).GetUnitAxis(EAxis::X), Value); }
void AExpeditionCharacter::MoveRight(float Value) { if (Controller && Value != 0.f) AddMovementInput(FRotationMatrix(FRotator(0.f, Controller->GetControlRotation().Yaw, 0.f)).GetUnitAxis(EAxis::Y), Value); }
void AExpeditionCharacter::StartSprint() { bSprintRequested = true; }
void AExpeditionCharacter::StopSprint() { bSprintRequested = false; }
void AExpeditionCharacter::StartCrouch() { Crouch(); }
void AExpeditionCharacter::StopCrouch() { UnCrouch(); }
void AExpeditionCharacter::ZoomCamera(float Value) { if (Value != 0.f) CameraBoom->TargetArmLength = FMath::Clamp(CameraBoom->TargetArmLength - Value * 40.f, 200.f, 600.f); }
void AExpeditionCharacter::RestoreHealth(float Amount) { Health = FMath::Clamp(Health + FMath::Max(0.f, Amount), 0.f, 100.f); }
bool AExpeditionCharacter::ConsumeStamina(float Amount) { if (Amount < 0.f || Stamina < Amount) return false; Stamina -= Amount; return true; }
void AExpeditionCharacter::AddItem(FName ItemId, int32 Quantity) { if (!ItemId.IsNone() && Quantity > 0) Inventory.FindOrAdd(ItemId) += Quantity; }
void AExpeditionCharacter::Aim()
{
    if (EquippedWeapon != "Carbine") return;
    bAiming = bUseControllerRotationYaw = true;
    GetCharacterMovement()->bOrientRotationToMovement = false;
}
void AExpeditionCharacter::Lower()
{
    bAiming = bUseControllerRotationYaw = false;
    GetCharacterMovement()->bOrientRotationToMovement = true;
}
void AExpeditionCharacter::ResetAction()
{
    Lower();
    StopSprint();
    StopJumping();
    Gun.Delay = 0;
    Gun.Reloading = false;
}
void AExpeditionCharacter::Reload()
{
    if (EquippedWeapon == "Carbine") Gun.Reload();
}
void AExpeditionCharacter::Fire()
{
    auto* Raid = GetWorld()->GetAuthGameMode<AExpeditionGameMode>();
    auto* PC = Cast<APlayerController>(Controller);
    if (!PC || !Raid || Raid->InScene() || Raid->RaidOver || EquippedWeapon != "Carbine")return;
    if(!Gun.Shoot()){
        if(!Gun.Loaded && !Gun.Reloading)Raid->Notify(Gun.Spare?TEXT("Magazine empty    /    R to reload"):TEXT("Out of ammunition"));
        return;
    }
    FVector Eye;
    FRotator Sight;
    PC->GetPlayerViewPoint(Eye,Sight);
    SetActorRotation(FRotator(0,Sight.Yaw,0));
    FCollisionQueryParams Params(NAME_None,false,this);
    FHitResult Hit;
    FVector End = Eye + Sight.Vector()*8000;
    if (GetWorld()->LineTraceSingleByChannel(Hit,Eye,End,ECC_Visibility,Params))
        End = Hit.ImpactPoint + Sight.Vector()*2;
    // Resolve the shot again from the shoulder so the camera cannot shoot through cover.
    const FVector Start = GetActorLocation()+GetActorRightVector()*20+FVector(0,0,38);
    Raid->Sound("Carbine",Start);
    Raid->Gunshot = true;
    if (GetWorld()->LineTraceSingleByChannel(Hit,Start,End,ECC_Visibility,Params))
    {
        End = Hit.ImpactPoint;
        if (auto* Guard = Cast<AArchiveGuard>(Hit.GetActor()))
        {
            Guard->Strike(Hit.GetComponent()->GetFName()=="Helmet" ? 100 : 50);
            Raid->Feedback = Guard->Brain.State==RaidCombat::Mode::Down ? TEXT("Guard down") : TEXT("Hit");
        }
        else Raid->HitWildlife(Hit.GetActor());
    }
    RaidTracer(GetWorld(),Start,End);
    PC->AddPitchInput(bAiming ? -.32f : -.85f);
}
void AExpeditionCharacter::Interact()
{
    if (auto* Target = InteractionTarget()) IExpeditionInteractable::Execute_Interact(Target,this);
}
AActor* AExpeditionCharacter::InteractionTarget() const
{
    FHitResult Hit;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(Interaction), false, this);
    const FVector Start = FollowCamera->GetComponentLocation();
    if (!GetWorld()->LineTraceSingleByChannel(Hit,Start,Start+FollowCamera->GetForwardVector()*900.f,ECC_Visibility,Params)
        || !Hit.GetActor() || !Hit.GetActor()->Implements<UExpeditionInteractable>()
        || FVector::Dist(GetActorLocation(),Hit.ImpactPoint)>250) return nullptr;
    FHitResult Sight;
    if (GetWorld()->LineTraceSingleByChannel(Sight,GetPawnViewLocation(),Hit.ImpactPoint,ECC_Visibility,Params)
        && Sight.GetActor()!=Hit.GetActor()) return nullptr;
    return Hit.GetActor();
}
