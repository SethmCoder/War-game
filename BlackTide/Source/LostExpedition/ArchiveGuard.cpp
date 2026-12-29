#include "ArchiveGuard.h"
#include "ExpeditionGameMode.h"
#include "ExpeditionCharacter.h"
#include "ExpeditionGameInstance.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Engine/PointLight.h"
#include "Components/LightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

using RaidCombat::Mode;

void RaidTracer(UWorld* World, FVector Start, FVector End)
{
    const FVector Path = End - Start;
    if (Path.SizeSquared() < 1) return;
    auto* Trace = World->SpawnActor<AStaticMeshActor>();
    auto* Mesh = Trace->GetStaticMeshComponent();
    Mesh->SetMobility(EComponentMobility::Movable);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetCastShadow(false);
    Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
    if (auto* Mat = Mesh->CreateDynamicMaterialInstance(0))
        Mat->SetVectorParameterValue(TEXT("Color"),FLinearColor(8,3,.1));
    Trace->SetActorTransform(FTransform(Path.Rotation(),Start + Path*.5,FVector(Path.Size()/100.,.019,.019)));
    Trace->SetLifeSpan(.065f);
    auto* Flash = World->SpawnActor<APointLight>(Start,FRotator::ZeroRotator);
    auto* Light = Flash->GetLightComponent();
    Light->SetMobility(EComponentMobility::Movable);
    Light->SetCastShadows(false);
    Light->SetLightColor(FLinearColor(1,.42,.09));
    Light->SetIntensity(2600.f);
    Flash->SetLifeSpan(.055f);
}

