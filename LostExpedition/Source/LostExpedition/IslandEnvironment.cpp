#include "ExpeditionGameMode.h"
#include "FieldKit.h"
#include "NamarraFinish.h"
#include "ExpeditionPlayerController.h"
#include "ExpeditionAssets.h"
#include "ArchiveGuard.h"
#include "ExpeditionPickup.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Engine/PointLight.h"
#include "Engine/World.h"
#include "Components/LightComponent.h"
#include "Components/AudioComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundBase.h"
#include "Kismet/GameplayStatics.h"
#include "IslandRules.h"
#include "FortFixture.h"
#include "ExpeditionGameInstance.h"
#include "PalmGrove.h"
#include "Misc/PackageName.h"

void AExpeditionGameMode::PlayRecording(FName Key,float Volume)
{
    if (auto* Clip=Effects.Find(Key)) UGameplayStatics::PlaySound2D(this,Clip->Get(),Volume);
}

void AExpeditionGameMode::Sound(FName Key,FVector At,float Gain)
{
    if (const auto* PC = Cast<AExpeditionPlayerController>(GetWorld()->GetFirstPlayerController())) Gain*=PC->Volume;
    if (auto* Clip = Effects.Find(Key); Clip && Gain>0)
        UGameplayStatics::PlaySoundAtLocation(this,Clip->Get(),At,Gain);
}

void AExpeditionGameMode::MixEnvironment(float Delta,FVector Listener)
{
    const auto* PC=Cast<AExpeditionPlayerController>(GetWorld()->GetFirstPlayerController());
    if (!PC) return;
    const FVector Pos=Listener-RegionOrigin();
    const bool RainScene=Sequence==RaidCombat::Scene::WhiteRain;
    const bool Interior=AtFort && Pos.X>-730 && Pos.X<1700 && FMath::Abs(Pos.Y)<1240;
    const float ShoreVolume=AtFort ? FMath::Clamp(float((Pos.X-6400.)/1800.),0.f,1.f)*
        FMath::Clamp(float((Pos.Y+2200.)/4300.),0.f,1.f) :
        RaidOver ? FMath::Clamp(float(1.-Pos.X/4200.),0.f,1.f) : 0.f;
    auto Mix=[&](FName Key,float Level)
    {
        auto* SoundAsset=Effects.Find(Key);
        if (!SoundAsset || !SoundAsset->Get()) return;
        auto& Component=Beds.FindOrAdd(Key);
        const float Gain=Level*PC->Volume;
        if (!IsValid(Component.Get()) && Gain>.001f)
        {
            Component=UGameplayStatics::SpawnSound2D(this,SoundAsset->Get(),.001f);
        }
        if (!IsValid(Component.Get())) return;
        float& LevelNow=MixLevels.FindOrAdd(Key);
        const float Next=FMath::FInterpTo(LevelNow,Gain,Delta,RainScene ? 6.f : 2.2f);
        LevelNow=Next;
        if (Gain<=0 && Next<.001f)
        {
            Component->Stop();
            Component=nullptr;
        }
        else Component->SetVolumeMultiplier(Next);
    };
    const bool AtSea=BuiltZone!=SeaRoute::Port;
    Mix("Propeller",InAircraft && SurveyPlane.Engine ? .28f+.32f*SurveyPlane.Throttle : 0.f);
    if(auto* EngineBed=Beds.FindRef("Propeller").Get())
        EngineBed->SetPitchMultiplier(.72f+.64f*SurveyPlane.Throttle);
    const bool Below=BuiltZone==SeaRoute::Complex;
    Mix("Breakers",BuiltZone==SeaRoute::Desert ? 0.f : Below ? .07f*FMath::Clamp(float(1.-(Listener-SeaOrigin()).X/2200.),0.f,1.f) :
        AtSea ? .34f : ShoreVolume*.39f);
    Mix("Canopy",AtSea ? 0.f : RainScene ? .04f : Interior ? .11f : RaidOver ? .34f : .12f);
    Mix("Monsoon",RainScene ? .48f : 0.f);
}

