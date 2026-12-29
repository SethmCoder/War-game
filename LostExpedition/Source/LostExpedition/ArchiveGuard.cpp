#include "ArchiveGuard.h"
#include "FieldPose.h"
#include "ExpeditionGameMode.h"
#include "ExpeditionCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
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
    if (auto* Raid = World->GetAuthGameMode<AExpeditionGameMode>()) Raid->Sound("Carbine",Start,.6f);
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
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Round(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    auto Part = [&](FName Name,FVector Offset,FVector Size,bool Hard=false)
    {
        auto* Mesh = CreateDefaultSubobject<UStaticMeshComponent>(Name);
        Mesh->SetupAttachment(RootComponent);
        Mesh->SetStaticMesh(Hard ? Shape.Object : Round.Object);
        Mesh->SetRelativeLocation(Offset);
        Mesh->SetRelativeScale3D(Size/100.);
        Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
        Mesh->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
        return Mesh;
    };
    Part("Armor",{0,0,16},{38,53,69});
    Part("Carrier",{-5,0,22},{33,44,47},true);
    Part("Helmet",{1,0,64},{29,28,34});
    Part("Visor",{14,0,66},{6,25,8},true);
    Left = Part("Left",{0,-11,-28},{21,21,46});
    Right = Part("Right",{0,11,-28},{21,21,46});
    LeftShin = Part("LeftShin",{0,-11,-60},{17,16,44});
    RightShin = Part("RightShin",{0,11,-60},{17,16,44});
    LeftBoot = Part("LeftBoot",{5,-11,-82},{31,15,16});
    RightBoot = Part("RightBoot",{5,11,-82},{31,15,16});
    Rifle = Part("Rifle",{42,19,26},{84,8,10},true);
    Part("Collar",{0,0,47},{26,33,12});
    Part("Hair",{0,0,76},{30,29,13});
    Part("EarLeft",{0,-14,64},{7,4,9});
    Part("EarRight",{0,14,64},{7,4,9});
    Part("Belt",{-1,0,-6},{36,45,10},true);
    Part("Radio",{-12,-22,31},{9,8,16},true);
    Sleeve=Part("Sleeve",{18,32,23},{52,14,18});
    Support=Part("Support",{30,-10,19},{16,56,14});
}

void AArchiveGuard::Deploy(FName Key,FVector Start,float Span,float AimSeconds,bool Defeated)
{
    Id = Key;
    Civilian=false;
    CityPost=Key.ToString().StartsWith(TEXT("City.Watch.")) || Key.ToString().StartsWith(TEXT("Island.Watch."));
    Origin = LastContact = Start;
    Limit = Span;
    Direction = 1;
    Windup = AimSeconds;
    Stride = Fall = 0;
    Brain = {};
    Senses = {};
    PostDelay=0;
    Investigated.Reset();
    if (Defeated) Brain.Hit(100);
    SetActorHiddenInGame(Defeated);
    SetActorEnableCollision(!Defeated);
    SetActorLocationAndRotation(Start,FRotator(0,90,0));
    const FLinearColor Fabric = Key.IsNone() ? FLinearColor(.09,.22,.16) : FLinearColor(.35,.12,.065);
    TArray<UStaticMeshComponent*> Parts;
    GetComponents(Parts);
    for (auto* Part : Parts)
    {
        if (Cast<UMaterialInstanceDynamic>(Part->GetMaterial(0))) continue;
        if (auto* Mat = Part->CreateDynamicMaterialInstance(0))
            Mat->SetVectorParameterValue(TEXT("Color"),Part->GetFName()=="Visor" ?
                FLinearColor(.035,.055,.065) : (Part==Rifle || Part==LeftBoot || Part==RightBoot) ? FLinearColor(.04,.05,.06) : Fabric);
    }
    if (CityPost || Key=="FA.Watch" || Key=="PK.Watch" || Key=="GC.Guard" || Key=="GF.Guard" || Key=="BW.Guard" || Key=="DC.Guard" || Key=="HC.Watch")
        Rifle->SetRelativeScale3D(FVector(.86,.055,.035));
    Pose(0,0,false);
}

