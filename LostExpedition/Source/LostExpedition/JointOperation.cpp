#include "NamarraFinish.h"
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

void AExpeditionGameMode::BeginJoint()
{
    auto* S=GetGameInstance<UExpeditionGameInstance>();
    if(S->CampaignPart()!=4 || !S->CompletedObjectives.Contains("DB.Depart") ||
       !DryLake::Read(S->CompletedObjectives).Valid()) return;
    S->CompletedObjectives.AddUnique("JO.Start");
    SyncJoint();
    S->OnCampaignChanged.Broadcast();
    Checkpoint();
    BeginScene(RaidCombat::Scene::Coalition);
}

void AExpeditionGameMode::BuildJoint()
{
    const FVector Base=SeaOrigin();
    const FLinearColor Concrete(.38,.32,.24),Iron(.08,.13,.15),Blue(.04,.22,.29),Amber(.84,.34,.06);
    auto Place=[&](FVector At,FVector Size,FLinearColor Color,bool Solid=true,FName Model=NAME_None)->AStaticMeshActor*
    {
        auto* A=GetWorld()->SpawnActor<AStaticMeshActor>();
        auto* Mesh=A->GetStaticMeshComponent();
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetStaticMesh(Block);
        Mesh->SetCollisionProfileName(Solid?TEXT("BlockAllDynamic"):TEXT("NoCollision"));
        A->SetActorLocation(Base+At);
        A->SetActorScale3D(Size/100.);
        if(!Model.IsNone()) FieldKit::Attach(Mesh,Model);
        else if(auto* M=Mesh->CreateDynamicMaterialInstance(0)) M->SetVectorParameterValue("Color",Color);
        SeaActors.Add(A);
        return A;
    };
    JointProps.Add(Place({397400,9200,210},{65,640,430},Amber));
    JointProps.Add(Place({391500,9200,210},{65,640,430},Iron));
    JointProps.Add(Place({394500,9200,8},{5800,2180,18},Blue,false));
    JointProps.Add(Place({403000,5350,130},{620,238,260},Iron,false,"SaltwaterTruck"));
    JointProps.Add(Place({401400,11900,90},{1450,540,180},Iron,false));
    JointProps.Add(Place({396600,9860,156},{110,98,312},Iron,true,"SwitchRack"));
    // The flight corridor stays clear. All new harbor construction is north of the strip.
    auto Finish=[](AStaticMeshActor* A,const TCHAR* Key){NamarraFinish::Apply(A,Key,320);};
    const auto State=Narrows::Read(GetGameInstance<UExpeditionGameInstance>()->CompletedObjectives);
    auto* Ferry=JointProps[4].Get();
    auto OnDeck=[&](FVector Shift,FVector Size,FLinearColor Paint)
    {
        auto* Item=Place(FVector(401400,11900,90)+Shift,Size,Paint,false);
        Item->AttachToActor(Ferry,FAttachmentTransformRules::KeepWorldTransform);
        return Item;
    };
    Finish(OnDeck({0,0,96},{1400,526,14},Concrete),TEXT("rough_wood"));
    OnDeck({290,0,208},{360,365,214},Concrete);
    OnDeck({290,0,263},{372,376,75},Blue);
    OnDeck({290,0,325},{430,420,26},Iron);
    OnDeck({180,0,430},{20,20,200},Amber);
    for(int Side:{-1,1})
    {
        OnDeck({0,Side*255.,176},{1390,12,14},Amber);
        for(int i=-3;i<=3;i++) OnDeck({i*205.,Side*255.,138},{12,12,78},Iron);
        Place({400800,6100+Side*305.,68},{800,28,135},Amber,false);
    }
    if(State.Has(7)) Ferry->SetActorLocation(Base+FVector(409000,11900,90));
    Place({401000,12300,0},{18000,3900,12},Blue,false);
    Finish(Place({401000,10600,18},{4200,970,38},Concrete),TEXT("concrete_pavers"));
    Finish(Place({401000,7200,0},{19000,680,10},Iron),TEXT("concrete_pavers_02"));
    Finish(Place({403500,5410,0},{7400,1540,9},Concrete,false),TEXT("concrete_pavers_03"));
    // Open-front clinic and four service bays. Keep the convoy approach unobstructed.
    const TCHAR* Render[]={TEXT("red_brick_03"),TEXT("plastered_wall_05"),TEXT("plaster_grey_04"),
                           TEXT("rough_plaster_03"),TEXT("rough_block_wall")};
    for(int i=0;i<5;i++)
    {
        const double X=402200.+i*980;
        Finish(Place({X,3705,202},{800,30,412},Concrete),Render[i]);
        Finish(Place({X,4000,5},{800,620,12},Concrete),TEXT("red_brick_floor"));
        Finish(Place({X,4000,410},{836,660,28},Concrete),TEXT("clay_roof_tiles"));
        for(int Side:{-1,1})
        {
            Finish(Place({X+Side*385.,4000,202},{30,620,412},Concrete),Render[i]);
            if(i==1) Place({X+Side*248.,3980,46},{100,216,70},Blue,true,"BarracksCot");
        }
        if(i!=1) Place({X-215,3860,126},{190,166,230},Iron,true,"StoresRack");
        Place({X,4410,290},{840,275,28},Blue,false);
        Place({400000.+i*560,9870,125},{510,220,250},Iron,true,"SteelFreight");
    }
    Place({403180,4330,362},{115,12,31},Amber,false);
    Place({403180,4330,362},{31,12,115},Amber,false);
    Finish(Place({394500,9200,-1},{6000,2200,10},Concrete),TEXT("rock_embedded_floor"));
    Place({407950,5100,560},{250,260,1120},Iron,true,"LatticeMast");
    Place({405000,6220,180},{1300,112,360},Concrete);
    Place({405000,6710,388},{1350,1100,62},Iron);
    for(int Side:{-1,1})
    {
        Finish(Place({394500,9200+Side*1140.,222},{6000,62,448},Concrete),TEXT("rock_embedded_concrete_wall"));
        for(int i=0;i<11;++i)
        {
            Place({391900.+i*490,9200+Side*1020.,188},{120,110,376},Iron);
            Place({391900.+i*490,9200+Side*825.,395},{492,52,55},Amber,false);
            if(i%3==0) Place({392000.+i*490,9200+Side*750.,133},{95,105,266},Iron,true,"SwitchRack");
        }
        for(double X:{391500.,397400.}) Place({X,9200+Side*720.,215},{88,800,430},Concrete);
        Place({394500,9200+Side*570.,369},{5750,22,22},Amber,false);
    }
    Finish(Place({394500,9200,465},{6000,2300,52},Iron),TEXT("rock_embedded_concrete"));
    for(int i=0;i<4;i++)
    {
        auto* Lamp=GetWorld()->SpawnActor<APointLight>(Base+FVector(392300+i*1440,9200,315),FRotator::ZeroRotator);
        Lamp->GetLightComponent()->SetMobility(EComponentMobility::Movable);
        Lamp->GetLightComponent()->SetCastShadows(false);
        Lamp->GetLightComponent()->SetIntensity(6200);
        Lamp->GetLightComponent()->SetLightColor(i%2?Blue:Amber);
        SeaActors.Add(Lamp);
    }
    for(const auto& Post:Narrows::Posts)
    {
        const FTransform Pose(FRotator::ZeroRotator,Base+FVector(Post.X,Post.Y,64),FVector(.82,.74,1.22));
        auto* A=GetWorld()->SpawnActorDeferred<AExpeditionPickup>(AExpeditionPickup::StaticClass(),Pose);
        A->PersistentId=FName(UTF8_TO_TCHAR(Post.Id));
        A->ItemId=FName(UTF8_TO_TCHAR(Post.Task));
        A->Mesh->SetStaticMesh(Block);
        A->Mesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
        A->FinishSpawning(Pose);
        FieldKit::Attach(A->Mesh,UTF8_TO_TCHAR(Post.Model));
        JointSites.Add(A);
        SeaActors.Add(A);
    }
    SeaGuard=GetWorld()->SpawnActor<AArchiveGuard>();
    SeaActors.Add(SeaGuard);
}

