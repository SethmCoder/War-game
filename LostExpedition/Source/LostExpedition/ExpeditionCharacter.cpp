#include "Components/SceneCaptureComponent2D.h"
#include "FieldKit.h"
#include "ProceduralMeshComponent.h"
#include "Engine/TextureRenderTarget2D.h"
#include "ExpeditionCharacter.h"
#include "ExpeditionGameMode.h"
#include "ExpeditionPlayerController.h"
#include "ArchiveGuard.h"
#include "FieldPose.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/PlayerController.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/InputComponent.h"
#include "Components/SpotLightComponent.h"
#include "ExpeditionInteractable.h"
#include "InteractionRules.h"
#include "FieldOps.h"
#include "ExpeditionGameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

AExpeditionCharacter::AExpeditionCharacter()
{
    PrimaryActorTick.bCanEverTick = true;
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    Torso = CreateDefaultSubobject<USceneComponent>("Torso");
    Torso->SetupAttachment(RootComponent);
    auto Part = [&](FName Id, FVector Offset, FVector Scale, bool Leg=false)
    {
        auto* Body = CreateDefaultSubobject<UStaticMeshComponent>(Id);
        Body->SetupAttachment(Leg ? GetRootComponent() : Torso.Get());
        Body->SetStaticMesh(Sphere.Object);
        Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Body->SetRelativeLocation(Offset);
        Body->SetRelativeScale3D(Scale);
        return Body;
    };
    Part("Head",{3,0,63},{.24,.23,.31});
    Part("Helmet",{1,0,74},{.32,.31,.23});
    Part("Earpiece",{1,-12,63},{.11,.05,.14});
    Part("Mic",{11,-11,57},{.21,.033,.035});
    Part("StrapL",{12,-13,28},{.15,.085,.50});
    Part("StrapR",{12,13,28},{.15,.085,.50});
    Part("Collar",{1,0,47},{.26,.33,.12});
    Part("Vest",{0,0,21},{.37,.51,.68});
    Part("Belt",{0,0,-5},{.36,.48,.16});
    LeftThigh = Part("LeftThigh",{0,-11,-28},{.22,.21,.45},true);
    RightThigh = Part("RightThigh",{0,11,-28},{.22,.21,.45},true);
    LeftShin = Part("LeftShin",{0,-11,-65},{.17,.16,.44},true);
    RightShin = Part("RightShin",{0,11,-65},{.17,.16,.44},true);
    BootLeft = Part("LeftBoot",{6,-11,-81},{.31,.15,.16},true);
    BootRight = Part("RightBoot",{6,11,-81},{.31,.15,.16},true);
    WorkingArm=Part("LeftArm",{23,-15,29},{.62,.21,.22});
    Part("RightArm",{20,32,30},{.61,.23,.22});
    WeaponMesh = Part("Carbine",{51,23,40},{.88,.095,.125});
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    WeaponMesh->SetStaticMesh(Cube.Object);
    Part("FieldRadio",{-19,-16,34},{.13,.11,.21})->SetStaticMesh(Cube.Object);
    Part("Antenna",{-19,-16,51},{.016,.016,.24})->SetStaticMesh(Cube.Object);
    Part("Harness",{-14,0,24},{.13,.38,.48})->SetStaticMesh(Cube.Object);
    Part("PouchL",{-19,-11,10},{.11,.17,.18})->SetStaticMesh(Cube.Object);
    Part("PouchR",{-19,11,10},{.11,.17,.18})->SetStaticMesh(Cube.Object);
    GetCharacterMovement()->SetCrouchedHalfHeight(60.f);
    GetCharacterMovement()->MaxWalkSpeedCrouched = 175.f;
    Headlamp=CreateDefaultSubobject<USpotLightComponent>(TEXT("Headlamp"));
    Headlamp->SetupAttachment(RootComponent);
    Headlamp->SetIntensity(4200);
    Headlamp->SetAttenuationRadius(1400);
    Headlamp->SetInnerConeAngle(13);
    Headlamp->SetOuterConeAngle(31);
    Headlamp->SetCastShadows(false);
    Headlamp->SetVisibility(false);
    CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
    CameraBoom->SetupAttachment(RootComponent);
    CameraBoom->TargetArmLength = 350.f;
    CameraBoom->SocketOffset = FVector(0,55,56);
    CameraBoom->bEnableCameraLag = true;
    CameraBoom->CameraLagSpeed = 14;
    CameraBoom->CameraLagMaxDistance = 90.f;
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
    Portrait=NewObject<UTextureRenderTarget2D>(this);
    Portrait->RenderTargetFormat=RTF_RGBA8;
    Portrait->InitAutoFormat(128,128);
    PortraitLens=NewObject<USceneCaptureComponent2D>(this);
    PortraitLens->SetupAttachment(Torso);
    PortraitLens->SetRelativeLocationAndRotation(FVector(106,49,70),FRotator(-9,205,0));
    PortraitLens->CaptureSource=ESceneCaptureSource::SCS_FinalColorLDR;
    PortraitLens->PrimitiveRenderMode=ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
    PortraitLens->TextureTarget=Portrait;
    PortraitLens->FOVAngle=37;
    PortraitLens->bCaptureEveryFrame=false;
    PortraitLens->bCaptureOnMovement=false;
    PortraitLens->RegisterComponent();
    PortraitLens->ShowOnlyActorComponents(this);
    TArray<UStaticMeshComponent*> Parts;
    GetComponents(Parts);
    for (auto* Part : Parts)
    {
        auto* Mat = Part->CreateDynamicMaterialInstance(0);
        if (!Mat) continue;
        const bool Dark = Part==WeaponMesh || Part==BootLeft || Part==BootRight ||
            Part->GetFName()=="Belt" || Part->GetFName()=="Harness" || Part->GetFName()=="Head" || Part->GetFName()=="Antenna" || Part->GetFName()=="FieldRadio";
        Mat->SetVectorParameterValue("Color",Dark ? FLinearColor(.04,.06,.06) : FLinearColor(.14,.21,.12));
    }
    PortraitLens->CaptureScene();
    RifleVisual=FieldKit::Build(WeaponMesh,"Carbine");
    BladeVisual=FieldKit::Build(WeaponMesh,"Machete");
    if (RifleVisual) RifleVisual->SetVisibility(EquippedWeapon=="Carbine");
    if (BladeVisual)
    {
        BladeVisual->SetRelativeRotation(FRotator(90,-90,0));
        BladeVisual->SetRelativeScale3D(FVector(1,1.36,1));
        BladeVisual->SetVisibility(EquippedWeapon=="Machete");
    }
}

