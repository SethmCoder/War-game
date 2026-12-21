#include "WardHistory.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ExpeditionGameMode.h"
#include "ExpeditionGameInstance.h"
#include "ExpeditionCharacter.h"
#include "ExpeditionPickup.h"
#include "ExpeditionPlayerController.h"
#include "ArchiveGuard.h"
#include "FieldKit.h"
#include "Namarra.h"
#include "IslandRules.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/PointLight.h"
#include "Components/LightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "InputCoreTypes.h"

bool AExpeditionGameMode::CheckMemory()
{
    auto* PC=Cast<AExpeditionPlayerController>(UGameplayStatics::GetPlayerController(this,0));
    auto* S=GetGameInstance<UExpeditionGameInstance>();
    auto* Ward=PC?Cast<AExpeditionCharacter>(PC->GetPawn()):nullptr;
    if(!Ward||!PC->Panel.IsNone()||Ward->Health<=0||S->Records.Helming||!ShotCamera)return false;
    auto& Journal=S->Records.Recollections;
    int Next=-1;
    for(int i:History::Timeline)
    {
        const auto& M=History::Entries[i];
        const FName Key(UTF8_TO_TCHAR(M.Id));
        if(Journal.FindRef(Key)==5)continue;
        if(!History::Eligible(i,S->StorySection(),S->CompletedObjectives,S->CollectedPickups,
            M.Part==2 && S->HasCampaignEvent(UTF8_TO_TCHAR(M.Trigger))))continue;
        if(!Journal.Contains(Key))Journal.Add(Key,1);
        if(Next<0 || Journal.FindRef(Key)>1)Next=i;
    }
    if(Next<0)return false;
    RecallScene(Next,false);
    return RecallIndex>=0;
}

void AExpeditionGameMode::RecallScene(int Index,bool Replay)
{
    if(Index<0||Index>=History::Count||InScene()||InAircraft||DrivingAid||!ShotCamera)return;
    auto* S=GetGameInstance<UExpeditionGameInstance>();
    auto& R=S->Records;
    const auto& M=History::Entries[Index];
    const FName Key(UTF8_TO_TCHAR(M.Id));
    const int State=R.Recollections.FindRef(Key);
    if(!History::MayPlay(State,Replay))return;
    RecallIndex=Index;
    Reviewing=Replay;
    MemoryEye=FVector(-210,0,148);
    RecallBeat=Replay?0:History::Resume(State);
    const bool Home=Index==3;
    const FVector Base=Landing+FVector(0,-30000,0);
    const FLinearColor Timber(.44,.22,.09),Cream(.82,.67,.42),Slate(.09,.16,.17);
    auto Prop=[&](FVector At,FVector Size,FLinearColor Tint,FName Model=NAME_None)
    {
        auto* A=GetWorld()->SpawnActor<AStaticMeshActor>();
        auto* Mesh=A->GetStaticMeshComponent();
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetStaticMesh(Block);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        A->SetActorLocation(Base+At);
        A->SetActorScale3D(Size/100.);
        if(!Model.IsNone())FieldKit::Attach(Mesh,Model);
        else if(auto* Mat=Mesh->CreateDynamicMaterialInstance(0))Mat->SetVectorParameterValue("Color",Tint);
        MemoryCast.Add(A);
    };
    Prop({0,0,-10},{940,950,20},Home?Timber:Slate);
    Prop({345,0,180},{24,940,360},Home?Cream:Slate);
    for(int Side:{-1,1})Prop({0,Side*455.,180},{712,22,360},Home?Cream:Slate);
    Prop({30,0,75},{115,265,10},Home?Timber:Slate);
    for(int Side:{-1,1})Prop({30,Side*110.,36},{78,8,72},Home?Timber:Slate);
    Prop({25,63,100},{37,41,40},Cream,UTF8_TO_TCHAR(M.Object));
    RecallObject=MemoryCast.Last();
    if(History::Format(Index)==History::Kind::Playable)
        Prop({15,-65,82},{64,62,3},Home?Cream:Timber);
    if(Home)
    {
        Prop({-84,0,43},{54,56,8},Timber);
        Prop({-112,0,61},{6,56,74},Timber);
        for(int i=-1;i<=1;i++) Prop({22,i*78.,82},{33,33,3},Cream);
        Prop({20,-45,89},{26,26,17},Slate);
        for(int i=0;i<4;i++)Prop({320,-200.+i*120,150},{24,84,124},Timber);
    }
    else Prop({225,125,115},{85,110,230},Slate,"SwitchRack");
    for(int i=0;i<2 && !Home && Index!=24;i++)
    {
        auto* Actor=GetWorld()->SpawnActor<AArchiveGuard>();
        Actor->Deploy(NAME_None,Base+FVector(130,i?92:-88,Home&&i?53:90),0,1,false);
        Actor->SetCivilian(Home?(i?Cream:Timber):Slate);
        if(Home&&i)Actor->SetActorScale3D(FVector(.59));
        Actor->SetActorRotation(FRotator(0,180,0));
        MemoryCast.Add(Actor);
    }
    auto* Light=GetWorld()->SpawnActor<APointLight>(Base+FVector(-20,-40,270),FRotator::ZeroRotator);
    Light->GetLightComponent()->SetMobility(EComponentMobility::Movable);
    Light->GetLightComponent()->SetLightColor(Home?FLinearColor(1,.72,.42):FLinearColor(.5,.74,1));
    Light->GetLightComponent()->SetIntensity(4700);
    MemoryCast.Add(Light);
    if(!Replay){R.Recollections.Add(Key,RecallBeat+2);Checkpoint();}
    if(!Home)Sound("Receiver",UGameplayStatics::GetPlayerPawn(this,0)->GetActorLocation(),.25f);
    BeginScene(RaidCombat::Scene::Recollection);
}