void AExpeditionGameMode::SyncJoint()
{
    if(JointSites.IsEmpty()) BuildJoint();
    const auto& Done=GetGameInstance<UExpeditionGameInstance>()->CompletedObjectives;
    const auto P=Narrows::Read(Done);
    for(auto* A: TArray<AActor*>{DesertBarrier.Get(),ServiceTruck.Get()})
    {
        A->SetActorHiddenInGame(true);
        A->SetActorEnableCollision(false);
    }
    for(AExpeditionPickup* A:DesertSites){A->SetActorHiddenInGame(true);A->SetActorEnableCollision(false);}
    for(int i:{3,15})
    {
        JointSites[i]->SetActorHiddenInGame(!P.Ready(i));
        JointSites[i]->SetActorEnableCollision(P.Ready(i));
    }
    SurveyPlane=DryLake::Plane(P.Has(3)?2:1);
    Cockpit=false;
    PosePlane();
    for(int i=0;i<2;i++)
    {
        const bool Open=i?P.Decided():P.Has(8);
        JointProps[i]->SetActorHiddenInGame(Open);
        JointProps[i]->SetActorEnableCollision(!Open);
    }
    JointProps[3]->SetActorLocationAndRotation(SeaOrigin()+(P.Has(13)?FVector(400800,6100,130):FVector(403000,5350,130)),FRotator(0,180,0));
    JointProps[2]->SetActorHiddenInGame(!P.Has(12));
    JointProps[5]->SetActorHiddenInGame(P.Decided());
    JointProps[5]->SetActorEnableCollision(!P.Decided());
    const bool StandDown=!P.Has(5)||P.Has(7)||P.PierClear();
    SeaGuard->Deploy("JO.Watch",SeaOrigin()+FVector(401900,8100,95),0,1.4f,StandDown);
    for(int i=0;i<Locals.Num();i++)
    {
        const bool Forward=P.Has(3)&&i!=3;
        FVector At=Forward?FVector(408900-i*310,3550,95):FVector(4100+i*230,-2740,95);
        if(P.Has(7)&&i<3) At=FVector(399500-i*240,8650,95);
        if(P.Decided()&&i<3) At=FVector(390100+i*240,8700,95);
        Locals[i]->SetActorLocation(SeaOrigin()+At);
        Locals[i]->SetActorHiddenInGame(false);
    }
}