void AExpeditionCharacter::AnimateStride(float Delta,float Speed)
{
    const bool Air = !GetCharacterMovement()->IsMovingOnGround();
    const float Half = GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight();
    const float Previous = Gait;
    Gait = FMath::Fmod(Gait+Field::CycleSpeed(Speed,bIsCrouched)*Delta,2.f*PI);
    Field::PositionLeg(-1,Gait,Speed,Half,bIsCrouched,Air,LeftThigh,LeftShin,BootLeft);
    const float Limp=Air || bIsCrouched ? 0.f : FMath::Clamp((42.f-Health)/32.f,0.f,1.f)*FMath::Min(1.f,Speed/100.f);
    Field::PositionLeg(1,Gait+.24f*Limp,Speed,Half,bIsCrouched,Air,RightThigh,RightShin,BootRight);
    const float Bob = Air ? 0 : FMath::Min(Speed/420.f,1.f)*1.5f*FMath::Cos(2*Gait);
    Torso->SetRelativeLocationAndRotation(FVector(0,0,Bob+(bIsCrouched ? -19 : 0)),
        FRotator((bIsCrouched ? -17 : Speed>520 ? -7 : 0)-7*Limp,0,5*Limp*FMath::Sin(Gait)));
    CameraBoom->SocketOffset.Z = FMath::FInterpTo(CameraBoom->SocketOffset.Z,bIsCrouched ? 36. : 56.,Delta,12.);
    const bool Plant = (Previous<PI && Gait>=PI) || Gait<Previous;
    if (Plant && !Air && Speed>40)
    {
        if (auto* Raid = GetWorld()->GetAuthGameMode<AExpeditionGameMode>())
        {
            auto* Floor = GetCharacterMovement()->CurrentFloor.HitResult.GetActor();
            const bool Dirt = Floor && Floor->ActorHasTag("ForestGround");
            Raid->Sound(Dirt ? "LeafStep" : "Step",GetActorLocation(),bIsCrouched ? .08f : .22f);
        }
    }
}

void AExpeditionCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (auto* Mode=GetWorld()->GetAuthGameMode<AExpeditionGameMode>(); Mode && Mode->InAircraft) return;
    if (const auto* PC = Cast<AExpeditionPlayerController>(Controller))
    {
        CameraBoom->bEnableCameraLag=PC->SmoothCamera;
        FollowCamera->PostProcessSettings.bOverride_AutoExposureBias=true;
        FollowCamera->PostProcessSettings.AutoExposureBias=PC->ExposureBias;
    }
    if (Headlamp->IsVisible())
    {
        const FRotator Look=GetBaseAimRotation();
        Headlamp->SetWorldLocationAndRotation(GetPawnViewLocation()+Look.Vector()*19,Look);
    }
    UpdateCombat(DeltaSeconds);
    const bool WasReloading=Gun.Reloading;
    Gun.Step(DeltaSeconds);
    if (WasReloading && !Gun.Reloading && Gun.Loaded>0)
    {
        auto* State=GetGameInstance<UExpeditionGameInstance>();
        if (State->CityTrail().Has("Hit") && !State->CityTrail().Has("Reload") && State->RecordCampaignEvent(TEXT("Reload")))
            if (auto* Game=GetWorld()->GetAuthGameMode<AExpeditionGameMode>()) { Game->RefreshCity(); Game->Checkpoint(); }
    }
    const float Speed = GetVelocity().Size2D();
    AnimateStride(DeltaSeconds,Speed);
    const bool Armed = EquippedWeapon=="Machete";
    const bool RifleEquipped=EquippedWeapon=="Carbine";
    if (BladeVisual) BladeVisual->SetVisibility(Armed);
    if (RifleVisual) RifleVisual->SetVisibility(RifleEquipped);
    WeaponMesh->SetVisibility((RifleEquipped && !RifleVisual) || (Armed && !BladeVisual),false);
    WeaponMesh->SetRelativeScale3D(Armed ? FVector(.72,.04,.085) : FVector(.88,.095,.125));
    ReachTime=FMath::Max(0.f,ReachTime-DeltaSeconds);
    const float Reach=FMath::Sin(PI*ReachTime/.64f);
    const float Refill=Gun.Reloading ? FMath::Sin(PI*Gun.Delay/Gun.ReloadTime) : 0;
    WorkingArm->SetRelativeLocationAndRotation(FVector(23+12*Reach,-15+19*Refill,29-7*Reach),FRotator(11*Reach-34*Refill,22*Refill,0));
    const float Kick = Gun.Reloading ? -40*FMath::Sin(PI*Gun.Delay/1.45f) : 55*Gun.Delay;
    WeaponMesh->SetRelativeRotation(FRotator(Kick+(bAiming ? GetBaseAimRotation().GetNormalized().Pitch : -12),0,0));
    FollowCamera->SetFieldOfView(FMath::FInterpTo(FollowCamera->FieldOfView,Viewfinder ? Focal : bAiming ? 61.f : 90.f,DeltaSeconds,12.f));
    if (Armed || (Blade.Unarmed && Blade.Remaining>0 && EquippedWeapon.IsNone())) TickBlade(DeltaSeconds);
    else if (Blade.Remaining>0 || Blade.Blocking) Blade={};
    if (Stamina <= 0) Exhausted = true;
    if (Stamina >= 20) Exhausted = false;
    auto& Body=GetGameInstance<UExpeditionGameInstance>()->Records;
    const bool bRunning = Body.Fracture<=0 && Body.Water>0 &&  bSprintRequested && !Evasion.Active() && !Blade.Blocking && !bAiming && !bIsCrouched && !Exhausted && GetVelocity().SizeSquared2D() > 100.f;
    Stamina = FMath::Clamp(Stamina + (bRunning ? -16.f : Blade.Blocking || Blade.Remaining>0 || Evasion.Time>0 ? 0.f : 12.f*Care::Mobility(Body)/(1+Body.Bleed)) * DeltaSeconds, 0.f, 100.f);
    GetCharacterMovement()->MaxWalkSpeed = (bAiming ? 245.f : bRunning ? 700.f : 420.f)*Care::Mobility(Body);
    GetCharacterMovement()->MaxWalkSpeedCrouched=175*Care::Mobility(Body);
    if (auto* Game=GetWorld()->GetAuthGameMode<AExpeditionGameMode>(); Game && !Game->InScene())
    {
        Health=FMath::Max(0.f,Health-Care::Advance(Body,DeltaSeconds,bRunning));
        if (Health<=0)
            if (auto* PC=Cast<AExpeditionPlayerController>(Controller); PC && !PC->Panel.IsNone()) PC->CloseMenu();
    }
}
void AExpeditionCharacter::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    for (int32 Axis=0; Axis<8; ++Axis)
    {
        FInputActionBinding Binding(FName(*FString::Printf(TEXT("Cut%d"),Axis)),IE_Pressed);
        Binding.ActionDelegate.GetDelegateForManualSet().BindUObject(this,&AExpeditionCharacter::Swing,Axis);
        Input->AddActionBinding(Binding);
    }
    Input->BindAction("SquadOrder",IE_Pressed,this,&AExpeditionCharacter::SquadOrder);
    Input->BindAction("Dodge",IE_Pressed,this,&AExpeditionCharacter::Dodge);
    Input->BindAction("LockTarget",IE_Pressed,this,&AExpeditionCharacter::LockTarget);
    Input->BindAction("SwitchWeapon",IE_Pressed,this,&AExpeditionCharacter::SwitchWeapon);
    Input->BindAction("Fire",IE_Pressed,this,&AExpeditionCharacter::Fire);
    Input->BindAction("Reload",IE_Pressed,this,&AExpeditionCharacter::Reload);
    Input->BindAction("Aim",IE_Pressed,this,&AExpeditionCharacter::Aim);
    Input->BindAction("Aim",IE_Released,this,&AExpeditionCharacter::Lower);
    Input->BindAxis("MoveForward", this, &AExpeditionCharacter::MoveForward);
    Input->BindAxis("MoveRight", this, &AExpeditionCharacter::MoveRight);
    Input->BindAxis("StickYaw",this,&AExpeditionCharacter::StickYaw);
    Input->BindAxis("StickPitch",this,&AExpeditionCharacter::StickPitch);
    Input->BindAxis("Turn", this, &AExpeditionCharacter::TurnView);
    Input->BindAxis("LookUp", this, &AExpeditionCharacter::PitchView);
    Input->BindAxis("Zoom", this, &AExpeditionCharacter::ZoomCamera);
    Input->BindAction("Jump", IE_Pressed, this, &ACharacter::Jump);
    Input->BindAction("Jump", IE_Released, this, &ACharacter::StopJumping);
    Input->BindAction("Sprint", IE_Pressed, this, &AExpeditionCharacter::StartSprint);
    Input->BindAction("Sprint", IE_Released, this, &AExpeditionCharacter::StopSprint);
    Input->BindAction("Crouch", IE_Pressed, this, &AExpeditionCharacter::StartCrouch);
    Input->BindAction("Crouch", IE_Released, this, &AExpeditionCharacter::StopCrouch);
    Input->BindAction("Photograph",IE_Pressed,this,&AExpeditionCharacter::CameraEvidence);
    Input->BindAction("Interact", IE_Pressed, this, &AExpeditionCharacter::Interact);
}
void AExpeditionCharacter::SquadOrder()
{
    if (auto* Raid=GetWorld()->GetAuthGameMode<AExpeditionGameMode>()) Raid->CommandSquad();
}
void AExpeditionCharacter::StickYaw(float Value)
{
    if (auto* PC=Cast<AExpeditionPlayerController>(Controller))
        AddControllerYawInput(Value*PC->StickScale*GetWorld()->GetDeltaSeconds()*67);
}
void AExpeditionCharacter::StickPitch(float Value)
{
    if (auto* PC=Cast<AExpeditionPlayerController>(Controller))
        AddControllerPitchInput(Value*PC->StickScale*GetWorld()->GetDeltaSeconds()*(PC->InvertPitch ? 52 : -52));
}
void AExpeditionCharacter::TurnView(float Value)
{
    const auto* PC=Cast<AExpeditionPlayerController>(Controller);
    AddControllerYawInput(Value*(PC ? PC->Sensitivity : 1.f));
}
void AExpeditionCharacter::PitchView(float Value)
{
    const auto* PC=Cast<AExpeditionPlayerController>(Controller);
    AddControllerPitchInput(Value*(PC ? PC->Sensitivity : 1.f)*(PC && PC->InvertPitch ? -1.f : 1.f));
}
void AExpeditionCharacter::MoveForward(float Value) { if (Controller && Value != 0.f) AddMovementInput(FRotationMatrix(FRotator(0.f, Controller->GetControlRotation().Yaw, 0.f)).GetUnitAxis(EAxis::X), Value); }
void AExpeditionCharacter::MoveRight(float Value) { if (Controller && Value != 0.f) AddMovementInput(FRotationMatrix(FRotator(0.f, Controller->GetControlRotation().Yaw, 0.f)).GetUnitAxis(EAxis::Y), Value); }
void AExpeditionCharacter::StartSprint() { bSprintRequested = true; }
void AExpeditionCharacter::StopSprint() { bSprintRequested = false; }
void AExpeditionCharacter::StartCrouch() { Crouch(); }
void AExpeditionCharacter::StopCrouch() { UnCrouch(); }
void AExpeditionCharacter::ZoomCamera(float Value) { if (Viewfinder) { Focal=FMath::Clamp(Focal-Value*6,24.f,78.f); return; } if (Value != 0.f) CameraBoom->TargetArmLength = FMath::Clamp(CameraBoom->TargetArmLength - Value * 40.f, 200.f, 600.f); }
void AExpeditionCharacter::RestoreHealth(float Amount) { Health = FMath::Clamp(Health + FMath::Max(0.f, Amount), 0.f, 100.f); }
bool AExpeditionCharacter::ConsumeStamina(float Amount) { if (Amount < 0.f || Stamina < Amount) return false; Stamina -= Amount; return true; }
int32 AExpeditionCharacter::LoadUnits() const
{
    int32 Total=Pack::AmmoUnits(Gun.Spare);
    for (const auto& Stack:Inventory)
        Total+=Pack::Units(TCHAR_TO_UTF8(*Stack.Key.ToString()))*Stack.Value;
    return Total;
}