AArchiveGuard::AArchiveGuard()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>("Pivot"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Shape(TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto Part = [&](FName Name,FVector Offset,FVector Size)
    {
        auto* Mesh = CreateDefaultSubobject<UStaticMeshComponent>(Name);
        Mesh->SetupAttachment(RootComponent);
        Mesh->SetStaticMesh(Shape.Object);
        Mesh->SetRelativeLocation(Offset);
        Mesh->SetRelativeScale3D(Size/100.);
        Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
        Mesh->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
        return Mesh;
    };
    Part("Armor",{0,0,12},{38,58,72});
    Part("Helmet",{0,0,68},{39,40,39});
    Part("Visor",{20,0,68},{6,38,13});
    Left = Part("Left",{0,-15,-55},{25,23,69});
    Right = Part("Right",{0,15,-55},{25,23,69});
    Rifle = Part("Rifle",{42,19,26},{84,10,13});
    Part("Sleeve",{18,32,23},{52,14,18});
    Part("Support",{30,-10,19},{16,56,14});
}

void AArchiveGuard::Deploy(FName Key,FVector Start,float Span,float AimSeconds,bool Defeated)
{
    Senses={};
    Id = Key;
    Origin = LastContact = Start;
    Limit = Span;
    Direction = 1;
    Windup = AimSeconds;
    Stride = Fall = 0;
    Brain = {};
    if (Defeated) Brain.Hit(100);
    SetActorHiddenInGame(Defeated);
    SetActorEnableCollision(!Defeated);
    SetActorLocationAndRotation(Start,FRotator(0,90,0));
    TArray<UStaticMeshComponent*> Parts;
    GetComponents(Parts);
    for (auto* Part : Parts)
    {
        if (Cast<UMaterialInstanceDynamic>(Part->GetMaterial(0))) continue;
        if (auto* Mat = Part->CreateDynamicMaterialInstance(0))
            Mat->SetVectorParameterValue(TEXT("Color"),Part->GetFName()=="Visor" ?
                FLinearColor(1,.15,.01) : Part == Rifle ? FLinearColor(.04,.05,.06) : (Key.IsNone()?FLinearColor(.085,.145,.095):FLinearColor(.35,.12,.065)));
    }
    Pose(0,0,false);
}

FVector AArchiveGuard::Muzzle() const
{
    return Rifle->GetComponentLocation()+Rifle->GetForwardVector()*42;
}

void AArchiveGuard::Strike(int Damage)
{
    Brain.Hit(Damage);
    if (Brain.State != Mode::Down) return;
    GetGameInstance<UExpeditionGameInstance>()->CompletedObjectives.AddUnique(Id);
    SetActorEnableCollision(false);
}

void AArchiveGuard::Pose(float Delta,float Speed,bool Raised)
{
    Stride += Speed * Delta * .065f;
    const float Swing = Speed > 0 ? 24*FMath::Sin(Stride) : 0;
    Left->SetRelativeRotation(FRotator(Swing,0,0));
    Right->SetRelativeRotation(FRotator(-Swing,0,0));
    Rifle->SetRelativeRotation(FRotator(Raised ? 0 : -27,0,0));
    if (Brain.State == Mode::Down)
    {
        Fall = FMath::Min(1.f,Fall+Delta*2.4f);
        FVector At = GetActorLocation();
        At.Z = Origin.Z - 69*Fall;
        SetActorLocationAndRotation(At,FRotator(90*Fall,GetActorRotation().Yaw,0));
    }
}

void AArchiveGuard::Advance(float Delta,AExpeditionCharacter* Player,bool Noise,bool Staging)
{
    if (Brain.State == Mode::Down) { Senses={}; Pose(Delta,0,false); return; }
    const FVector Here = GetActorLocation();
    const FVector Eye = Here + FVector(0,0,50);
    const FVector Target = Player->GetActorLocation() + FVector(0,0,22);
    const FVector Offset = Target - Eye;
    const double Range = Offset.Size();
    const bool Heard = Noise || (Player->GetVelocity().Size2D()>550 && Range<1100);
    FCollisionQueryParams Params(NAME_None,false,this);
    Params.AddIgnoredActor(Player);
    const auto* Director=GetWorld()->GetAuthGameMode<AExpeditionGameMode>();
    const float Scale=Director ? Director->Inquiry.Sight(GetGameInstance<UExpeditionGameInstance>()->CompletedObjectives,0,Player->bIsCrouched,GetWorld()->GetTimeSeconds()) : 1.f;
    const bool Visible = !Staging && Range < Scale*(Player->bIsCrouched ? 950 : 1800)
        && (Range < 320 || FVector::DotProduct(GetActorForwardVector(), Offset.GetSafeNormal2D()) > .42)
        && !GetWorld()->LineTraceTestByChannel(Eye,Target,ECC_Visibility,Params);
    const bool Track=Senses.Update(Delta,Range,FVector::DotProduct(GetActorForwardVector(),Offset.GetSafeNormal2D()),1800,Player->bIsCrouched,Visible,Heard);
    if (Visible || Heard) LastContact = Target;
    const bool Fire = !Staging && Brain.Step(Delta,Track,Heard,Windup);
    float Speed = 0;
    FRotator Facing = GetActorRotation();
    Facing.Pitch = Brain.State == Mode::Flinch ? 18 : 0;
    if (Brain.State == Mode::Patrol || Brain.State == Mode::Search)
    {
        const bool Searching = Brain.State == Mode::Search;
        const double Goal = Searching ? FMath::Clamp(LastContact.Y,Origin.Y-Limit,Origin.Y+Limit) : Origin.Y+Direction*Limit;
        const double Travel = FMath::Clamp(Goal-Here.Y,-Delta*125.,Delta*125.);
        SetActorLocation(Here+FVector(0,Travel,0));
        if (FMath::Abs(Travel) > .01) Speed = 125;
        if (!Searching && FMath::Abs(Goal-Here.Y)<4) Direction *= -1;
        Facing.Yaw = Searching ? (LastContact-Here).Rotation().Yaw : Direction*90;
    }
    else if (Visible) Facing.Yaw = Offset.Rotation().Yaw;
    SetActorRotation(Facing);
    Pose(Delta,Speed,Brain.State==Mode::Aim || Fire);
    if (Fire)
    {
        if (auto* Raid=GetWorld()->GetAuthGameMode<AExpeditionGameMode>())
        {
            Raid->Sound("Carbine",Muzzle());
            if(Raid->EngageDetail(this,Target))return;
        }
        FHitResult Hit;
        const bool Blocked = GetWorld()->LineTraceSingleByChannel(Hit,Muzzle(),Target,ECC_Visibility,Params);
        RaidTracer(GetWorld(),Muzzle(),Blocked ? Hit.ImpactPoint : Target);
        if (!Blocked) Player->Health = FMath::Max(0.f,Player->Health-18);
    }
}