void AExpeditionGameMode::UseJoint(int Index,AExpeditionCharacter* Ward)
{
    auto* S=GetGameInstance<UExpeditionGameInstance>();
    auto& K=S->CompletedObjectives;
    const auto P=Narrows::Read(K);
    if(!Ward||InScene()||InAircraft||!JointSites.IsValidIndex(Index)||!P.Ready(Index)||
       FVector::Dist(Ward->GetActorLocation(),JointSites[Index]->GetActorLocation())>350)return;
    if(!P.CanUse(Index,S->Records.Recollections.FindRef("F2")==5))
    {
        Notify(Index==7 ? TEXT("Tern    Recover my counterseal at the mast or clear the watch.") :
            TEXT("Complete the F2 recollection before presenting the originals."));
        return;
    }
    auto* PC=CastChecked<AExpeditionPlayerController>(Ward->GetController());
    if(Index==3)
    {
        Checkpoint();
        Ward->ResetAction();
        Ward->Viewfinder=false;
        Ward->GetCharacterMovement()->DisableMovement();
        Ward->DisableInput(PC);
        Ward->SetActorHiddenInGame(true);
        Ward->SetActorEnableCollision(false);
        InAircraft=true;
        JointSites[Index]->SetActorHiddenInGame(true);
        JointSites[Index]->SetActorEnableCollision(false);
        PosePlane();
        PC->SetViewTarget(ShotCamera);
        return;
    }
    const auto& Post=Narrows::Posts[Index];
    if(Index==15) K.Remove(FName("JO.Damage"));
    if(Index==13)
    {
        Checkpoint();
        DrivingAid=true;
        AidRun={};
        Ward->ResetAction();
        Ward->DisableInput(PC);
        Ward->GetCharacterMovement()->DisableMovement();
        Ward->SetActorEnableCollision(false);
        Ward->SetActorHiddenInGame(true);
        PC->SetViewTarget(ShotCamera);
        return;
    }
    K.AddUnique(FName(UTF8_TO_TCHAR(Post.Id)));
    const FName Doc(UTF8_TO_TCHAR(Post.Title));
    S->Records.File(Doc,TEXT("North Narrows"));
    if(Index==4)
    {
        for(FName Name:{FName("Blind Survey"),Doc}){S->Records.Analyzed.AddUnique(Name);S->Records.Pins.AddUnique(Name);}
        S->Records.Links.Add(TEXT("Blind Survey|Ghost Traffic"),2);
    }
    SyncJoint();
    S->OnCampaignChanged.Broadcast();
    Sound(Index==9?"Pattern":Index==12?"Impact":"Receiver",Ward->GetActorLocation());
    Checkpoint();
    if(Index==9) BeginScene(RaidCombat::Scene::Reckoning);
    else if(Index==11) BeginScene(RaidCombat::Scene::Aftermath);
    else PC->ReadFile(Doc);
}