FVector AArchiveGuard::Muzzle() const
{
    return Rifle->GetComponentLocation()+Rifle->GetForwardVector()*42;
}

void AArchiveGuard::SetCivilian(FLinearColor Shirt)
{
    Civilian=true;
    Sleeve->SetRelativeScale3D(FVector(.54,.155,.16));
    Support->SetRelativeScale3D(FVector(.54,.155,.16));
    SetActorEnableCollision(false);
    TArray<UStaticMeshComponent*> Parts;
    GetComponents(Parts);
    for (auto* Part : Parts)
    {
        const FName Key = Part->GetFName();
        if (Part==Rifle || Key=="Carrier" || Key=="Visor")
            Part->SetVisibility(false);
        else if (auto* Mat = Cast<UMaterialInstanceDynamic>(Part->GetMaterial(0)))
        {
            if (Key=="Belt" || Key=="Hair" || Key=="Radio") Mat->SetVectorParameterValue("Color",FLinearColor(.035,.025,.02));
            if (Key=="Helmet" || Key=="EarLeft" || Key=="EarRight") Mat->SetVectorParameterValue("Color",FLinearColor(.31,.17,.10));
            if (Key=="Sleeve" || Key=="Support" || Key=="Armor") Mat->SetVectorParameterValue("Color",Shirt);
        }
    }
}

void AArchiveGuard::Strike(int Damage)
{
    Brain.Hit(Damage);
    if (Brain.State != Mode::Down) return;
    GetGameInstance<UExpeditionGameInstance>()->CompletedObjectives.AddUnique(Id);
    SetActorEnableCollision(!Id.IsNone() && !Civilian);
}

void AArchiveGuard::Pose(float Delta,float Speed,bool Raised)
{
    Stride = FMath::Fmod(Stride+Field::CycleSpeed(Speed,false)*Delta,2.f*PI);
    Field::PositionLeg(-1,Stride,Speed,90,false,false,Left,LeftShin,LeftBoot);
    Field::PositionLeg(1,Stride,Speed,90,false,false,Right,RightShin,RightBoot);
    if (Civilian)
    {
        const float Swing=FMath::Sin(Stride)*FMath::Min(32.f,Speed*.12f);
        auto Arm=[&](UStaticMeshComponent* Limb,int Side,float Pitch)
        {
            const FRotator Angle(Pitch,0,0);
            Limb->SetRelativeLocationAndRotation(FVector(0,Side*25,36)+Angle.Vector()*22,Angle);
        };
        Arm(Sleeve,1,Raised ? -14+7*FMath::Sin(Stride) : -87+Swing);
        Arm(Support,-1,-87-Swing);
    }
    Rifle->SetRelativeRotation(FRotator(Raised ? 0 : -27,0,0));
    if (Brain.State == Mode::Down)
    {
        Fall = FMath::Min(1.f,Fall+Delta*2.4f);
        FVector At = GetActorLocation();
        At.Z = Origin.Z - 69*Fall;
        SetActorLocationAndRotation(At,FRotator(90*Fall,GetActorRotation().Yaw,0));
    }
}

