#include "ExpeditionGameMode.h"
#include "ExpeditionScenery.h"
#include "Sound/SoundWave.h"
#include "Components/AudioComponent.h"
#include "FieldKit.h"
#include "ProceduralMeshComponent.h"
#include "BlackTideRules.h"
#include "ForestRules.h"
#include "ArchiveLocks.h"
#include "GameFramework/WorldSettings.h"
#include "ArchiveGuard.h"

#include "Camera/CameraActor.h"
#include "ExpeditionGameInstance.h"
#include "ExpeditionCharacter.h"
#include "ExpeditionPickup.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Components/SkyLightComponent.h"
#include "Engine/ExponentialHeightFog.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "GameFramework/Controller.h"
#include "Engine/PointLight.h"
#include "Components/LightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "ExpeditionPlayerController.h"

namespace
{
    const FVector Pass(1000,-480,112), Files(7590,0,-1888);

    BlackTide::Phase Stage(const UExpeditionGameInstance& State)
    {
        return BlackTide::Current(State.CollectedPickups.Contains("BT.Pass"),
            State.CollectedPickups.Contains("BT.Files"), State.CompletedObjectives.Contains("BT.Extracted"));
    }

    void Paint(UStaticMeshComponent* Mesh, FLinearColor Tint)
    {
        if (auto* Mat = Mesh->CreateDynamicMaterialInstance(0))
            Mat->SetVectorParameterValue(TEXT("Color"), Tint);
    }
}

void AExpeditionGameMode::InitGame(const FString& MapName,const FString& Options,FString& ErrorMessage)
{
    Super::InitGame(MapName,Options,ErrorMessage);
    if (GetWorld()->GetMapName().EndsWith(TEXT("Entry")))
        GetWorld()->SpawnActor<APlayerStart>(FVector(0,0,100),FRotator::ZeroRotator);
}