void AExpeditionGameMode::JointTick(float Delta,AExpeditionCharacter* Ward)
{
    auto* S=GetGameInstance<UExpeditionGameInstance>();
    const auto P=Narrows::Read(S->CompletedObjectives);
    if(DrivingAid)
    {
        auto* PC=CastChecked<AExpeditionPlayerController>(Ward->GetController());
        auto Key=[PC](FKey K)->double{return PC->IsInputKeyDown(K)?1.:0.;};
        const bool Safe=AidRun.Step(FMath::Min(Delta,.05f),Key(EKeys::W),Key(EKeys::A)-Key(EKeys::D),Key(EKeys::SpaceBar)>0);
        const FVector At=SeaOrigin()+FVector(AidRun.X,AidRun.Y,130);
        JointProps[3]->SetActorLocationAndRotation(At,FRotator(0,180,0));
        ShotCamera->SetActorLocationAndRotation(At+FVector(910,0,530),FRotator(-24,180,0));
        if(!Safe&&!PC->WasInputKeyJustPressed(EKeys::BackSpace))return;
        DrivingAid=false;
        Ward->SetActorLocation(At+FVector(0,320,0));
        Ward->SetActorHiddenInGame(false);
        Ward->SetActorEnableCollision(true);
        Ward->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
        Ward->EnableInput(PC);
        PC->SetViewTarget(Ward);
        if(Safe){
            S->CompletedObjectives.AddUnique("JO.13");
            S->Records.File("Open Passage",TEXT("Clinic convoy"));
            Ward->AddItem("Field dressing");
            S->OnCampaignChanged.Broadcast();
            Checkpoint();
            Notify(TEXT("Imani    All patients accounted for. Take the spare dressing."));
        }
        JointProps[3]->SetActorLocation(SeaOrigin()+(Safe?FVector(400800,6100,130):FVector(403000,5350,130)));
        return;
    }
    const FVector D=Ward->GetActorLocation()-SeaOrigin();
    if(Ward->Health<=0 || D.Z< -200 || FMath::Abs(D.X-(P.Has(3)?400000:0))>16000 || FMath::Abs(D.Y)>14600)
    {
        if(Ward->Health<=0){S->Records.Recover();Ward->Health=100;}
        Ward->SetActorLocation(SeaOrigin()+(P.Has(3)?FVector(410000,-470,110):FVector(0,-470,110)));
    }
    const double Run=FMath::Sin(StationTime*.21);
    const double Along=JointProps[4]->GetActorLocation().X-SeaOrigin().X;
    JointProps[4]->SetActorLocation(SeaOrigin()+FVector(Narrows::FerryX(Along,P.Has(7),Delta),11900,90));
    for(int i=0;i<Locals.Num();i++)
    {
        const bool Escort=i>=6 && P.Has(5);
        if(Escort) Locals[i]->SetActorLocation(SeaOrigin()+FVector((P.Has(7)?399500:403000)+Run*1200,7100+i*65,95));
        Locals[i]->Pose(Delta,Escort?170:0,Escort);
    }
    if(!SeaGuard->IsHidden()) SeaGuard->AdvanceBlade(Delta,Ward,Gunshot);
    Gunshot=false;
    GatherThreats(Delta);
}