void AExpeditionGameMode::DirectMemory(float Seconds)
{
    auto* PC=UGameplayStatics::GetPlayerController(this,0);
    auto& R=GetGameInstance<UExpeditionGameInstance>()->Records;
    const auto& M=History::Entries[RecallIndex];
    const FName Key(UTF8_TO_TCHAR(M.Id));
    const bool Home=RecallIndex==3;
    if(RecallBeat==1&&!Reviewing)
    {
        if(PC->WasInputKeyJustPressed(EKeys::Left))R.Responses.Add(Key,1);
        if(PC->WasInputKeyJustPressed(EKeys::Right))R.Responses.Add(Key,2);
    }
    const int Side=R.Responses.FindRef(Key);
    const FVector Base=Landing+FVector(0,-30000,0);
    const double Pan=FMath::Sin(Seconds*.55)*9;
    if(History::Format(RecallIndex)==History::Kind::Playable)
    {
        auto Held=[PC](FKey K){return PC->IsInputKeyDown(K)?1.:0.;};
        const double Step=GetWorld()->GetDeltaSeconds()*115.;
        MemoryEye.X=FMath::Clamp(MemoryEye.X+Step*(Held(EKeys::W)-Held(EKeys::S)),-290.,-126.);
        MemoryEye.Y=FMath::Clamp(MemoryEye.Y+Step*(Held(EKeys::D)-Held(EKeys::A)),-180.,180.);
    }
    const bool Film=History::Format(RecallIndex)==History::Kind::Cinematic;
    const FVector Eye=Film ? FVector(-165+FMath::Min(Seconds,6.f)*9.,RecallBeat==0?145.:RecallBeat==1?-135.:12.,RecallBeat==2?210.:143.) :
        MemoryEye+FVector(0,Pan,0);
    FVector Aim=RecallBeat==0?FVector(130,Home?92:-88,Home?78:140):
        RecallBeat==1?FVector(130,Side==2?92:-88,Home&&Side==2?78:140):FVector(25,30,92);
    if(Home || RecallIndex==24 || (RecallBeat==1 && History::Format(RecallIndex)==History::Kind::Playable))
        Aim=FVector(25,63,100);
    if(RecallBeat==2 && History::Format(RecallIndex)==History::Kind::Playable)
    {
        Aim=FVector(15,-65,90);
        const FVector Hand=Eye+FVector(64,18,-37);
        const double SetDown=FMath::Clamp((-MemoryEye.Y-10.)/45.,0.,1.);
        RecallObject->SetActorLocation(Base+FMath::Lerp(Hand,FVector(15,-65,105),SetDown));
        RecallObject->SetActorRotation(FRotator(0,90.*SetDown,0));
    }
    ShotCamera->SetActorLocationAndRotation(Base+Eye,(Aim-Eye).Rotation());
    ShotCamera->GetCameraComponent()->SetFieldOfView(RecallBeat==2?40:60);
    for(AActor* A:MemoryCast) if(auto* Person=Cast<AArchiveGuard>(A))
    {
        Person->SetActorRotation(FRotator(0,180+Pan,0));
        Person->Pose(GetWorld()->GetDeltaSeconds(),0,false);
    }
    Subtitle=UTF8_TO_TCHAR(RecallBeat==0?M.First:RecallBeat==1?M.Second:M.Last);
    if(RecallBeat==1 && Side==2 && RecallIndex==5)Subtitle=TEXT("Arlen    We did this at Saltwater. Trust me with the last pair, Captain.");
    if(RecallBeat==1 && Side==2 && RecallIndex==11)Subtitle=TEXT("Cross    You kept my carbon. I thought nobody would believe me.");
    if(Home)
    {
        if(RecallBeat==1 && Side==2)Subtitle=TEXT("Daughter    Let me count the Saturdays. You do the mixing.");
        static const TCHAR* Saturday[][2]={
            {TEXT("Ward    I thought you were asleep when I left."),TEXT("Daughter    I heard you put the key back. You forgot your picture.")},
            {TEXT("Ward    I kept it inside the roster. Right at the fold."),TEXT("Wife    You checked fourteen names every evening. Did you ever count yourself?")},
            {TEXT("Daughter    One for me. One for you. Mum gets the one that looks like a boat."),TEXT("Ward    Leave my chair here. Even when you don't know which Saturday.")}};
        if(Seconds>=5)Subtitle=Saturday[RecallBeat][Seconds>=10?1:0];
    }
    else if(Seconds>=(Film?6.f:3.4f) && History::Format(RecallIndex)!=History::Kind::Playable)
        AdvanceMemory();
}