bool AArchiveGuard::Observe(AExpeditionCharacter* Player,float Delta,float Range,bool& Heard)
{
    if(const auto* Game=GetWorld()->GetAuthGameMode<AExpeditionGameMode>())
    {
        const auto* State=GetGameInstance<UExpeditionGameInstance>();
        if(State->CompletedObjectives.Contains(Game->WorkKey(State->CampaignPart()*1000,9)) && Player->bIsCrouched)Range*=.82f;
        Range*=Game->Inquiry.Sight(State->CompletedObjectives,State->CampaignPart(),Player->bIsCrouched,GetWorld()->GetTimeSeconds());
    }
    const FVector Eye = GetActorLocation()+FVector(0,0,50);
    const FVector Target = Player->GetActorLocation()+FVector(0,0,22);
    const FVector Offset = Target-Eye;
    const float Distance = Offset.Size();
    const float Facing = FVector::DotProduct(GetActorForwardVector(),Offset.GetSafeNormal2D());
    FCollisionQueryParams Query(NAME_None,false,this);
    Query.AddIgnoredActor(Player);
    const bool Clear = Distance<FMath::Max(1150.f,Range) &&
        !GetWorld()->LineTraceTestByChannel(Eye,Target,ECC_Visibility,Query);
    Heard |= Player->GetCharacterMovement()->IsMovingOnGround() &&
        Field::HearsFootsteps(Distance,Player->GetVelocity().Size2D(),Player->bIsCrouched,!Clear);
    const bool Spotted = Senses.Update(Delta,Distance,Facing,Range,Player->bIsCrouched,Clear,Heard);
    if (Spotted) LastContact=Target;
    else if (Heard)
        LastContact=FVector(FMath::GridSnap(Target.X,300.),FMath::GridSnap(Target.Y,300.),Target.Z);
    return Spotted;
}

void AArchiveGuard::AdvanceBlade(float Delta,AExpeditionCharacter* Player,bool Loud)
{
    if (Brain.State==Mode::Down) { Pose(Delta,0,false); return; }
    const FVector Gap = Player->GetActorLocation()-GetActorLocation();
    const FVector Forward = Gap.GetSafeNormal2D();
    const float Range = Gap.Size2D();
    FCollisionQueryParams Check(NAME_None,false,this);
    Check.AddIgnoredActor(Player);
    bool Heard = Loud && Range<2000;
    const bool Visible = Observe(Player,Delta,1050,Heard);
    const bool Attack = Brain.Step(Delta,Visible && Range<183,Visible || Heard,Windup);
    const bool Free = Brain.State==Mode::Patrol || Brain.State==Mode::Search;
    const bool Searching = Brain.State==Mode::Search;
    FVector Post=Origin;
    if (CityPost && Limit>0 && !Searching && !Visible && !Heard)
    {
        if (FMath::Abs(GetActorLocation().Y-Origin.Y-Limit*Direction)<64) Direction*=-1;
        Post.Y+=Limit*Direction;
    }
    const FVector ToGoal = (Searching || Visible || Heard ? LastContact : Post)-GetActorLocation();
    const bool Move = Free && ToGoal.Size2D()>(Visible ? 175 : 55);
    const FVector Heading = ToGoal.GetSafeNormal2D();
    if (Visible || Move || Heard) SetActorRotation(Heading.Rotation());
    else if (Free && !Searching) SetActorRotation(FRotator(0,180,0));
    if (Move)
    {
        const FVector Motion = Heading*FMath::Min(Delta*230.f,float(ToGoal.Size2D())-(Visible ? 152.f : 45.f));
        if (!GetWorld()->LineTraceTestByChannel(GetActorLocation(),GetActorLocation()+Motion+Heading*35,ECC_Visibility,Check))
            AddActorWorldOffset(Motion);
    }
    Pose(Delta,Move ? 175 : 0,Attack);
    if (Brain.State==Mode::Aim) Rifle->SetRelativeRotation(FRotator(62,0,0));
    if (Attack)
    {
        const bool Facing = FVector::DotProduct(Player->GetActorForwardVector(),-Forward)>.32;
        const int Loss = Player->Blade.Defend(Player->Stamina,Facing);
        Player->Wound(Loss);
        if (!Loss) { Player->ParryPulse=.24f; Brain.Enter(Mode::Flinch,1.5f); }
        if (auto* Raid = GetWorld()->GetAuthGameMode<AExpeditionGameMode>())
        {
            Raid->Sound("Blade",GetActorLocation());
            Raid->Feedback = !Loss ? TEXT("Parried   /   Counter now") : Loss==5 ? TEXT("Blocked") : TEXT("Wounded");
        }
    }
}