void AExpeditionGameMode::JointShot(float T)
{
    const auto* S=GetGameInstance<UExpeditionGameInstance>();
    const auto P=Narrows::Read(S->CompletedObjectives);
    FVector Focus(4800,-2800,145);
    FVector Offset(650,-1100+T*25,450);
    if(Sequence==RaidCombat::Scene::Coalition)
    {
        if(T<10){Focus=FVector(402000,8100,200);Offset=FVector(6500-T*430,3700,2900);}
        Subtitle=T<5?TEXT("Tern    Yesterday we were shooting at your wing. Today we share a crossing."):
            T<10?TEXT("Voss    Your cutters take the families. My fighters guard the channel. No one fires without a visual."):
            T<15?TEXT("Cross    Both staffs just received new warnings. Same clock error as the desert tapes."):
            TEXT("Ward    Give me the originals. I can prove what changed before the first patrol arrives.");
    }
    else if(Sequence==RaidCombat::Scene::Reckoning)
    {
        Focus=FVector(395500,9200,100);Offset=FVector(460-T*10,240,92);
        Subtitle=T<5?(S->CompletedObjectives.Contains("HC.Rescue")?TEXT("First Watch    You let the archive drown to save three voices. I kept a similar count once."):
            TEXT("First Watch    You chose the archive over three uncertain lives. You understand forecasts.")):
            T<10?TEXT("First Watch    I learned to prevent collisions. Your admirals only shared authority when they expected one."):
            T<15?TEXT("First Watch    So I supplied the expectation. You carried two originals beyond my reach."):
            (S->Records.Responses.FindRef("B4")==2 ?
            TEXT("Ward    Tom insisted on two counts. Two watches can keep the core isolated. The valve destroys it.") :
            TEXT("Ward    The breaker isolates the exchange. The valve floods it."));
    }
    else
    {
        Focus=T<15?FVector(401400,10600,140):FVector(390400,8700,145);
        Offset=T<15?FVector(2100-T*80,2200,1100):FVector(740,1100-T*23,200);
        Subtitle=T<5?(P.Has(12)?TEXT("Rook    The governors are underwater. Nothing answers. Pilots are laying new buoys by hand."):
            TEXT("Rook    The core still predicts tides. No wire leaves the chamber. Two keepers read it together.")):
            T<10?(P.Has(13)?TEXT("Imani    Every clinic bed made the last crossing. The families chose me to keep the register."):
            TEXT("Imani    The clinic missed the tide. We kept a ward open ashore until the road cleared.")):
            T<15?(P.Has(14)?TEXT("Tern    Both watches signed the truce. The joint pilot service stays."):
            TEXT("Tern    The guns are quiet. After the pier fight our patrols will remain separate.")):
            T<20?TEXT("Cross    I gave the inquiry my signed orders. The altered copies and the ones I wish I had refused."):
            T<25?TEXT("Voss    I opened the sealed survey file and resigned the chair. The families will hear my testimony."):
            T<30?TEXT("Ward    The lab published Leila Nadir's findings under her name. Her transfer is still unconfirmed."):
            T<35?(S->CollectedPickups.Contains("FA.Tag")?TEXT("Ward    I returned Tom Arlen's tag to his family. I told them how he pulled me clear."):
            TEXT("Ward    I told Tom Arlen's family how he pulled me clear. I put his name first in my report.")):
            TEXT("Ward    Fourteen of us went out. I read every name into the record. Then I went home.");
    }
    ShotCamera->SetActorLocationAndRotation(SeaOrigin()+Focus+Offset,(-Offset).Rotation());
    ShotCamera->GetCameraComponent()->SetFieldOfView(65);
}