bool AExpeditionCharacter::CanCarry(FName Key,int32 Count) const
{
    return Pack::Fits(LoadUnits(),Pack::Units(TCHAR_TO_UTF8(*Key.ToString())),Count);
}

void AExpeditionCharacter::AddItem(FName ItemId,int32 Quantity)
{
    if (ItemId.IsNone() || Quantity<=0) return;
    const auto& Item=Pack::Find(TCHAR_TO_UTF8(*ItemId.ToString()));
    auto& Log=GetGameInstance<UExpeditionGameInstance>()->Records;
    if (FieldOps::Evidence(Item))
    {
        if (Log.Archive.Contains(ItemId)) return;
        Log.File(ItemId,UTF8_TO_TCHAR(Item.Found));
        Quantity=1;
    }
    if (CanCarry(ItemId,Quantity)) Inventory.FindOrAdd(ItemId)+=Quantity;
    else if (auto* Raid=GetWorld()->GetAuthGameMode<AExpeditionGameMode>())
        Raid->Notify(Item.Group==Pack::Documents ? TEXT("Pack full    /    Digital copy archived") : TEXT("Pack full"));
}

void AExpeditionCharacter::SwitchWeapon()
{
    if (Blade.Remaining>0 || Evasion.Active()) return;
    const FName Next=EquippedWeapon!="Machete" && Inventory.Contains("Machete") ? FName("Machete") :
        EquippedWeapon!="Carbine" && Inventory.Contains("Carbine") && (GetGameInstance<UExpeditionGameInstance>()->CampaignPart()<=1 || GetGameInstance<UExpeditionGameInstance>()->CityTrail().Has("Issue")) ?
        FName("Carbine") : NAME_None;
    ResetAction();
    EquippedWeapon=Next;
}
bool AExpeditionCharacter::SetGear(FName Item)
{
    if (!Item.IsNone() && (Item!="Headlamp" || Inventory.FindRef(Item)<=0)) return false;
    EquippedGear=Item;
    Headlamp->SetVisibility(!Item.IsNone());
    return true;
}
void AExpeditionCharacter::Aim()
{
    if (Evasion.Active()) return;
    if (EquippedWeapon=="Machete")
    {
        if (Blade.Remaining<=0)
        {
            Blade.Blocking = true;
            Blade.GuardTime = 0;
            bUseControllerRotationYaw = true;
            GetCharacterMovement()->bOrientRotationToMovement = false;
        }
        return;
    }
    if (EquippedWeapon != "Carbine") return;
    bAiming = bUseControllerRotationYaw = true;
    GetCharacterMovement()->bOrientRotationToMovement = false;
}
void AExpeditionCharacter::Lower()
{
    Blade.Blocking = false;
    bAiming = false;
    bUseControllerRotationYaw = Locked.IsValid();
    GetCharacterMovement()->bOrientRotationToMovement = !Locked.IsValid();
}
void AExpeditionCharacter::ResetAction()
{
    Viewfinder=false;
    ReleaseLock();
    Lower();
    Evasion = {};
    FocusActor.Reset();
    NextProbe=0;
    LandingPulse = ParryPulse = HitFlash = 0;
    Blade = {};
    StopSprint();
    StopJumping();
    Gun.Delay = 0;
    Gun.Reloading = false;
}
void AExpeditionCharacter::Reload()
{
    if (Evasion.Active() || EquippedWeapon!="Carbine") return;
    Gun.Reload();
    if (!Gun.Spare && !Gun.Reloading)
        if (auto* Raid=GetWorld()->GetAuthGameMode<AExpeditionGameMode>()) Raid->Notify(TEXT("No reserve ammunition"));
}
void AExpeditionCharacter::Swing(int32 Axis)
{
    if (Evasion.Active() || EquippedWeapon!="Machete" || !Controller) return;
    if (!Blade.Start(Axis,Stamina))
    {
        if (Axis>=0 && Axis<8 && Stamina<RaidCombat::Cuts[Axis].Cost)
            if (auto* Raid=GetWorld()->GetAuthGameMode<AExpeditionGameMode>()) Raid->Notify(TEXT("Recover stamina"));
        return;
    }
    ConsumeStamina(RaidCombat::Cuts[Axis].Cost);
    SetActorRotation(FRotator(0,Controller->GetControlRotation().Yaw,0));
}