void AArchiveGuard::CheckPost(const TArray<TObjectPtr<AArchiveGuard>>& Posts,float Delta)
{
    PostDelay-=Delta;
    if (PostDelay>0 || Brain.State!=Mode::Patrol || IsHidden()) return;
    PostDelay=.45f;
    for (AArchiveGuard* Other:Posts)
    {
        if (!Other || Other==this || Other->IsHidden()) continue;
        const FVector Position=Other->GetActorLocation();
        const FVector Gap=Position-GetActorLocation();
        const float Distance=Gap.Size();
        const bool Report=Field::CanRespond(true,Other->Senses.Tracking,Investigated.Contains(Other->Id),Distance);
        if (!Report)
        {
            if (Other->Brain.State!=Mode::Down || Investigated.Contains(Other->Id)) continue;
            FCollisionQueryParams Query(NAME_None,false,this);
            Query.AddIgnoredActor(Other);
            const bool Clear=!GetWorld()->LineTraceTestByChannel(GetActorLocation()+FVector(0,0,50),
                Position+FVector(0,0,12),ECC_Visibility,Query);
            if (!Field::NoticeCasualty(Distance,FVector::DotProduct(Gap.GetSafeNormal2D(),GetActorForwardVector()),Clear,false)) continue;
        }
        // Investigate the reporting post or body, never the unseen player's position.
        if (!Report) Investigated.Add(Other->Id);
        LastContact=Position;
        Brain.Enter(Mode::Search,4);
        Senses.Awareness=FMath::Max(.45f,Senses.Awareness);
        return;
    }
}

void AArchiveGuard::Advance(float Delta,AExpeditionCharacter* Player,bool Noise,bool Staging)
{
    if (Brain.State == Mode::Down) { Pose(Delta,0,false); return; }
    const FVector Here = GetActorLocation();
    const FVector Target = Player->GetActorLocation() + FVector(0,0,22);
    const FVector Offset = Target - Here;
    bool Heard = Noise;
    FCollisionQueryParams Params(NAME_None,false,this);
    Params.AddIgnoredActor(Player);
    const bool Visible = !Staging && Observe(Player,Delta,1800,Heard);
    const bool Fire = !Staging && Brain.Step(Delta,Visible,Heard,Windup);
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
            if (Raid->EngageDetail(this,Target)) return;
        FHitResult Hit;
        const bool Blocked = GetWorld()->LineTraceSingleByChannel(Hit,Muzzle(),Target,ECC_Visibility,Params);
        RaidTracer(GetWorld(),Muzzle(),Blocked ? Hit.ImpactPoint : Target);
        if (!Blocked) Player->Wound(18);
    }
}

FExpeditionPrompt AArchiveGuard::GetPrompt_Implementation(AExpeditionCharacter* Player) const
{
    FExpeditionPrompt Info;
    Info.DisplayName=FText::FromString(TEXT("Guard kit"));
    Info.Action=FText::FromString(TEXT("Recover field dressing"));
    const FName Key(*(FString(TEXT("Searched."))+Id.ToString()));
    const bool Search=Player && !Civilian && !Id.IsNone() && Brain.State==Mode::Down &&
        !GetGameInstance<UExpeditionGameInstance>()->CompletedObjectives.Contains(Key);
    Info.bAvailable=Search && Player->CanCarry("Field dressing",1);
    Info.Reason=FText::FromString(Search ? TEXT("Pack full") : TEXT("Unavailable"));
    return Info;
}

void AArchiveGuard::Interact_Implementation(AExpeditionCharacter* Player)
{
    if (!GetPrompt_Implementation(Player).bAvailable) return;
    Player->AddItem("Field dressing",1);
    GetGameInstance<UExpeditionGameInstance>()->CompletedObjectives.AddUnique(FName(*(FString(TEXT("Searched."))+Id.ToString())));
    SetActorEnableCollision(false);
    if (auto* Game=GetWorld()->GetAuthGameMode<AExpeditionGameMode>()) Game->Notify(TEXT("Field dressing recovered"));
}