void AExpeditionGameMode::Surface(UStaticMeshComponent* Mesh,FVector Size,bool Forest)
{
    auto* Material = Forest ? Soil.Get() : Cement.Get();
    if (!Material) return;
    // Share a material for panels with the same exposed span, in centimetres.
    const FIntVector Key(FMath::RoundToInt(FMath::Max(Size.X,Size.Y)),
        FMath::RoundToInt(FMath::Max(Size.Z,FMath::Min(Size.X,Size.Y))),Forest ? 1 : 0);
    if (const auto* Existing=SurfaceMaterials.Find(Key))
    {
        Mesh->SetMaterial(0,Existing->Get());
        return;
    }
    auto* Mat=Mesh->CreateDynamicMaterialInstance(0,Material);
    if (!Mat) return;
    const float Repeat=Forest ? 240.f : 300.f;
    Mat->SetScalarParameterValue("TileU",Key.X/Repeat);
    Mat->SetScalarParameterValue("TileV",Key.Y/Repeat);
    SurfaceMaterials.Add(Key,Mat);
}

void AExpeditionGameMode::ApplyFortLighting()
{
    const bool Enabled=!GetGameInstance<UExpeditionGameInstance>()->CompletedObjectives.Contains("FA.Dark");
    for (APointLight* Lamp : FortLights) Lamp->GetLightComponent()->SetVisibility(Enabled);
}