void AExpeditionCharacter::TickBlade(float Seconds)
{
    const auto& Cut = Blade.Current();
    const bool Contact = Blade.Step(Seconds);
    const float Arc = Blade.Pending ? -(Blade.Remaining-Cut.Recovery)/Cut.Windup :
        FMath::Sin(PI*Blade.Remaining/Cut.Recovery);
    if (Blade.Unarmed)
    {
        const float Extension=Blade.Pending ? 1-Blade.PhaseLeft() : Blade.PhaseLeft();
        WorkingArm->SetRelativeLocationAndRotation(FVector(23+33*Extension,-15,29+9*Extension),FRotator(0,0,0));
    }
    else WeaponMesh->SetRelativeRotation(Blade.Blocking ? FRotator(62,42,0) :
        FRotator(Cut.Pitch*Arc,Cut.Yaw*Arc,0));
    if (!Contact) return;
    auto* Raid = GetWorld()->GetAuthGameMode<AExpeditionGameMode>();
    if (Raid && !Blade.Unarmed) Raid->Sound("Blade",GetActorLocation());
    FHitResult Hit;
    const FVector Start = GetActorLocation()+FVector(0,0,14);
    const FVector End = Start+GetActorForwardVector()*(Cut.Reach-29);
    if (GetWorld()->SweepSingleByChannel(Hit,Start,End,FQuat::Identity,ECC_Visibility,
        FCollisionShape::MakeSphere(29),FCollisionQueryParams(NAME_None,false,this)))
    {
        if (auto* Enemy = Cast<AArchiveGuard>(Hit.GetActor()))
        {
            if (Blade.Unarmed)
            {
                Enemy->Strike(Cut.Damage);
                if (Raid) Raid->Feedback=TEXT("Jab landed");
                return;
            }
            auto& Log=GetGameInstance<UExpeditionGameInstance>()->Records;
            const int32 Quality=Log.Quality("Machete");
            Enemy->Strike(Quality<25 ? Cut.Damage*3/4 : Cut.Damage);
            Log.Condition.Add("Machete",FMath::Max(0,Quality-1));
            if (Raid) Raid->Feedback = Enemy->Brain.State==RaidCombat::Mode::Down ? TEXT("Trail clear") : TEXT("Hit");
        }
    }
}
void AExpeditionCharacter::Fire()
{
    if (Evasion.Active() || UGameplayStatics::IsGamePaused(this)) return;
    if (Viewfinder) { if (auto* Game=GetWorld()->GetAuthGameMode<AExpeditionGameMode>()) Game->Photograph(); return; }
    if (EquippedWeapon.IsNone())
    {
        auto* Game=GetWorld()->GetAuthGameMode<AExpeditionGameMode>();
        if (!Game || Game->InScene() || !Controller || Evasion.Active()) return;
        if (Blade.Start(0,Stamina,true))
        {
            ConsumeStamina(Blade.Current().Cost);
            SetActorRotation(FRotator(0,Controller->GetControlRotation().Yaw,0));
        }
        else if (Stamina<RaidCombat::Jab.Cost) Game->Notify(TEXT("Recover stamina"));
        return;
    }
    if (EquippedWeapon=="Machete") { Swing(0); return; }
    auto* Raid = GetWorld()->GetAuthGameMode<AExpeditionGameMode>();
    auto* PC = Cast<APlayerController>(Controller);
    if (!PC || !Raid || Raid->InScene() || (Raid->RaidOver && !GetGameInstance<UExpeditionGameInstance>()->CityTrail().Has("Issue")) || EquippedWeapon!="Carbine") return;
    if (!Gun.Shoot())
    {
        if (!Gun.Loaded && !Gun.Reloading) Raid->Notify(Gun.Spare ? TEXT("Empty magazine   /   R to reload") : TEXT("Out of ammunition"));
        return;
    }
    FVector Eye;
    FRotator Sight;
    PC->GetPlayerViewPoint(Eye,Sight);
    SetActorRotation(FRotator(0,Sight.Yaw,0));
    FCollisionQueryParams Params(NAME_None,false,this);
    FHitResult Hit;
    const auto& Body=GetGameInstance<UExpeditionGameInstance>()->Records;
    Sight.Yaw+=FMath::Sin(GetWorld()->GetTimeSeconds()*6)*(Body.Bleed*.46f+(Body.Burn>0?.75f:0));
    FVector End = Eye + Sight.Vector()*8000;
    if (GetWorld()->LineTraceSingleByChannel(Hit,Eye,End,ECC_Visibility,Params))
        End = Hit.ImpactPoint + Sight.Vector()*2;
    // Resolve the shot again from the shoulder so the camera cannot shoot through cover.
    const FVector Start = GetActorLocation()+GetActorRightVector()*20+FVector(0,0,38);
    auto& Records=GetGameInstance<UExpeditionGameInstance>()->Records;
    Records.Condition.Add("Carbine",FMath::Max(0,Records.Quality("Carbine")-1));
    Raid->Gunshot = true;
    if (GetWorld()->LineTraceSingleByChannel(Hit,Start,End,ECC_Visibility,Params))
    {
        End = Hit.ImpactPoint;
        Raid->RangeHit(Hit.GetActor(),bAiming);
        if (auto* Guard = Cast<AArchiveGuard>(Hit.GetActor()))
        {
            Guard->Strike(Hit.GetComponent()->GetFName()=="Helmet" ? 100 : 50);
            Raid->Feedback = Guard->Brain.State==RaidCombat::Mode::Down ? TEXT("Guard down") : TEXT("Hit");
        }
    }
    RaidTracer(GetWorld(),Start,End);
    PC->AddPitchInput(bAiming ? -.32f : -.85f);
}
bool AExpeditionCharacter::FocusPrompt(FExpeditionPrompt& Info)
{
    auto* Target=InteractionTarget();
    if (!IsValid(Target)) return false;
    Info=IExpeditionInteractable::Execute_GetPrompt(Target,this);
    if (Info.DisplayName.IsEmpty()) Info.DisplayName=FText::FromString(Target->GetHumanReadableName());
    if (Info.Action.IsEmpty()) Info.Action=FText::FromString(TEXT("Interact"));
    if (Evasion.Active() || Blade.Remaining>0)
    {
        Info.bAvailable=false;
        Info.Reason=FText::FromString(TEXT("Finish your move"));
    }
    return true;
}