void AExpeditionGameMode::StartPlay()
{
    Super::StartPlay();
    auto* World = GetWorld();
    auto* Player = Cast<AExpeditionCharacter>(UGameplayStatics::GetPlayerPawn(this,0));
    if (!Player || !Block || !World->GetMapName().EndsWith(TEXT("Entry"))) return;
    if(World->GetWorldSettings()->KillZ>-4500)World->GetWorldSettings()->KillZ=-4500;
    Landing = Player->GetActorLocation() - FVector(0,0,100);
    auto Box = [&](FVector Center, FVector Size, FLinearColor Tint, bool Solid = true)
    {
        AStaticMeshActor* Actor = World->SpawnActor<AStaticMeshActor>();
        auto* Mesh = Actor->GetStaticMeshComponent();
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetStaticMesh(Block);
        Mesh->SetCollisionProfileName(Solid ? TEXT("BlockAllDynamic") : TEXT("NoCollision"));
        Actor->SetActorLocation(Landing + Center);
        Actor->SetActorScale3D(Size / 100.);
        Paint(Mesh,Tint);
        if(Tint==FLinearColor(.29,.32,.31))
            FExpeditionScenery::Finish(Mesh,Size.Z>250 ? TEXT("cracked_concrete_wall") : TEXT("asphalt_02"),Size);
        return Actor;
    };
    const FLinearColor Concrete(.29,.32,.31), Steel(.08,.12,.13), Amber(1,.53,.05);
    World->SpawnActor<ASkyAtmosphere>();
    auto* Sun = World->SpawnActor<ADirectionalLight>(FVector(0,0,4000),FRotator(-48,35,0));
    Sun->GetLightComponent()->SetMobility(EComponentMobility::Movable);
    Sun->GetLightComponent()->SetIntensity(6);
    if (auto* Light = Cast<UDirectionalLightComponent>(Sun->GetLightComponent()))
    {
        Light->SetLightColor(FLinearColor(1,.91,.77));
        Light->SetDynamicShadowDistanceMovableLight(8500.f);
        Light->SetDynamicShadowCascades(3);
    }
    auto* Mist = World->SpawnActor<AExponentialHeightFog>(Landing,FRotator::ZeroRotator);
    auto* Humidity = Mist->GetComponent();
    Humidity->SetMobility(EComponentMobility::Movable);
    Humidity->SetFogDensity(.033f);
    Humidity->SetFogHeightFalloff(.19f);
    Humidity->SetStartDistance(1150.f);
    Humidity->SetFogInscatteringColor(FLinearColor(.47,.58,.62));
    for(const TCHAR* Name:{TEXT("Carbine"),TEXT("Impact"),TEXT("Receiver"),TEXT("Step"),TEXT("Canopy"),TEXT("Breakers")})
    {
        const FString Path=FString::Printf(TEXT("/Game/Expedition/Shared/Audio/%s.%s"),Name,Name);
        if(auto* Wave=LoadObject<USoundWave>(nullptr,*Path)) Clips.Add(FName(Name),Wave);
    }
    for(FName Loop:{FName("Canopy"),FName("Breakers")})
        if(auto* Wave=Clips.FindRef(Loop).Get())UGameplayStatics::SpawnSound2D(this,Wave,.22f);
    auto* Sky=World->SpawnActor<ASkyLight>();
    Sky->GetLightComponent()->SetMobility(EComponentMobility::Movable);
    Sky->GetLightComponent()->SetIntensity(.65f);
    Sky->GetLightComponent()->RecaptureSky();
    FExpeditionScenery Detail(World->SpawnActor<AActor>(),Landing);
    for(int Side:{-1,1})
    {
        for(int i=0;i<12;++i)
        {
            const double X=-540.+i*495;
            Detail.Place(FString::Printf(TEXT("island_tree_0%d"),1+i%3),{X,Side*(1760.+i%3*130),-65},i*113,1.4+i%4*.23);
            Detail.Place(TEXT("fern_02_0"),{X,Side*1430.,0},i*47,1.1);
            Detail.Place(TEXT("fern_02_2"),{X+58,Side*1390.,0},i*71,.9);
        }
        Detail.Place(TEXT("concrete_road_barrier_02"),{950,Side*1150.,0},90,1,true);
        Detail.Place(TEXT("industrial_wall_lamp"),{3342,Side*275.,265},90);
        Detail.Place(TEXT("hanging_industrial_lamp"),{4100,Side*430.,334},0,.75);
    }
    Detail.Place(TEXT("metal_tool_chest"),{3180,-1390,0},90,1,true);
    Detail.Place(TEXT("portable_generator"),{2710,-1350,0},20,1,true);
    Detail.Place(TEXT("metal_jerrycan_green"),{2610,-1350,0},12,1,true);
    Detail.Place(TEXT("barrel_03"),{2510,-1350,0},0,1,true);
    Detail.Place(TEXT("hand_truck"),{4800,1220,0},110,1,true);
    Detail.Place(TEXT("wooden_military_crate"),{4770,90,0},90,1,true);
    Detail.Place(TEXT("metal_office_desk"),{4960,390,0},90,1,true);
    Detail.Place(TEXT("vintage_radio_transceiver"),{4960,400,79},90);
    Detail.Place(TEXT("desk_lamp_arm_01"),{4960,325,79},110);
    Detail.Place(TEXT("medical_box"),{4900,1080,0},15,1,true);
    Detail.Place(TEXT("worn_metal_rack"),{4950,-310,0},90,1,true);
    Detail.Place(TEXT("ammo_box"),{3160,1330,0},0,1,true);
    Box({2200,0,-60},{6000,3200,120},Concrete);
    // Surface layers share the original continuous collision floor.
    auto Skin=[&](const TCHAR* Key,FVector Center,FVector Size,double Tile=250.)
    {
        FExpeditionScenery::Finish(Box(Center,Size,Steel,false)->GetStaticMeshComponent(),Key,Size,Tile);
    };
    Skin(TEXT("anti_slip_concrete"),{0,0,.5},{540,540,1});
    Skin(TEXT("gravel_road"),{1560,0,.25},{2580,800,.5},400);
    Skin(TEXT("concrete_pavement"),{3060,0,.25},{420,795,.5},180);
    Skin(TEXT("gravel_floor"),{1835,781,.25},{2680,750,.5},310);
    Skin(TEXT("concrete_debris"),{325,770,.35},{340,680,.7},300);
    Skin(TEXT("forest_floor"),{-490,-810,.25},{390,710,.5},400);
    Skin(TEXT("muddy_tracks"),{1360,-775,.25},{2220,750,.5},380);
    Skin(TEXT("rubber_tiles"),{4010,-520,.95},{510,460,.8},130);
    Skin(TEXT("hangar_concrete_floor"),{4225,0,.25},{1750,1580,.5});
    Skin(TEXT("metal_grate_rusty"),{3280,0,.65},{120,790,.5},110);
    Skin(TEXT("metal_plate"),{2740,-1150,.25},{500,670,.5},145);
    Skin(TEXT("concrete_floor_painted"),{4225,-1175,.25},{1750,650,.5});
    Skin(TEXT("anti_slip_concrete"),{4225,1175,.25},{1750,650,.5});
    for(int Edge : {-1,1})
    {
        Skin(TEXT("brown_mud_leaves_01"),{880,Edge*1340.,.25},{3160,320,.5},320);
        Skin(TEXT("concrete_moss"),{2200,Edge*1498.,60},{6000,4,120});
        Skin(TEXT("concrete_panels"),{2200,Edge*1498.,260},{6000,4,280});
        Skin(TEXT("green_metal_rust"),{2200,Edge*1494.,122},{6000,6,10});
        Skin(TEXT("rusty_corrugated_iron"),{4230,Edge*1170.,359},{1700,680,2});
    }
    Detail.Place(TEXT("drawer_cabinet"),{5020,-640,0},90,1,true);
    Detail.Place(TEXT("metal_stool_01"),{4830,390,0},20,1,true);
    Detail.Place(TEXT("metal_toolbox"),{2540,-940,0},15,1,true);
    Detail.Place(TEXT("old_military_compressor"),{2120,-1370,0},90,1,true);
    Detail.Place(TEXT("power_box_01"),{3015,-1200,155},90,1,false);
    Detail.Place(TEXT("tool_cart"),{3950,-1430,0},0,1,true);
    Detail.Place(TEXT("wooden_crate_01"),{3230,970,0},15,1,true);
    Detail.Place(TEXT("rock_moss_set_01_0"),{-380,1370,-28},25,0.68,false);
    Detail.Place(TEXT("rock_moss_set_01_1"),{1150,-1400,-19},70,0.55,false);
    Detail.Place(TEXT("rock_moss_set_01_3"),{1590,1390,-15},130,0.66,false);
    Detail.Place(TEXT("rock_moss_set_01_4"),{2080,1420,-20},10,0.53,false);

    for (int Side : {-1,1})
    {
        Box({2200,Side*1550.,200},{6000,100,400},Steel);
        Skin(TEXT("concrete_block_wall"),{4200,Side*789,220},{1540,3,440},230);
        Skin(TEXT("rock_wall_03"),{2200,Side*1601,126},{6000,4,252},410);
        Box({4200,Side*820.,220},{1700,60,440},Concrete);
        Box({3380,Side*490.,220},{60,680,440},Concrete);
        FieldKit::Attach(Box({2200+Side*380.,Side*450.,85},{380,420,170},Steel)->GetStaticMeshComponent(),"ArchiveFreight");
    }
    for(double Side:{-1.,1.})
        Box({-750,Side*925,200},{100,1250,400},Steel);
    Box({5150,0,200},{100,3100,400},Steel);
    FExpeditionScenery::Finish(Box({4200,0,460},{1800,1750,40},Steel)->GetStaticMeshComponent(),TEXT("corrugated_iron"),{1800,1750,40});
    auto* GateProxy = Box({3380,0,220},{50,300,440},Amber,true);
    Gate=GateProxy;
    if (auto* Panel=FieldKit::Build(GateProxy->GetStaticMeshComponent(),"ArchiveGate"))
    {
        Panel->SetRelativeLocationAndRotation(FVector(0,0,-50),FRotator(0,90,0));
        GateProxy->GetStaticMeshComponent()->SetVisibility(false,false);
    }
    // Lead-in lines and perimeter marks leave the landing zone legible at night.
    for(int Side : {-1,1})
    {
        Box({0,Side*135.,4},{320,32,4},Steel,false);
        for(int i=0;i<7;++i)
            Box({1100.+i*315,Side*174.,1.5},{172,9,3},Amber,false);
    }
    Box({0,0,4},{32,250,4},Steel,false);
    Scanner = Box({2200,0,3},{1600,250,5},FLinearColor(1,.04,.015),false);
    auto* Light = World->SpawnActor<APointLight>(Landing+FVector(4150,0,350),FRotator::ZeroRotator);
    Light->GetLightComponent()->SetMobility(EComponentMobility::Movable);
    Light->GetLightComponent()->SetIntensity(4500);
    auto Pickup = [&](FVector At, FName Id, FName Item)
    {
        Box(At-FVector(0,0,65),{95,125,94},Steel);
        FTransform Transform(FRotator::ZeroRotator,Landing+At,FVector(.38,.52,.36));
        auto* Object = World->SpawnActorDeferred<AExpeditionPickup>(
            AExpeditionPickup::StaticClass(),Transform,nullptr,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
        Object->ItemId = Item;
        Object->PersistentId = Id;
        Object->Mesh->SetStaticMesh(Block);
        Paint(Object->Mesh,Amber);
        Object->FinishSpawning(Transform);
        FieldKit::Attach(Object->Mesh,Id=="BT.Pass"?"Pass":Id=="BT.Files"?"Dossier":"TraumaCase");
    };
    // Two side wings open west onto the perimeter lane. Leave the patrol corridor clear.
    auto Prop=[&](FVector Floor,FVector Size,FName Model)
    {
        auto* Proxy=Box(Floor+FVector(0,0,Size.Z*.5),Size,Steel);
        FieldKit::Attach(Proxy->GetStaticMeshComponent(),Model);
    };
    for (int Side : {-1,1})
    {
        const double Y=Side*1170.;
        Box({4230,Y,375},{1700,680,30},Steel);
        Box({3380,Y+Side*228,180},{40,200,360},Concrete);
        Box({3380,Y-Side*228,180},{40,200,360},Concrete);
        auto* Lamp=World->SpawnActor<APointLight>(Landing+FVector(4120,Y,298),FRotator::ZeroRotator);
        Lamp->GetLightComponent()->SetMobility(EComponentMobility::Movable);
        Lamp->GetLightComponent()->SetIntensity(3500);

        // Staggered checkpoint parapets leave the central fire lane and both flanks open.
        Box({730,Side*570.,52},{46,355,104},Concrete);
        Prop({3040,Side*1300.,0},{215,132,108},"StoresChest");
    }
    for (int i=0;i<4;++i) Prop({3620.+350*i,1390,0},{220,100,66},"BarracksCot");
    Prop({290,-1260,0},{495,224,250},"SaltwaterTruck");
    Prop({4780,930,0},{130,70,192},"Locker");
    Prop({4880,-1410,0},{195,78,330},"SwitchRack");
    Prop({3720,-1330,0},{154,76,128},"FieldDesk");
    Prop({4670,-990,0},{74,84,164},"BriefingBoard");
    Prop({2960,-1430,0},{44,44,840},"LatticeMast");
    Prop({2960,-1430,745},{80,470,170},"RelayArray");
    Box({2780,-1140,325},{490,660,24},Steel);
    Box({2990,-1130,156},{40,652,312},Concrete);
    Prop({4750,-585,0},{74,84,155},"Microscope");
    Prop({4810,560,0},{154,76,128},"FieldDesk");
    Box({4330,-610,140},{22,370,280},Concrete);
    auto Station=[&](FName Id,FName Model,FVector Foot,FVector Size)
    {
        const FTransform Pose(FRotator::ZeroRotator,Landing+Foot+FVector(0,0,Size.Z*.5),Size/100.);
        auto* Site=World->SpawnActorDeferred<AExpeditionPickup>(AExpeditionPickup::StaticClass(),
            Pose,nullptr,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
        Site->ItemId=Id;
        Site->PersistentId=Id;
        Site->Mesh->SetStaticMesh(Block);
        Site->Mesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
        Site->FinishSpawning(Pose);
        FieldKit::Attach(Site->Mesh,Model);
    };
    // Cache actors stay available for saves. The surrounding vegetation streams separately.
    for(const auto& Post:TideForest::Sites)
    {
        const FVector Foot(Post.X,Post.Y,TideForest::Height(Post.X,Post.Y));
        const FName Key(*FString::Printf(TEXT("BT.Cache.%s"),UTF8_TO_TCHAR(Post.Name)));
        Station(Key,"StoresChest",Foot,{176,110,100});
        Prop(Foot+FVector(0,330,-15),{48,48,820},"LatticeMast");
        Prop(Foot+FVector(0,330,755),{80,470,170},"RelayArray");
        Detail.Place(TEXT("wooden_military_crate"),Foot+FVector(165,40,0),35,1,true);
    }
    // The roadside clues have physical landmarks even when the radio is muted.
    for(int Index=1;Index<=2;++Index)
    {
        const double X=TideForest::Drop+45000.*Index;
        const double Y=TideForest::Trail(X);
        if(Index==1)
        {
            Prop({X,Y+523,0},{495,224,250},"SaltwaterTruck");
            Detail.Place(TEXT("wooden_military_crate"),{X+350,Y+480,0},24,1,true);
        }
        else
        {
            Prop({X,Y-505,-15},{48,48,820},"LatticeMast");
            Prop({X,Y-505,755},{80,470,170},"RelayArray");
        }
    }
    Station("BT.Reader","Security",{3280,-227,0},{55,50,145});
    Station("BT.Kit","StoresChest",{190,390,0},{220,132,108});
    Station("BT.Observed","Dispatch",{865,905,0},{74,84,137});
    Station("BT.Bypass","SignalDesk",{2750,-1080,0},{74,84,136});
    Station("BT.Research","Terminal",{4020,-560,0},{74,84,136});
    // Express elevator. Both lobbies have recessed steel doors and their own call panel.
    Station("BT.Down","Security",{4960,-133,0},{64,52,146});
    Station("BT.Ammo","StoresChest",{730,-510,-2000},{130,110,98});
    Station("BT.Up","Security",{564,165,-2000},{64,52,146});
    Skin(TEXT("rusted_shutter"),{5070,0,161},{40,252,322});
    Skin(TEXT("blue_metal_plate"),{520,0,-1839},{24,252,322});
    Box({2750,0,-2060},{4600,1500,120},Concrete);
    Box({2750,0,-1560},{4600,1500,60},Concrete);
    Skin(TEXT("damaged_concrete_floor"),{2050,0,-1999},{3100,1420,2},350);
    Skin(TEXT("metal_plate"),{4300,0,-1999},{1400,1420,2},185);
    Skin(TEXT("rubber_tiles"),{2150,570,-1997.5},{520,275,1},115);
    for(double Side:{-1.,1.})
    {
        Skin(TEXT("concrete_slab_wall"),{2020,Side*709,-1790},{3010,3,420},310);
        Skin(TEXT("painted_concrete"),{4320,Side*709,-1790},{1290,3,420},290);
        Skin(TEXT("rusty_metal"),{2710,Side*706,-1945},{4380,3,110},140);
        Box({2750,Side*735,-1790},{4600,50,420},Concrete);
        Box({3620,Side*435,-1790},{90,570,420},Concrete);
        Detail.Place(TEXT("worn_metal_rack"),{4780,Side*565,-2000},90,1,true);
        Detail.Place(TEXT("hanging_industrial_lamp"),{4250,Side*310,-1670},0,.75);
    }
    Box({460,0,-1790},{80,1500,420},Concrete);
    // Doorways alternate after the keypad, breaking sightlines into the inner stacks.
    for(double X:{1830.,2710.})
    {
        for(double Side:{-1.,1.}) Box({X,Side*435,-1790},{52,570,420},Concrete);
        ArchiveDoors.Add(Box({X,0,-1790},{56,300,420},Steel));
    }
    Station("BT.R40","Terminal",{1540,-600,-2000},{68,68,122});
    Station("BT.R20","Terminal",{1050,585,-2000},{68,68,122});
    Station("BT.R60","Terminal",{1580,585,-2000},{68,68,122});
    Station("BT.P2","Security",{2010,-600,-2000},{62,64,128});
    Station("BT.P4","Security",{2460,-600,-2000},{62,64,128});
    Station("BT.P5","Security",{2520,570,-2000},{62,64,128});
    Station("BT.AmmoInner","StoresChest",{3900,560,-2000},{110,100,92});
    Box({6500,0,-2060},{2900,1500,120},Concrete);
    Box({6500,0,-1560},{2900,1500,60},Concrete);
    Skin(TEXT("metal_plate"),{6500,0,-1999},{2900,1420,2},185);
    for(double Side:{-1.,1.})
    {
        Box({6500,735*Side,-1790},{2900,50,420},Concrete);
        Skin(TEXT("painted_concrete"),{6500,709*Side,-1790},{2900,3,420},290);
        Detail.Place(TEXT("worn_metal_rack"),{7350,Side*570,-2000},90,1,true);
    }
    Box({7950,0,-1790},{80,1500,420},Concrete);
    Box({5030,-160,-1790},{80,1100,420},Concrete);
    Box({6490,160,-1790},{80,1100,420},Concrete);
    Box({5810,-265,-1945},{100,460,110},Steel);
    Detail.Place(TEXT("wooden_military_crate"),{6840,290,-2000},0,1,true);
    VaultDoor=Box({3620,0,-1790},{82,300,420},Steel);
    FExpeditionScenery::Finish(CastChecked<AStaticMeshActor>(VaultDoor.Get())->GetStaticMeshComponent(),TEXT("metal_plate"),{82,300,420});
    Station("BT.Dispatch","Dispatch",{2220,600,-2000},{74,84,137});
    Station("BT.Vault","Security",{3510,-222,-2000},{60,55,145});
    for(int I=0;I<3;++I)
    {
        const double X=1260.+I*840;
        const double Y=I%2?280.:-280.;
        Box({X,Y,-1945},{120,470,110},Concrete);
        Detail.Place(TEXT("ammo_box"),{X,Y,-1890},0);
    }
    for(double X:{920.,1850.,2750.,4220.,5520.,6240.,7280.})
    {
        auto* Lamp=World->SpawnActor<APointLight>(Landing+FVector(X,0,-1670),FRotator::ZeroRotator);
        Lamp->GetLightComponent()->SetMobility(EComponentMobility::Movable);
        Lamp->GetLightComponent()->SetIntensity(5300);
    }
    Pickup(Pass,"BT.Pass","Archive pass");
    Pickup(Files,"BT.Files","Namarra dossier");
    Pickup({800,480,112},"BT.Med","Field dressing");
    FieldKit::Attach(Box({480,-260,68},{85,235,136},Steel)->GetStaticMeshComponent(),"FuelBank");
    ShotCamera = World->SpawnActor<ACameraActor>();
    for (int Index=0; Index<ArchiveLocks::Count; ++Index)
        Guards.Add(World->SpawnActor<AArchiveGuard>());
    for (int Index=0;Index<7;++Index)
        Squad.Add(World->SpawnActor<AArchiveGuard>());
    SyncWorld();
    if (auto* PC = Cast<AExpeditionPlayerController>(Player->GetController())) PC->ShowPanel("Title");
}

void AExpeditionGameMode::Sound(FName Key,FVector Where)
{
    if(auto* Wave=Clips.FindRef(Key).Get()) UGameplayStatics::PlaySoundAtLocation(this,Wave,Where,.65f);
}

FVector AExpeditionGameMode::Target() const
{
    const auto* S=GetGameInstance<UExpeditionGameInstance>();
    const auto& Done=S->CompletedObjectives;
    const FVector Local=UGameplayStatics::GetPlayerPawn(this,0)->GetActorLocation()-Landing;
    if(!TideForest::Compound(Local.X,Local.Y))
    {
        const double X=Local.X>-6400 ? -1300. : FMath::Clamp(Local.X+5200.,TideForest::Drop,-1350.);
        if(Local.X>=-1700 && Local.X< -700 && FMath::Abs(Local.Y)<275)return Landing+FVector(0,0,100);
        return Landing+FVector(X,TideForest::Trail(X),80);
    }
    const bool Below=Local.Z<-1000;
    const int Sector=ArchiveLocks::Stage(Done);
    if(Below && !S->CollectedPickups.Contains("BT.Files") && ArchiveLocks::Secure(Done,Sector))
    {
        if(Sector==0)return Landing+FVector(1350,0,-1920);
        if(Sector==1 && Done.Contains("BT.Dispatch"))return Landing+FVector(2280,-330,-1920);
    }
    if((Below && !S->CollectedPickups.Contains("BT.Files") && !ArchiveLocks::Secure(Done,Sector)) ||
        (!Below && Done.Contains("BT.Research") && !TideForest::LiftClear(Done)))
    {
        double Best=1.e12;
        FVector Point=Landing;
        for(const AArchiveGuard* Guard:Guards)
        {
            if(Guard->Brain.State==RaidCombat::Mode::Down)continue;
            const FVector Other=Guard->GetActorLocation()-Landing;
            if((Other.Z<-1000)!=Below)continue;
            if(Below && (Other.X<1830?0:Other.X<2710?1:Other.X<3620?2:3)!=Sector)continue;
            const double Distance=FVector::DistSquared(Local,Other);
            if(Distance<Best){Best=Distance;Point=Guard->GetActorLocation();}
        }
        if(Best<1.e12)return Point;
    }
    if(Below)
    {
        if(S->CollectedPickups.Contains("BT.Files"))return Landing+FVector(564,165,-1920);
        if(!Done.Contains("BT.Vault") && !Done.Contains("BT.Dispatch"))return Landing+FVector(2220,600,-1932);
        if(!Done.Contains("BT.Vault"))return Landing+FVector(3510,-222,-1920);
        return Landing+Files;
    }
    if(Done.Contains("BT.Research") && !S->CollectedPickups.Contains("BT.Files"))
        return Landing+FVector(4960,-133,80);
    const auto& B=BlackTide::Briefs[int(BlackTide::Next(S->CollectedPickups,S->CompletedObjectives))];
    return Landing+FVector(B.X,B.Y,100);
}
FString AExpeditionGameMode::Objective() const
{
    const auto* S=GetGameInstance<UExpeditionGameInstance>();
    const auto& Done=S->CompletedObjectives;
    if(!Done.Contains("BT.Base"))
    {
        if(Done.Contains("BT.Power"))return TEXT("01   Trace the power line to Saltwater");
        if(Done.Contains("BT.Ruts"))return TEXT("01   Find the relay   /   Check dry creek");
        return TEXT("01   Find Saltwater   /   Tracks or logging spur");
    }
    if(!Done.Contains("BT.Access") && !S->CollectedPickups.Contains("BT.Files"))
        return S->CollectedPickups.Contains("BT.Pass")?TEXT("02   Unlock the archive gate"):
            Done.Contains("BT.Observed")?TEXT("02   Take the checkpoint pass"):TEXT("02   Check the perimeter feed");
    const bool Below=UGameplayStatics::GetPlayerPawn(this,0)->GetActorLocation().Z-Landing.Z<-1000;
    if(Below)
    {
        if(S->CollectedPickups.Contains("BT.Files"))return TEXT("02   Return to the F-4 lift");
        const int Room=ArchiveLocks::Stage(Done);
        if(!ArchiveLocks::Secure(Done,Room))return Room==3?TEXT("02   Fight through the inner stacks"):TEXT("02   F-4   /   Clear this room");
        if(Room==0)return TEXT("02   Relay bank   /   Tune low to high");
        if(Room==1 && Done.Contains("BT.Dispatch"))return FString::Printf(TEXT("02   Pressure   /   %d of 7 bar"),ArchiveLocks::Total(ArchiveLocks::Mask(Done)));
        if(Done.Contains("BT.Vault"))return TEXT("02   Recover the critical documents");
        if(!Done.Contains("BT.Dispatch"))return TEXT("02   Read the F-4 dispatch log");
        return TEXT("02   Decode the vault keypad");
    }
    if(Done.Contains("BT.Research") && !S->CollectedPickups.Contains("BT.Files"))
        return TideForest::LiftClear(Done)?TEXT("02   Take the elevator to F-4"):TEXT("02   Clear perimeter and lobby guards");
    return UTF8_TO_TCHAR(BlackTide::Briefs[int(BlackTide::Next(S->CollectedPickups,S->CompletedObjectives))].Text);
}

bool AExpeditionGameMode::UseStation(FName Key,AExpeditionCharacter* Player)
{
    auto* S=GetGameInstance<UExpeditionGameInstance>();
    auto& Done=S->CompletedObjectives;
    auto& Taken=S->CollectedPickups;
    // Each record is tied to a physical site. Supplies and original controls remain usable.
    auto Read=[&](int CaseId,bool Alternate)
    {
        if(!FExpeditionDesk::Solved(Done,CaseId))
            Inquiry.Open(*Player,CaseId,Alternate,nullptr);
    };
    if(Key=="BT.AmmoInner")Read(4,false);
    if(Key=="BT.Ammo" && Done.Contains("BT.Descent"))Read(4,true);
    if(Key=="BT.Observed" && Done.Contains(Key)){Read(2,false);return true;}
    if(Key=="BT.Bypass" && Done.Contains(Key)){Read(2,true);return true;}
    if(Key=="BT.Research" && Done.Contains(Key)){Read(3,false);return true;}
    if(Key.ToString().StartsWith(TEXT("BT.Cache.")))
    {
        if(Done.Contains(Key))
        {
            if(Key=="BT.Cache.Logging spur" || Key=="BT.Cache.Dry creek camp")Read(1,Key=="BT.Cache.Dry creek camp");
            else Notify(TEXT("Cache empty"));
            return true;
        }
        Done.AddUnique(Key);
        S->DiscoveredLocations.AddUnique(Key);
        const bool Logging=Key=="BT.Cache.Logging spur";
        const bool Creek=Key=="BT.Cache.Dry creek camp";
        if(Logging)Done.AddUnique("BT.Ruts");
        if(Creek)Done.AddUnique("BT.Power");
        Player->Gun.Spare=36;
        Player->AddItem("Field dressing",1);
        Sound("Receiver",Player->GetActorLocation());
        Checkpoint();
        if(Logging || Creek)Read(1,Creek);
        if((Logging || Creek) && TideInsertion::HasTiming(Done))
        {
            Notify(TEXT("Park    Both schedules match. I can delay the yard scanner."));
            return true;
        }
        Notify(Logging ? TEXT("Truck manifest recovered. The next stretch is on your map.") :
            Creek ? TEXT("Relay chart recovered. Final approach mapped.") :
            Key.ToString().Mid(9)+TEXT("    /    Reserve filled and dressing recovered"));
        return true;
    }
    if(Key=="BT.Kit" || Key=="BT.Ammo" || Key=="BT.AmmoInner")
    {
        Player->Gun.Spare=36;
        Done.AddUnique("BT.Kit");
        Sound("Receiver",Player->GetActorLocation());
        Notify(TEXT("Reserve replenished"));
        return true;
    }
    const FName Banks[]={"BT.R40","BT.R20","BT.R60","BT.P2","BT.P4","BT.P5"};
    for(int I=0;I<6;I++) if(Key==Banks[I])
    {
        const int Sector=I/3;
        if(ArchiveLocks::Stage(Done)!=Sector || !ArchiveLocks::Secure(Done,Sector) ||
            (Sector==1 && !Done.Contains("BT.Dispatch"))){Notify(Objective());return true;}
        if(Sector==0)
        {
            const int Next=ArchiveLocks::Tune(Done.Contains("BT.Tune2")?2:Done.Contains("BT.Tune1")?1:0,I);
            Done.Remove(FName("BT.Tune1"));Done.Remove(FName("BT.Tune2"));
            if(Next)Done.AddUnique(FName(Next==1?"BT.Tune1":Next==2?"BT.Tune2":"BT.Relay"));
            Notify(Next?FString::Printf(TEXT("Relay sequence   %d / 3"),Next):FString(TEXT("Reset   /   Start at the lowest frequency")));
        }
        else
        {
            if(Done.Contains(Key))Done.Remove(Key);else Done.AddUnique(Key);
            const int Bar=ArchiveLocks::Total(ArchiveLocks::Mask(Done));
            if(Bar==7)Done.AddUnique("BT.Pressure");
            Notify(FString::Printf(TEXT("Pump manifold   %d / 7 bar"),Bar));
        }
        RestoreArchiveDoors();
        Sound("Receiver",Player->GetActorLocation());
        Checkpoint();
        return true;
    }
    if(Key=="BT.Files" && (!Done.Contains("BT.Vault") || !ArchiveLocks::Secure(Done,3)))
    {Notify(Objective());return true;}
    if(Key=="BT.Dispatch")
    {
        if(!Done.Contains("BT.Descent"))return true;
        if(!Done.Contains(Key)){Done.AddUnique(Key);Checkpoint();}
        Read(3,true);
        Notify(TEXT("Arrival log copied    /    J to compare records"));
        Sound("Receiver",Player->GetActorLocation());
        return true;
    }
    if(LiftStation(Key,Player))return true;
    if(Key=="BT.Files" && Player->GetActorLocation().Z-Landing.Z>-1000)return true;
    const FName Flag=Key=="BT.Reader"?FName("BT.Access"):Key;
    if(Done.Contains(Flag)){Notify(TEXT("Already recorded"));return true;}
    if(!BlackTide::Allowed(TCHAR_TO_UTF8(*Key.ToString()),Taken,Done)){Notify(Objective());return true;}
    if(Key=="BT.Bypass")S->DiscoveredLocations.AddUnique("Signals");
    if(Key=="BT.Reader"){Gate->SetActorHiddenInGame(true);Gate->SetActorEnableCollision(false);}
    else if(Key=="BT.Observed")S->DiscoveredLocations.AddUnique("Perimeter");
    else if(Key=="BT.Research")S->DiscoveredLocations.AddUnique("Saltwater");
    else if(Key!="BT.Bypass")return false;
    Done.AddUnique(Flag);
    if(Key=="BT.Observed" || Key=="BT.Bypass")Read(2,Key=="BT.Bypass");
    if(Key=="BT.Research")Read(3,false);
    Sound("Receiver",Player->GetActorLocation());
    Checkpoint();
    Feedback=(Key=="BT.Bypass"?FString(TEXT("Moss    Sweep disabled.  ")):Key=="BT.Research"?FString(TEXT("Seal register copied   /   J for records.  ")):FString())+Feedback;
    return true;
}

void AExpeditionGameMode::StartRaid()
{
    if (!Gate) return;
    auto* State = GetGameInstance<UExpeditionGameInstance>();
    auto* P = CastChecked<AExpeditionCharacter>(UGameplayStatics::GetPlayerPawn(this,0));
    State->CollectedPickups.Reset();
    State->CompletedObjectives.Reset();
    State->DiscoveredLocations.Reset();
    P->Inventory.Reset();
    P->EquippedWeapon = "Carbine";
    P->AddItem("Carbine");
    P->Gun = {};
    P->Gun.Spare=36;
    P->AddItem("Field dressing",3);
    State->CompletedObjectives.AddUnique("BT.Kit");
    State->DiscoveredLocations.AddUnique("Forest DZ");
    P->Health = P->Stamina = 100;
    P->UnCrouch();
    P->SetActorLocationAndRotation(Landing+FVector(TideForest::Drop,0,100),FRotator::ZeroRotator);
    P->GetController()->SetControlRotation(FRotator(-10,0,0));
    for (TActorIterator<AExpeditionPickup> It(GetWorld()); It; ++It) It->SetCollected(false);
    Feedback.Empty();
    SyncWorld();
    Checkpoint();
    BeginScene(RaidCombat::Scene::Insertion);
}

void AExpeditionGameMode::RestoreArchiveDoors()
{
    const int StageIndex=ArchiveLocks::Stage(GetGameInstance<UExpeditionGameInstance>()->CompletedObjectives);
    for(int I=0;I<ArchiveDoors.Num();I++)
    {
        ArchiveDoors[I]->SetActorHiddenInGame(I<StageIndex);
        ArchiveDoors[I]->SetActorEnableCollision(I>=StageIndex);
    }
}

void AExpeditionGameMode::SyncWorld()
{
    Inquiry.Restore(GetGameInstance<UExpeditionGameInstance>()->CompletedObjectives);
    if (!Gate) return;
    FinishScene();
    LiftTime=0;
    ResetAnimals();
    const auto* Pawn=UGameplayStatics::GetPlayerPawn(this,0);
    if(Pawn)
    {
        const FVector Relative=Pawn->GetActorLocation()-Landing;
        StreamForest(Relative);
        if(TideForest::Compound(Relative.X,Relative.Y))
            GetGameInstance<UExpeditionGameInstance>()->CompletedObjectives.AddUnique("BT.Base");
    }
    const bool Unlocked=GetGameInstance<UExpeditionGameInstance>()->CompletedObjectives.Contains("BT.Vault");
    VaultDoor->SetActorHiddenInGame(Unlocked);
    VaultDoor->SetActorEnableCollision(!Unlocked);
    RestoreArchiveDoors();
    DeployGuards();
    Gunshot = UnderAim = false;
    RaidOver = Stage(*GetGameInstance<UExpeditionGameInstance>()) == BlackTide::Phase::Extracted;
    Muster();
    const bool Open=GetGameInstance<UExpeditionGameInstance>()->CompletedObjectives.Contains("BT.Access");
    Gate->SetActorEnableCollision(!Open);
    Gate->SetActorHiddenInGame(Open);
    Suspicion = Exposure = Clock = 0;
    if (auto* P = Cast<AExpeditionCharacter>(UGameplayStatics::GetPlayerPawn(this,0)))
    {
        P->ResetAction();
        P->GetCharacterMovement()->StopMovementImmediately();
    }
}

void AExpeditionGameMode::Checkpoint()
{
    auto* State = GetGameInstance<UExpeditionGameInstance>();
    Feedback = State->SaveCampaign(Cast<AExpeditionCharacter>(UGameplayStatics::GetPlayerPawn(this,0)),1)
        ? TEXT("Checkpoint saved") : TEXT("Checkpoint failed");
}

void AExpeditionGameMode::Tick(float Delta)
{
    Super::Tick(Delta);
    if (!Gate) return;
    if (InScene()) { Direct(Delta); return; }
    auto* P = Cast<AExpeditionCharacter>(UGameplayStatics::GetPlayerPawn(this,0));
    if (!P) return;
    auto* State = GetGameInstance<UExpeditionGameInstance>();
    const auto Phase = Stage(*State);
    const FVector Local = P->GetActorLocation()-Landing;
    if (Phase == BlackTide::Phase::Extracted)
    {
        Scanner->SetActorHiddenInGame(true);
        P->GetCharacterMovement()->StopMovementImmediately();
        return;
    }
    if(InLift())
    {
        LiftTime-=Delta;
        if(LiftTime<=0)TravelLift(P,Descending);
        return;
    }
    StreamForest(Local);
    if(!TideForest::Inside(Local.X,Local.Y))
    {
        const FVector Center(TideForest::Drop,0,Local.Z);
        P->SetActorLocation(Landing+Center+(Local-Center).GetSafeNormal2D()*(TideForest::Radius-75));
        Notify(TEXT("Operational boundary    /    Turn back"));
        return;
    }
    if(!State->CompletedObjectives.Contains("BT.Base") && TideForest::Compound(Local.X,Local.Y))
    {
        State->CompletedObjectives.AddUnique("BT.Base");
        State->DiscoveredLocations.AddUnique("Saltwater perimeter");
        Checkpoint();
        BeginScene(RaidCombat::Scene::Contact);
        return;
    }
    WildlifeTick(Delta,P);
    if(!State->CompletedObjectives.Contains("BT.Base") && FMath::Abs(Local.Y-TideForest::Trail(Local.X))<950)
    {
        for(int Index=1;Index<=2;Index++)
        {
            if(Local.X<TideForest::Drop+45000*Index || Local.X>TideForest::Drop+45000*Index+1500)continue;
            const FName Clue(Index==1?TEXT("BT.Ruts"):TEXT("BT.Power"));
            if(!State->CompletedObjectives.Contains(Clue))
            {
                State->CompletedObjectives.AddUnique(Clue);
                Checkpoint();
                Notify(Index==1?TEXT("Park    Fresh tire tracks. Heavy trucks, heading east."):
                    TEXT("Moss    Relay ahead. Keep following the service road east."));
            }
        }
    }
    const bool Active=!State->CompletedObjectives.Contains("BT.Bypass");
    Scanner->SetActorHiddenInGame(!Active);
    if(Feedback!=LastFeedback){LastFeedback=Feedback;Fade=5;}
    else if((Fade-=Delta)<=0)Feedback.Reset();
    if(Local.Z>-1000 && BlackTide::InjuryDue(BlackTide::Next(State->CollectedPickups,State->CompletedObjectives),Local.X))
    {
        State->CompletedObjectives.AddUnique("BT.Concussion");
        P->Health=BlackTide::BlastHealth(P->Health);
        Sound("Impact",P->GetActorLocation());
        Checkpoint();
        BeginScene(RaidCombat::Scene::Blast);
        return;
    }
    if (Phase == BlackTide::Phase::Escape && !State->CompletedObjectives.Contains("BT.Archive"))
    {
        State->CompletedObjectives.Add("BT.Archive");
        State->DiscoveredLocations.AddUnique("Namarra Archipelago");
        Checkpoint();
        BeginScene(RaidCombat::Scene::Dossier);
        return;
    }
    if (BlackTide::CanExtract(Phase,Local.X,Local.Y,Local.Z))
    {
        State->CompletedObjectives.AddUnique("BT.Extracted");
        Exposure = 0;
        Checkpoint();
        Scanner->SetActorHiddenInGame(true);
        RaidOver = true;
        BeginScene(RaidCombat::Scene::Extraction);
        return;
    }
    UnderAim = false;
    Suspicion=0;
    const float PreviousHealth = P->Health;
    for (AArchiveGuard* Guard : Guards)
    {
        if(FMath::Abs(Guard->GetActorLocation().Z-P->GetActorLocation().Z)>1000)continue;
        const bool Heard = Gunshot && FVector::Dist2D(P->GetActorLocation(),Guard->GetActorLocation()) < 2600;
        Guard->Advance(Delta,P,Heard,false);
        Suspicion=FMath::Max(Suspicion,Guard->Senses.Awareness);
        UnderAim |= Guard->Brain.State == RaidCombat::Mode::Aim;
    }
    SquadTick(Delta,P);
    Gunshot = false;
    if (P->Health < PreviousHealth) Feedback = TEXT("Taking fire   /   Break sight");
    Clock += Delta;
    const float Sweep = 1400.f * FMath::Sin(Clock * (Phase == BlackTide::Phase::Escape ? .25f : .18f));
    Scanner->SetActorLocation(Landing+FVector(2200,Sweep,3));
    // The sensor looks down the lane from the archive side. Crates interrupt its sight.
    const bool Seen = Active && BlackTide::InScanner(Local.X,Local.Y,Local.Z,Sweep) &&
        !GetWorld()->LineTraceTestByChannel(Landing+FVector(3160,Sweep,150),P->GetActorLocation(),
            ECC_Visibility,FCollisionQueryParams(NAME_None,false,P));
    const bool Delayed=Seen && TideInsertion::HasTiming(State->CompletedObjectives);
    Exposure = BlackTide::Exposure(Exposure,Seen,Delayed ? Delta*.5f : Delta);
    if (Exposure >= 1)
    {
        Exposure = 0;
        P->Health -= 25;
        Feedback = TEXT("Detected   /   Take cover");
    }
    if (P->Health <= 0)
    {
        if(State->LoadCampaign(P,1)){SyncWorld();Feedback=TEXT("Checkpoint restored");return;}
        P->Health = 100;
        const double Rally=State->CompletedObjectives.Contains("BT.Base") ?
            (Phase==BlackTide::Phase::Escape ? 3900. : 0.) : TideForest::Drop;
        P->SetActorLocation(Landing+FVector(Rally,0,100));
        SyncWorld();
        Feedback = TEXT("Regrouped");
    }
}

bool AExpeditionGameMode::LiftStation(FName Key,AExpeditionCharacter* Player)
{
    auto& Done=GetGameInstance<UExpeditionGameInstance>()->CompletedObjectives;
    if(Key=="BT.Vault")
    {
        if(!TideForest::VaultClear(Done)){Notify(TEXT("Vault locked    /    Clear F-4"));return true;}
        if(Done.Contains(Key)){Notify(TEXT("Vault already open"));return true;}
        if(!TideVault::Ready(Done)){Notify(Objective());return true;}
        if(Done.Contains("Evidence.3.1"))
        {
            Done.AddUnique("BT.Vault");
            VaultDoor->SetActorHiddenInGame(true);
            VaultDoor->SetActorEnableCollision(false);
            Sound("Receiver",Player->GetActorLocation());
            Checkpoint();
            return true;
        }
        if(auto* PC=Cast<AExpeditionPlayerController>(Player->GetController()))PC->ShowPanel("Keypad");
        return true;
    }
    if(Key!="BT.Down" && Key!="BT.Up")return false;
    if(Key=="BT.Down" && !TideForest::LiftClear(Done)){Notify(Objective());return true;}
    if(InLift())return true;
    Descending=Key=="BT.Down";
    LiftTime=3;
    Player->ResetAction();
    Player->GetCharacterMovement()->DisableMovement();
    Player->DisableInput(UGameplayStatics::GetPlayerController(this,0));
    Sound("Receiver",Player->GetActorLocation());
    return true;
}

void AExpeditionGameMode::TravelLift(AExpeditionCharacter* Player,bool Down)
{
    auto* State=GetGameInstance<UExpeditionGameInstance>();
    if(Down)
    {
        State->CompletedObjectives.AddUnique("BT.Descent");
        State->DiscoveredLocations.AddUnique("F-4 Vault");
    }
    const FVector Exit=Down?FVector(825,0,-1900):FVector(4780,0,100);
    const FRotator View(0,Down?0.:180.,0);
    Player->SetActorLocationAndRotation(Landing+Exit,View,false,nullptr,ETeleportType::TeleportPhysics);
    Player->GetController()->SetControlRotation(View);
    Player->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    Player->EnableInput(UGameplayStatics::GetPlayerController(this,0));
    State->CompletedObjectives.Remove("BT.Hold");
    Muster();
    Sound("Receiver",Player->GetActorLocation());
    Checkpoint();
}

bool AExpeditionGameMode::SubmitVault(AExpeditionPlayerController* PC)
{
    auto& Done=GetGameInstance<UExpeditionGameInstance>()->CompletedObjectives;
    if(!PC || PC->Panel!="Keypad" || !PC->GetPawn() || InScene() || InLift() ||
       !TideVault::Ready(Done) || FVector::Dist(PC->GetPawn()->GetActorLocation(),
           Landing+FVector(3510,-222,-1927))>340 || !PC->VaultEntry.Submit())return false;
    Done.AddUnique("BT.Vault");
    VaultDoor->SetActorHiddenInGame(true);
    VaultDoor->SetActorEnableCollision(false);
    Sound("Receiver",PC->GetPawn()->GetActorLocation());
    Checkpoint();
    return true;
}