void AExpeditionGameMode::BuildIsland()
{
    auto* World = GetWorld();
    auto Locate=[](const ExpeditionAssets::Entry& Asset)
    {
        FString Path(Asset.Package);
        if (!FPackageName::DoesPackageExist(Path)) Path=FString(TEXT("/Game/Expedition/"))+Asset.Key;
        if (FPackageName::DoesPackageExist(Path)) return Path+TEXT(".")+Asset.Key;
        UE_LOG(LogTemp,Warning,TEXT("Expedition asset missing: %s. Run the art importer."),Asset.Package);
        return FString();
    };
    for (const auto& Audio:ExpeditionAssets::Sounds)
    {
        const auto Path=Locate(Audio);
        if (!Path.IsEmpty())
            if (auto* Clip=LoadObject<USoundBase>(nullptr,*Path)) Effects.Add(FName(Audio.Key),Clip);
    }
    const auto ConcretePath=Locate(ExpeditionAssets::concrete);
    const auto FloorPath=Locate(ExpeditionAssets::forest_floor);
    if (!ConcretePath.IsEmpty()) Cement=LoadObject<UMaterialInterface>(nullptr,*ConcretePath);
    if (!FloorPath.IsEmpty()) Soil=LoadObject<UMaterialInterface>(nullptr,*FloorPath);

    const FLinearColor Moss(.09,.16,.08),Rock(.29,.32,.31),Iron(.08,.13,.14),Gold(.98,.53,.08);
    auto Tint = [](UStaticMeshComponent* Mesh,FLinearColor Color)
    {
        if (auto* Mat = Mesh->CreateDynamicMaterialInstance(0)) Mat->SetVectorParameterValue("Color",Color);
    };
    FVector Base;
    auto Box = [&](FVector At,FVector Size,FLinearColor Color,bool Solid=true)
    {
        auto* Part = World->SpawnActor<AStaticMeshActor>();
        auto* Mesh = Part->GetStaticMeshComponent();
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetStaticMesh(Block);
        Mesh->SetCollisionProfileName(Solid ? TEXT("BlockAllDynamic") : TEXT("NoCollision"));
        Part->SetActorLocation(Base+At);
        Part->SetActorScale3D(Size/100.);
        Tint(Mesh,Color);
        if (Color==Moss || Color==Rock) Surface(Mesh,Size,Color==Moss);
        return Part;
    };
    auto* Cylinder = LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    auto* Grove = World->SpawnActor<AStaticMeshActor>();
    auto Batch = [&](FLinearColor Color,UStaticMesh* Shape)
    {
        auto* BatchMesh = NewObject<UInstancedStaticMeshComponent>(Grove);
        BatchMesh->SetMobility(EComponentMobility::Movable);
        BatchMesh->SetStaticMesh(Shape);
        BatchMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        BatchMesh->RegisterComponent();
        Grove->AddInstanceComponent(BatchMesh);
        Tint(BatchMesh,Color);
        return BatchMesh;
    };
    FRandomStream Seed(831);
    Rain = Batch(FLinearColor(.58,.73,.81),Block);
    Rain->SetCastShadow(false);
    Rain->SetVisibility(false);
    BurstLight = World->SpawnActor<APointLight>();
    BurstLight->GetLightComponent()->SetMobility(EComponentMobility::Movable);
    BurstLight->GetLightComponent()->SetCastShadows(false);
    BurstLight->GetLightComponent()->SetIntensity(0);
    BurstLight->GetLightComponent()->SetLightColor(FLinearColor(1,.46,.12));
    for (int Drop=0; Drop<540; ++Drop)
    {
        const FVector At(Seed.FRandRange(-1120,1120),Seed.FRandRange(-1120,1120),Seed.FRandRange(-350,730));
        Rain->AddInstance(FTransform(FRotator(14,0,0),At,FVector(.006,.006,.52)));
    }
    // Noninteractive fittings share draw calls and leave the navigation surfaces intact.
    auto* Hardware = Batch(Iron,Block);
    auto* Canvas = Batch(FLinearColor(.28,.28,.155),Block);
    // A reviewed cot may replace only the visual layers. Keep the established collision.
    UInstancedStaticMeshComponent* Cots=nullptr;
    if (*ExpeditionAssets::FieldCot)
    {
        const FString Path=FString(ExpeditionAssets::FieldCot)+TEXT(".SM_FieldCot");
        if (auto* Asset=LoadObject<UStaticMesh>(nullptr,*Path))
        {
            const FBox Bounds=Asset->GetBoundingBox();
            const FVector Extent=Bounds.GetSize();
            const FVector Center=Bounds.GetCenter();
            if (Extent.X>=185 && Extent.X<=238 && Extent.Y>=74 && Extent.Y<=112 &&
                Extent.Z>=45 && Extent.Z<=78 && FMath::Abs(Bounds.Min.Z)<=2 &&
                FMath::Abs(Center.X)<=2 && FMath::Abs(Center.Y)<=2)
            {
                Cots=NewObject<UInstancedStaticMeshComponent>(Grove);
                Cots->SetMobility(EComponentMobility::Movable);
                Cots->SetStaticMesh(Asset);
                Cots->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Cots->SetCullDistances(3800,5000);
                Grove->AddInstanceComponent(Cots);
                Cots->RegisterComponent();
            }
        }
        if (!Cots) UE_LOG(LogTemp,Warning,TEXT("Field cot missing or outside bounds. Using temporary beds."));
    }
    auto* Rust = Batch(FLinearColor(.305,.125,.054),Block);
    auto* Linen = Batch(FLinearColor(.54,.51,.37),Block);
    auto Detail = [&](UInstancedStaticMeshComponent* Group,FVector Point,FVector Size,float Yaw=0)
    {
        Group->AddInstance(FTransform(FRotator(0,Yaw,0),Base+Point,Size/100.),true);
    };
    for (bool Fort : {false,true})
    {
        Base = Landing+FVector(Fort ? Island::Fort : Island::Shore,0,0);
        auto* Ground=Box({2400,0,-60},{8000,4800,120},Moss);
        Ground->Tags.Add("ForestGround");
        NamarraFinish::Apply(Ground,Fort?TEXT("forest_leaves_02"):TEXT("forest_ground_04"),395);
        auto Strip=[&](const TCHAR* Key,FVector Center,FVector Span,double Scale=250.)
        {
            NamarraFinish::Apply(Box(Center,Span,Iron,false),Key,Scale);
        };
        for (int Side : {-1,1})
        {
            NamarraFinish::Apply(Box({2400,Side*2360.,180},{8000,80,420},Rock),
                Fort?TEXT("rock_pitted_mossy"):TEXT("cliff_side"),475);
            if (!Fort && Side<0)
            {
                Box({-1550,0,40},{100,4800,90},Iron);
                auto* Limit = Box({-1550,0,285},{50,4800,440},Iron);
                Limit->SetActorHiddenInGame(true);
            }
            else if (Fort && Side>0)
            {
                for (int Bank : {-1,1}) Box({6350,Bank*1360.,180},{100,2080,420},Rock);
                PortGate = Box({6350,0,210},{90,640,420},Iron);
            }
            else Box({2400+Side*3950.,0,180},{100,4800,420},Rock);
        }
        if (Cylinder) BuildPalmGrove(Grove,Cylinder,Base,Fort ? 517 : 831);
        for (const auto& Site : Island::Sites)
        {
            const bool OnShore = &Site==&Island::Sites[0];
            if (!Site.Key[0] || OnShore==Fort) continue;
            const FVector At(Site.X,Site.Y,115);
            Box(At-FVector(0,0,66),{108,115,98},Iron);
            FTransform Pose(FRotator::ZeroRotator,Base+At,FVector(.5,.62,.34));
            auto* Pickup = World->SpawnActorDeferred<AExpeditionPickup>(AExpeditionPickup::StaticClass(),
                Pose,nullptr,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
            Pickup->PersistentId = FName(UTF8_TO_TCHAR(Site.Key));
            Pickup->ItemId = FName(UTF8_TO_TCHAR(Site.Item));
            Pickup->Mesh->SetStaticMesh(Block);
            Tint(Pickup->Mesh,Gold);
            Pickup->FinishSpawning(Pose);
        }
        if (!Fort)
        {
            for (int i=0; i<15; ++i) Team.Add(World->SpawnActor<AArchiveGuard>());
            Box({-3750,0,-44},{4800,12600,52},FLinearColor(.015,.17,.23),false);
            Strip(TEXT("coast_sand_rocks_02"),{-1250,0,.5},{500,4600,1},350);
            Strip(TEXT("coast_sand_03"),{-400,0,.5},{1200,4600,1},360);
            Strip(TEXT("coral_gravel"),{665,0,.5},{930,4500,1},310);
            Strip(TEXT("mud_forest"),{1815,0,.5},{1370,445,1},285);
            NamarraFinish::Apply(Box({-850,0,24},{1280,730,48},Iron),TEXT("weathered_brown_planks"));
            Box({-990,0,175},{550,600,260},Rock);
            Box({1430,-520,64},{330,320,128},Iron);
            NamarraFinish::Apply(Box({3150,0,190},{520,780,380},Rock),TEXT("coral_stone_wall"));
            continue;
        }
        // Two wings with a shared corridor, open doors and a maintenance yard.
        NamarraFinish::Apply(Box({500,0,2},{2500,2490,4},Rock),TEXT("volcanic_rock_tiles"));
        Strip(TEXT("old_linoleum_flooring_01"),{-110,-730,4.5},{1190,970,1},185);
        Strip(TEXT("old_wooden_floor_02"),{-110,730,4.5},{1190,970,1},200);
        Strip(TEXT("dirty_tiles"),{1100,730,4.5},{1150,970,1},145);
        Strip(TEXT("chipped_concrete"),{1100,-730,4.5},{1150,970,1});
        Strip(TEXT("mossy_brick_floor"),{2220,0,.5},{940,2440,1});
        Strip(TEXT("leaf_scattered_gravel"),{4150,0,.5},{2920,420,1},295);
        NamarraFinish::Apply(Box({-730,0,220},{40,2500,440},Rock),TEXT("coral_fort_wall_01"));
        for (int Side : {-1,1})
        {
            NamarraFinish::Apply(Box({500,Side*1240.,220},{2500,40,440},Rock),TEXT("worn_mossy_plasterwall"));
            NamarraFinish::Apply(Box({1720,Side*730.,220},{40,1040,440},Rock),TEXT("mossy_stone_wall"));
            NamarraFinish::Apply(Box({500,Side*710.,445},{2500,1090,40},Rock),TEXT("worn_corrugated_iron"));
            Box({500,Side*725.,210},{35,1030,420},Rock);
            for (double X : {-630.,435.,1610.}) Box({X,Side*210.,215},{205,40,430},Rock);
            for (double X : {0.,1100.})
            {
                auto* Lamp = World->SpawnActor<APointLight>(Base+FVector(X,Side*670.,355),FRotator::ZeroRotator);
                Lamp->GetLightComponent()->SetMobility(EComponentMobility::Movable);
                Lamp->GetLightComponent()->SetIntensity(5200);
                FortLights.Add(Lamp);
            }
        }
        for (int i=0;i<3;++i)
        {
            const double Bed = -520.+i*335;
            auto* Frame = Box({Bed,-1080,30},{238,112,60},Iron);
            Frame->SetActorHiddenInGame(true);
            if (Cots)
            {
                Cots->AddInstance(FTransform(FRotator::ZeroRotator,Base+FVector(Bed,-1080,4)),true);
                continue;
            }
            Frame->SetActorHiddenInGame(false);
            if (FieldKit::Attach(Frame->GetStaticMeshComponent(),"BarracksCot",4)) continue;
            Frame->SetActorHiddenInGame(true);
            for (double End : {-114.,114.})
                for (double Edge : {-51.,51.})
                    Detail(Hardware,{Bed+End,-1080+Edge,37},{5,5,68});
            Detail(Hardware,{Bed,-1080,39},{238,112,8});
            Detail(Canvas,{Bed,-1080,51},{228,106,16});
            Detail(Linen,{Bed-82,-1080,65},{42,78,12},i*3-4);
            Detail(i==1 ? Linen : Canvas,{Bed+58,-1080,64},{76,103,9},i==2 ? 8 : 0);
        }
        for (int i=0;i<4;++i)
        {
            const double Shelf = -1050.+i*220;
            auto* Shelves=Box({1350,Shelf,88},{225,185,176},Iron);
            if (FieldKit::Attach(Shelves->GetStaticMeshComponent(),"StoresRack")) continue;
            for (double X : {1260.,1440.})
            {
                Detail(Rust,{X,Shelf,177},{9,188,4});
                Detail(Rust,{X,Shelf+93,88},{9,4,176});
                Detail(Rust,{X,Shelf-93,88},{9,4,176});
            }
            Detail(Linen,{1236,Shelf,124},{4,44,21});
        }
        for (int Edge : {-1,1})
        {
            Detail(Rust,{490,Edge*196.,370},{2430,9,10});
            for (int Bracket=0; Bracket<8; ++Bracket)
                Detail(Hardware,{-609.+Bracket*307,Edge*196.,370},{8,14,18});
            for (int Stain=0; Stain<33; ++Stain)
            {
                const double H = Seed.FRandRange(25,155);
                Detail(Rust,{1741,Edge*Seed.FRandRange(255,1180),438-H*.5},
                    {2,Seed.FRandRange(1,7),H});
            }
        }
        auto Fixture=[&](EFortFixture Kind,FVector Center,FVector Size,FLinearColor Paint)
        {
            auto* Actor=World->SpawnActor<AFortFixture>();
            Actor->Kind=Kind;
            auto* Mesh=Actor->GetStaticMeshComponent();
            Mesh->SetMobility(EComponentMobility::Movable);
            Mesh->SetStaticMesh(Block);
            Mesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
            Actor->SetActorLocation(Base+Center);
            Actor->SetActorScale3D(Size/100.);
            Tint(Mesh,Paint);
            FieldKit::Attach(Mesh,Kind==EFortFixture::Desk ? FName("FieldDesk") :
                Kind==EFortFixture::Locker ? FName("Locker") : FName("Breaker"));
        };
        Fixture(EFortFixture::Desk,{960,1179,71},{156,78,134},Gold);
        Fixture(EFortFixture::Locker,{760,1179,101},{134,76,194},Iron);
        Detail(Rust,{760,1140,138},{88,3,12});
        Detail(Hardware,{805,1135,94},{6,10,26});
        Fixture(EFortFixture::Breaker,{435,177,138},{48,25,68},Gold);
        FieldKit::Attach(Box({1300,950,54},{220,135,108},Iron)->GetStaticMeshComponent(),"StoresChest");
        auto* RackProxy=Box({1930,-945,165},{200,80,330},Iron);
        if (!FieldKit::Attach(RackProxy->GetStaticMeshComponent(),"SwitchRack"))
        for (int Rack=0;Rack<6;++Rack)
        {
            Detail(Hardware,{1930,-901,60.+Rack*24},{179,12,17});
            for (int Dial=0;Dial<5;++Dial)
                Detail(Rust,{1860.+Dial*25,-892,60.+Rack*24},{8,7,7});
        }
        RadioLight = Box({1930,-895,230},{140,14,22},Gold,false);
        Box({2200,1100,80},{400,170,160},Iron);
        for (int i=0;i<5;++i)
        {
            static const FName Stone[]={"Basalt","LavaShelf","Tuff"};
            static const FName Plant[]={"GroundPalm","Broadleaf","BirdsNest"};
            const double Side=i%2 ? -1. : 1.;
            const double X=3210.+i*460;
            auto* Outcrop=Box({X,Side*660,100},{270,430,200},Rock);
            FieldKit::Attach(Outcrop->GetStaticMeshComponent(),Stone[i%3]);
            for (int j=-1;j<=1;++j)
            {
                auto* Understory=Box({X+j*109,Side*(422+35*j*j),1},{2,2,2},Moss,false);
                Understory->SetActorRotation(FRotator(0,53*i+127*j,0));
                FieldKit::Attach(Understory->GetStaticMeshComponent(),Plant[(i+j+3)%3]);
            }
        }
        FieldKit::Attach(Box({5690,0,420},{45,45,840},Iron)->GetStaticMeshComponent(),"LatticeMast");
        auto* ArrayProxy = Box({5690,0,780},{80,470,170},Gold,false);
        Antenna=ArrayProxy;
        FieldKit::Attach(ArrayProxy->GetStaticMeshComponent(),"RelayArray");
        Lookout = World->SpawnActor<AArchiveGuard>();
        BuildPort();
    }
}