void AExpeditionCharacter::Interact()
{
    if (auto* Mode=GetWorld()->GetAuthGameMode<AExpeditionGameMode>())
        if (!UGameplayStatics::IsGamePaused(this) && !Mode->InScene() && Mode->Front.Decode(*this)) return;
    // Revalidate the displayed actor before committing. Never transfer an input
    // to a different object that just entered the crosshair.
    const auto Previous=FocusActor;
    FocusFrame=MAX_uint64;
    NextProbe=0;
    FExpeditionPrompt Info;
    if (!FocusPrompt(Info) || Previous.IsStale() || (Previous.IsValid() && Previous!=FocusActor)) return;
    auto* Raid=GetWorld()->GetAuthGameMode<AExpeditionGameMode>();
    if(Info.bAvailable && Raid && Raid->Inquiry.Secondary(*this,FocusActor.Get()))return;
    if (!Info.bAvailable)
    {
        if (Raid) Raid->Notify(Info.Reason.IsEmpty() ? TEXT("Unavailable") : Info.Reason.ToString());
        return;
    }
    if (AActor* Target=FocusActor.Get())
    {
        if (Raid && Raid->Front.Intercept(*Raid,*this,Target)) return;
        ReachTime=.64f;
        IExpeditionInteractable::Execute_Interact(Target,this);
    }
    NextProbe=0;
}