void AExpeditionGameMode::AdvanceMemory()
{
    if(RecallIndex<0 || Elapsed<.35f)return;
    if(!History::CanAdvance(RecallIndex,RecallBeat,MemoryEye.X,MemoryEye.Y))return;
    auto& R=GetGameInstance<UExpeditionGameInstance>()->Records;
    const FName Key(UTF8_TO_TCHAR(History::Entries[RecallIndex].Id));
    if(RecallBeat==1 && !Reviewing && !R.Responses.Contains(Key))R.Responses.Add(Key,1);
    if(!Reviewing)R.Recollections.Add(Key,History::Advance(RecallBeat));
    ++RecallBeat;
    if(RecallBeat==3)
    {
        const bool Save=!Reviewing;
        FinishScene();
        if(Save)Checkpoint();
        return;
    }
    Elapsed=0;
    if(!Reviewing)Checkpoint();
}

void AExpeditionGameMode::ClearMemory()
{
    for(AActor* A:MemoryCast)if(IsValid(A))A->Destroy();
    RecallObject=nullptr;
    MemoryCast.Reset();
    Notify(UTF8_TO_TCHAR(History::Entries[RecallIndex].Reaction));
    RecallIndex=-1;
    Reviewing=false;
    NextRecall=GetWorld()->GetTimeSeconds()+3.5f;
}