AActor* AExpeditionCharacter::InteractionTarget() const
{
    auto* Raid=GetWorld()->GetAuthGameMode<AExpeditionGameMode>();
    if (UGameplayStatics::IsGamePaused(this) || (Raid && Raid->InScene())) return nullptr;
    const FVector Start=FollowCamera->GetComponentLocation();
    const FVector Forward=FollowCamera->GetForwardVector();
    const FVector Eye=GetPawnViewLocation();
    const float Now=GetWorld()->GetTimeSeconds();
    const bool Stable=Now<NextProbe && Eye.Equals(LastEye,.01) &&
        Start.Equals(LastView,.01) && Forward.Equals(LastForward,.00001);
    if (FocusFrame==GFrameCounter || Stable)
    {
        auto* Target=FocusActor.Get();
        return Target && !Target->IsHidden() && Target->GetActorEnableCollision() ? Target : nullptr;
    }
    FocusFrame=GFrameCounter;
    LastView=Start;
    LastEye=Eye;
    LastForward=Forward;
    NextProbe=Now+.05f;
    FocusActor.Reset();
    FHitResult Hit;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(Interaction), false, this);
    if (!GetWorld()->LineTraceSingleByChannel(Hit,Start,Start+Forward*1000.f,ECC_Visibility,Params))
        return nullptr;
    auto* Target=Hit.GetActor();
    if (const auto* Guard=Cast<AArchiveGuard>(Target); Guard && Guard->Brain.State!=RaidCombat::Mode::Down) return nullptr;
    if (!IsValid(Target) || Target->IsHidden() || !Target->Implements<UExpeditionInteractable>()) return nullptr;
    const double Distance=FVector::Dist(GetActorLocation(),Hit.ImpactPoint);
    const auto& Body=GetGameInstance<UExpeditionGameInstance>()->Records;
    if (Distance>(Body.Burn>0 || Body.Fracture>0 ? 185 : 250)) return nullptr;
    FHitResult Sight;
    const bool Blocked=GetWorld()->LineTraceSingleByChannel(Sight,GetPawnViewLocation(),Hit.ImpactPoint,ECC_Visibility,Params)
        && Sight.GetActor()!=Target;
    if (!Interaction::Reachable(Distance,Blocked)) return nullptr;
    FocusActor=Target;
    return Target;
}
