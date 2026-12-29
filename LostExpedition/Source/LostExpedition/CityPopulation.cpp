#include "ExpeditionGameMode.h"
#include "CityRelief.h"
#include "CityFittings.h"
#include "ExpeditionScenery.h"
#include "Components/PointLightComponent.h"
#include "Engine/PointLight.h"
#include "Components/LightComponent.h"
#include "FieldKit.h"
#include "ExpeditionGameInstance.h"
#include "CityBehavior.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "CitySite.h"
#include "ArchiveGuard.h"
#include "ExpeditionCharacter.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"

namespace
{
    FVector Deck(Aegis::District D)
    {
        const auto& Z=Aegis::Zones[D];
        return FVector(Z.X,Z.Y,Z.Z);
    }
    FVector SiteAt(int Index)
    {
        const auto& S=Aegis::Sites[Index];
        return Deck(S.D)+FVector(S.X,S.Y,90);
    }
}

void AExpeditionGameMode::BuildCity()
{
    const FVector Base=SeaOrigin();
    auto Fixture=[&](FVector Where,FVector Size,FLinearColor Tint,int Index=-1){
        AStaticMeshActor* Part=Index<0 ? GetWorld()->SpawnActor<AStaticMeshActor>() : GetWorld()->SpawnActor<ACitySite>();
        auto* Mesh=Part->GetStaticMeshComponent();
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetStaticMesh(Block);
        Mesh->SetCollisionProfileName(Index<0 ? TEXT("NoCollision") : TEXT("BlockAllDynamic"));
        Part->SetActorLocation(Base+Where);
        Part->SetActorScale3D(Size/100.);
        if (auto* Mat=Mesh->CreateDynamicMaterialInstance(0)) Mat->SetVectorParameterValue("Color",Tint);
        SeaActors.Add(Part);
        return Part;
    };
    for (int i=0;i<Aegis::SiteCount;++i)
    {
        const auto& S=Aegis::Sites[i];
        const bool Plate=S.Type==Aegis::Range;
        auto* Part=CastChecked<ACitySite>(Fixture(SiteAt(i),Plate ? FVector(24,138,180) : FVector(74,84,180),
            Plate ? FLinearColor(.9,.05,.025) : S.Type==Aegis::Quiet ? FLinearColor(.2,.63,.53) :
            S.Type==Aegis::RecordFile ? FLinearColor(.75,.76,.59) : FLinearColor(.88,.43,.095),i));
        if (S.Type==Aegis::AidCase)
        {
            Part->SetActorScale3D(FVector(.54,.36,.11));
            Part->AddActorWorldOffset(FVector(0,0,-4.5));
            if (!FExpeditionScenery::Mount(Part->GetStaticMeshComponent(),TEXT("medical_box")))
                FieldKit::Attach(Part->GetStaticMeshComponent(),"TraumaCase");
            Part->Index=i;
            CityPoints.Add(Part);
            continue;
        }
        if (S.Type==Aegis::Witness)
        {
            auto* Person=GetWorld()->SpawnActor<AArchiveGuard>();
            Person->Deploy(NAME_None,Part->GetActorLocation(),0,1,false);
            Person->SetCivilian(FLinearColor(.11+.08*(i%4),.19+.09*(i%5),.13+.06*(i%3)));
            Person->SetActorScale3D(FVector(1.,1.,.93+.035*(i%5)));
            Witnesses.Add(i,Person);
            SeaActors.Add(Person);
            Part->GetStaticMeshComponent()->SetVisibility(false);
            Part->Index=i;
            CityPoints.Add(Part);
            continue;
        }
        // Fixtures share the existing interaction trace. Details are nonblocking children
        // so event visibility and restore operate on the whole object.
        auto Detail=[&](FVector Offset,FVector Dimensions,FLinearColor Color)
        {
            auto* Piece=NewObject<UStaticMeshComponent>(Part);
            Piece->SetMobility(EComponentMobility::Movable);
            Piece->SetupAttachment(Part->GetRootComponent());
            Piece->SetStaticMesh(Block);
            Piece->SetCollisionProfileName(TEXT("NoCollision"));
            Part->AddInstanceComponent(Piece);
            Piece->RegisterComponent();
            Piece->SetWorldLocation(Part->GetActorLocation()+Offset);
            Piece->SetWorldScale3D(Dimensions/100.);
            if (auto* Material=Piece->CreateDynamicMaterialInstance(0)) Material->SetVectorParameterValue("Color",Color);
        };
        const FLinearColor Dark(.034,.052,.066),Ivory(.86,.84,.68);
        FName Model;
        if (S.Type==Aegis::Pump) Model="IsolationValve";
        else if (S.Type==Aegis::RecordFile) Model="Register";
        else if (Plate) Model="Security";
        else if (S.Type==Aegis::Exit) Model="Helm";
        else if (S.Type==Aegis::Control || S.Type==Aegis::Quiet)
        {
            const FName Event(UTF8_TO_TCHAR(S.Event));
            if (Event=="Analysis") Model="Microscope";
            else if (Event=="Isolate") Model="IsolationValve";
            else if (S.Type==Aegis::Quiet) Model="SignalDesk";
            else if (S.D==Aegis::Cargo || S.D==Aegis::Industry) Model="Freight";
            else if (S.D==Aegis::Military || S.D==Aegis::Defense) Model="Security";
            else if (S.D==Aegis::Hub) Model="Dispatch";
            else Model="Terminal";
        }
        if (!Model.IsNone() && FieldKit::Attach(Part->GetStaticMeshComponent(),Model))
        {
            // Keep interaction bounds close to the visible object, anchored at deck height.
            const double Height=Plate ? 180 : S.Type==Aegis::RecordFile ? 104 : 136;
            Part->SetActorScale3D(Plate ? FVector(.24,1.38,1.8) : FVector(.74,.84,Height/100));
            Part->AddActorWorldOffset(FVector(0,0,Height*.5-90));
        }
        else if (S.Type==Aegis::RecordFile)
        {
            Part->SetActorScale3D(FVector(.74,.84,1.04));
            Part->AddActorWorldOffset(FVector(0,0,-38));
            Detail({0,0,54},{51,36,4},Dark);
            Detail({0,0,57},{45,32,2},Ivory);
            for (int Row=0;Row<4;++Row) Detail({-10.+Row*6,0,59},{2,21,1},Dark);
        }
        else if (S.Type==Aegis::Optional)
        {
            for (double Side:{-1.,1.})
            {
                Detail({Side*38,0,9},{4,78,81},Dark);
                for (int Bar=0;Bar<6;++Bar)
                    Detail({Side*41,-28.+Bar*9+(Bar>=3?9:0),9},{3,4,Bar%3==1?44.:31.},Ivory);
                if (S.D==Aegis::Research) Detail({Side*42,0,44},{5,68,6},FLinearColor(.08,.86,.72));
                if (S.D==Aegis::Industry) Detail({Side*42,0,-29},{5,69,12},FLinearColor(.63,.09,.05));
            }
        }
        else if (Plate)
        {
            for (double Side:{-1.,1.})
            {
                Detail({Side*13,0,23},{1,86,86},Ivory);
                Detail({Side*14,0,23},{1,42,42},Dark);
            }
        }
        else
        {
            Part->SetActorScale3D(FVector(.74,.84,1.36));
            Part->AddActorWorldOffset(FVector(0,0,-22));
            for (double Side:{-1.,1.})
            {
                Detail({Side*38,0,34},{3,67,49},Dark);
                Detail({Side*40,0,26},{2,36,4},FLinearColor(.1,1,.63));
            }
        }
        if (Plate)
        {
            Detail({0,0,88},{82,72,38},Dark);
            Detail({-69,0,90},{75,14,14},Dark);
            Detail({-23,0,13},{12,75,61},FLinearColor(1,.24,.03));
        }
        Part->Index=i;
        CityPoints.Add(Part);
    }
    for (int j=0;j<Aegis::DistrictCount;++j)
    {
        const FVector Center=Deck(Aegis::District(j));
        auto* Beacon=Fixture(Center+FVector(1490,-1470,867),{266,245,52},FLinearColor(.13,2,.85));
        Beacons.Add(Beacon);
        FieldKit::Attach(Beacon->GetStaticMeshComponent(),"DistrictBeacon");
        if (j>0)
        {
            auto* Board=Fixture(Center+FVector(0,0,485),{28,912,118},FLinearColor(.024,.044,.062));
            for (int Face:{-1,1})
            {
                auto* Sign=NewObject<UTextRenderComponent>(Board);
                Sign->SetupAttachment(Board->GetRootComponent());
                Sign->SetMobility(EComponentMobility::Movable);
                Sign->SetText(FText::FromString(UTF8_TO_TCHAR(Aegis::Zones[j].Name)));
                Sign->SetHorizontalAlignment(EHTA_Center);
                Sign->SetVerticalAlignment(EVRTA_TextCenter);
                Sign->SetWorldSize(68);
                Sign->SetTextRenderColor(FColor(226,211,158));
                Board->Tags.AddUnique("CitySign");
                Board->AddInstanceComponent(Sign);
                Sign->RegisterComponent();
                Sign->SetWorldScale3D(FVector::OneVector);
                Sign->SetWorldLocationAndRotation(Board->GetActorLocation()+FVector(16*Face,0,0),
                    FRotator(0,Face>0 ? 0 : 180,0));
            }
        }
        auto* Guard=GetWorld()->SpawnActor<AArchiveGuard>();
        Watch.Add(Guard);
        SeaActors.Add(Guard);
    }
    for (const auto& Item:Aegis::Fittings)
    {
        const FVector Size(Item.Width,Item.Depth,Item.Height);
        auto* Prop=Fixture(Deck(Item.Area)+FVector(Item.X,Item.Y,Item.Z+Size.Z*.5),Size,FLinearColor(.23,.28,.27));
        auto* Proxy=Prop->GetStaticMeshComponent();
        if (!FExpeditionScenery::Mount(Proxy,UTF8_TO_TCHAR(Item.Model)))
        {
            UE_LOG(LogTemp,Warning,TEXT("Aegis missing fitted mesh: %s"),UTF8_TO_TCHAR(Item.Model));
            Prop->SetActorHiddenInGame(true);
            continue;
        }
        Prop->Tags.AddUnique("CityFitting");
        if (Item.Z<200) Proxy->SetCollisionProfileName(TEXT("BlockAllDynamic"));
        TArray<UStaticMeshComponent*> Parts;
        Prop->GetComponents(Parts);
        for (auto* Piece:Parts) if (Piece!=Proxy) Piece->SetCullDistance(4600.f);
    }
    // Emergency shutters leave the screened bypass walkable.
    Blackouts.Add(Fixture(Deck(Aegis::Residential)+FVector(0,1540,132),{485,42,264},FLinearColor(.5,.11,.028)));
    // The old range is scenery only. The live mission uses the separate sentry controller.
    for (double Y:{-1120.,-800.,-480.})
    {
        auto* Backstop=Fixture(Deck(Aegis::Military)+FVector(1540,Y,90),{24,138,180},FLinearColor(.3,.32,.36));
        FieldKit::Attach(Backstop->GetStaticMeshComponent(),"RangePlate");
    }
    for (int Side:{-1,1})
    {
        const FVector Position=Base+Deck(Aegis::Residential)+FVector(Side*1210.,-1030,288);
        auto* Lamp=GetWorld()->SpawnActor<APointLight>(Position,FRotator::ZeroRotator);
        Lamp->GetLightComponent()->SetMobility(EComponentMobility::Movable);
        Lamp->GetLightComponent()->SetCastShadows(false);
        ShelterLamps.Add(Lamp);
        SeaActors.Add(Lamp);
    }
    for (double Side:{-1.,1.})
    {
        const FVector Anchor=Deck(Aegis::Lower)+FVector(200,Side*875,330);
        auto* Housing=Fixture(Anchor,{285,84,42},FLinearColor(.07,.1,.12));
        Housing->Tags.AddUnique("CitySign");
        for (int Face:{-1,1})
        {
            auto* Mark=NewObject<UTextRenderComponent>(Housing);
            Mark->SetupAttachment(Housing->GetRootComponent());
            Mark->SetMobility(EComponentMobility::Movable);
            Mark->SetText(FText::FromString(Side<0 ? TEXT("A   /   INTAKE") : TEXT("B   /   DISCHARGE")));
            Mark->SetHorizontalAlignment(EHTA_Center);
            Mark->SetVerticalAlignment(EVRTA_TextCenter);
            Mark->SetWorldSize(23);
            Mark->SetTextRenderColor(FColor(255,201,90));
            Housing->AddInstanceComponent(Mark);
            Mark->RegisterComponent();
            Mark->SetWorldScale3D(FVector::OneVector);
            Mark->SetWorldLocationAndRotation(Base+Anchor+FVector(0,Face*44,0),FRotator(0,Face*90,0));
        }
        Fixture(Anchor-FVector(0,0,24),{250,52,6},FLinearColor(.86,.91,.88));
        auto* Lamp=GetWorld()->SpawnActor<APointLight>(Base+Anchor-FVector(0,0,45),FRotator::ZeroRotator);
        auto* Light=CastChecked<UPointLightComponent>(Lamp->GetLightComponent());
        Light->SetMobility(EComponentMobility::Movable);
        Light->SetCastShadows(false);
        Light->SetAttenuationRadius(1220);
        GalleryLights.Add(Lamp);
        SeaActors.Add(Lamp);
    }
    Flood=Fixture(Deck(Aegis::Lower)+FVector(0,0,22),{3040,650,40},FLinearColor(.04,.28,.35));
    for (int i=0;i<19;++i)
    {
        auto* Person=GetWorld()->SpawnActor<AArchiveGuard>();
        Person->Deploy(NAME_None,Base,0,1,false);
        Person->SetCivilian(i==0 ? FLinearColor(.09,.25,.2) : i==1 ? FLinearColor(.12,.43,.51) :
            i==2 ? FLinearColor(.57,.29,.08) : FLinearColor(.13+.1*(i%5),.19+.12*(i%4),.29));
        Person->SetActorScale3D(FVector(1.+.05*(i%3),1.,.94+.03*(i%5)));
        Locals.Add(Person);
        SeaActors.Add(Person);
    }
}

void AExpeditionGameMode::RefreshCity()
{
    if (!CityPoints.Num()) return;
    const auto* S=GetGameInstance<UExpeditionGameInstance>();
    const auto& T=S->CityTrail();
    const bool Escaped=T.Mission>Aegis::MissionCount;
    const auto Relief=Aegis::ReadRelief(S->CompletedObjectives);
    for (auto& Lamp:ShelterLamps)
    {
        const bool Failure=T.Mission==11 && !Relief.BackupLights();
        Lamp->GetLightComponent()->SetLightColor(Failure ? FLinearColor(1,.08,.01) : FLinearColor(.12,1,.64));
        Lamp->GetLightComponent()->SetIntensity(Escaped ? 0 : Failure ? 750 : 6300);
    }
    SentryLock=false;
    for (int i=0;i<Blackouts.Num();++i)
    {
        const bool Closed=T.Mission==11 && (Relief.NeedSecurity() || !Relief.BackupLights());
        Blackouts[i]->SetActorHiddenInGame(!Closed);
        Blackouts[i]->SetActorEnableCollision(Closed);
        CastChecked<AStaticMeshActor>(Blackouts[i].Get())->GetStaticMeshComponent()->SetCollisionProfileName(
            Closed ? TEXT("BlockAllDynamic") : TEXT("NoCollision"));
    }
    for (ACitySite* Point:CityPoints)
    {
        const auto& Site=Aegis::Sites[Point->Index];
        const bool Visible=Aegis::SiteOpen(T,Site) &&
            (Site.Type!=Aegis::AidCase || !S->CompletedObjectives.Contains("City.LabKit")) &&
            (Site.Type!=Aegis::Witness || !S->CompletedObjectives.Contains(FName(UTF8_TO_TCHAR(Site.Event)))) && !(Site.Type==Aegis::Evac &&
            S->CompletedObjectives.Contains(std::string_view(Site.Event)=="Clinic" ? FName("Evac.Clinic") : FName("Evac.Homes")));
        if (Site.Type==Aegis::Pump)
        {
            const bool Active=Visible && !Relief.Dry &&
                !(std::string_view(Site.Event)=="City.PumpA" && S->CompletedObjectives.Contains("City.PumpA"));
            Point->SetActorHiddenInGame(!Active);
            Point->SetActorEnableCollision(Active);
            continue;
        }
        if (auto* Person=Witnesses.Find(Point->Index)) (*Person)->SetActorHiddenInGame(!Visible);
        Point->SetActorHiddenInGame(!Visible);
        Point->SetActorEnableCollision(Visible);
    }
    const bool Alert=S->CompletedObjectives.Contains("City.Alert");
    if (T.Has("Saran") && !T.Has("Regroup")) { bWaiting=false; TrailMarks.Reset(); }
    for (AActor* Actor:SeaActors)
    {
        if (Actor->ActorHasTag("CitySign")) Actor->SetActorHiddenInGame(Escaped);
        if (Actor->ActorHasTag("CityFitting"))
        {
            Actor->SetActorHiddenInGame(Escaped);
            Actor->SetActorEnableCollision(!Escaped);
        }
    }
    if (LinkLamp) LinkLamp->SetActorHiddenInGame(Escaped || !T.Has("Board"));
    for (int j=0;j<Watch.Num();++j)
    {
        const auto D=Aegis::District(j);
        const FName Key(*FString::Printf(TEXT("City.Watch.%d"),j));
        const bool Duty=Aegis::OnWatch(T,D,Alert) ||
            (T.Mission==11 && Relief.NeedSecurity() && D==Aegis::Residential && !T.Has("Homes"));
        auto* Guard=Watch[j].Get();
        const bool Diverted=(D==Aegis::Industry && (WorkComplete(2007)||WorkComplete(2008))) ||
            (D==Aegis::Military && WorkComplete(2016)) || (D==Aegis::Cargo && WorkComplete(2024)) ||
            (D==Aegis::Residential && WorkComplete(2019));
        const bool Absent=Diverted || !Duty || S->CompletedObjectives.Contains(Key);
        if (Guard->Id!=Key || Guard->IsHidden()!=Absent)
            Guard->Deploy(Key,SeaOrigin()+Deck(D)+FVector(-250,0,90),j==Aegis::Aviation ? 0.f : 1100.f,T.Mission==11 ? 1.5f : T.World.Resupply() ? .84f : 1.15f,Absent);
        Beacons[j]->SetActorHiddenInGame(!T.World.Running(D));
    }
    const bool SurgeActive=!Escaped && T.World.Flooded && !Relief.Dry;
    Flood->SetActorHiddenInGame(!SurgeActive);
    for (auto& Lamp:GalleryLights)
    {
        Lamp->GetLightComponent()->SetLightColor(SurgeActive ? FLinearColor(1,.18,.025) : FLinearColor(.55,.83,1));
        Lamp->GetLightComponent()->SetIntensity(Escaped ? 0 : 3700);
    }
    for (int i=0;i<Locals.Num();++i)
    {
        const bool Visible=i==0 ? T.Mission>=5 && (!T.Has("Saran") || T.Has("Regroup")) :
            i==1 ? T.Mission>=3 : i==2 ? T.Mission>=4 : i<11 ? !T.Has(i<7 ? "Clinic" : "Homes") :
            i<15 ? !T.Has("StopProduction") : !T.Has("Silence");
        if (i<=2 && T.Has("ClosePort"))
            Locals[i]->SetActorLocation(SeaOrigin()+FVector(40+125*i,170,90));
        else if (i==2 && T.Mission==11)
            Locals[i]->SetActorLocation(SeaOrigin()+Deck(Aegis::Residential)+FVector(-560,1250,90));
        const bool Sheltered=i>=3 && i<=10 && T.Has(i<7 ? "Clinic" : "Homes");
        if (Sheltered)
        {
            const bool Late=S->CompletedObjectives.Contains(i<7 ? FName("Rescue.ClinicDelay") : FName("Rescue.HomesDelay"));
            Locals[i]->SetActorLocation(SeaOrigin()+Deck(Aegis::Residential)+
                FVector((i<7 ? -1 : 1)*(345+110*(i%4)),Late ? -1120 : -1440,90));
        }
        Locals[i]->SetActorHiddenInGame((!Visible && !Sheltered) || T.Mission<2 || Escaped);
    }
}

void AExpeditionGameMode::CityCommand()
{
    auto* Ward=UGameplayStatics::GetPlayerPawn(this,0);
    const auto& T=GetGameInstance<UExpeditionGameInstance>()->CityTrail();
    if (!Ward || Locals.IsEmpty() || Locals[0]->IsHidden() || !T.Has("Cross") || T.Has("ClosePort")) return;
    auto* PC=UGameplayStatics::GetPlayerController(this,0);
    if (PC && PC->IsInputKeyDown(EKeys::LeftShift))
    {
        FVector Eye;
        FRotator Look;
        PC->GetPlayerViewPoint(Eye,Look);
        FHitResult Hit;
        FCollisionQueryParams Query(NAME_None,false,Ward);
        const FVector From=Locals[0]->GetActorLocation();
        if (GetWorld()->LineTraceSingleByChannel(Hit,Eye,Eye+Look.Vector()*2100,ECC_Visibility,Query) &&
            Hit.ImpactNormal.Z>.9 && FMath::Abs(Hit.ImpactPoint.Z+90-From.Z)<32 &&
            FVector::Dist2D(From,Hit.ImpactPoint)<1100)
        {
            const FVector To=Hit.ImpactPoint+FVector(0,0,90);
            bool Clear=!GetWorld()->LineTraceTestByChannel(From,To,ECC_Visibility,Query);
            for (int k=1;Clear && k<=10;++k)
            {
                const FVector Check=From+(To-From)*(k*.1);
                Clear=GetWorld()->LineTraceTestByChannel(Check,Check-FVector(0,0,125),ECC_Visibility,Query);
            }
            if (Clear)
            {
                Rally=To;
                bWaiting=true;
                TrailMarks.Reset();
                Notify(TEXT("Cross    Moving. I'll wait there."));
                return;
            }
        }
        Notify(TEXT("Cross    No clear route from here."));
        return;
    }
    bWaiting=!bWaiting;
    Rally=Locals[0]->GetActorLocation();
    TrailMarks.Reset();
    Notify(bWaiting ? TEXT("Cross    Holding here.") : TEXT("Cross    With you."));
}

void AExpeditionGameMode::CityTick(float Delta,AExpeditionCharacter* Ward)
{
    auto* S=GetGameInstance<UExpeditionGameInstance>();
    const auto& T=S->CityTrail();
    if (T.Mission<2 || T.Mission>Aegis::MissionCount) return; // No active city simulation outside these chapters.
    const FVector Base=SeaOrigin(),Here=Ward->GetActorLocation();
    CityClock+=Delta;
    const auto Relief=Aegis::ReadRelief(S->CompletedObjectives);
    SentryLock=false;
    if (T.Mission==5 && T.Has("Issue") && !T.Has("Hit"))
    {
        const FVector Gun=Base+Deck(Aegis::Military)+FVector(839,-880,176);
        const FVector Chest=Here+FVector(0,0,20);
        const bool Seen=FVector::Dist(Gun,Chest)<2150 && Here.X<Gun.X &&
            !GetWorld()->LineTraceTestByChannel(Gun,Chest,ECC_Visibility,FCollisionQueryParams(NAME_None,false,Ward));
        SentryDelay=Seen ? SentryDelay-Delta : 1.6f;
        SentryLock=Seen;
        if (SentryDelay<=0)
        {
            RaidTracer(GetWorld(),Gun,Chest);
            Ward->Wound(12);
            SentryDelay=1.6f;
        }
    }
    for (int j=0;j<Watch.Num();++j)
    {
        auto* Guard=Watch[j].Get();
        const auto D=Aegis::District(j);
        if (FVector::DistSquared(Here,Base+Deck(D))<1650.*1650.)
            S->DiscoveredLocations.AddUnique(FName(UTF8_TO_TCHAR(Aegis::Zones[j].Name)));
        if (Guard->IsHidden()) continue;
        if (FVector::DistSquared(Here,Guard->GetActorLocation())>2600.*2600.)
        {
            Guard->Senses={};
            continue;
        }
        Guard->AdvanceBlade(Delta,Ward,Gunshot);
        const FVector Gap=Guard->GetActorLocation()-Base-Deck(D);
        if (FMath::Abs(Gap.X)>1520 || FMath::Abs(Gap.Y)>1520)
            Guard->SetActorLocation(Base+Deck(D)+Gap.GetClampedToMaxSize2D(1450));
    }
    const FVector Low=Here-Base-Deck(Aegis::Lower);
    if (!Flood->IsHidden() && Low.SizeSquared()<2800.*2800.)
    {
        const float Pulse=.5f+.5f*FMath::Sin(CityClock*4);
        Flood->SetActorLocation(Base+Deck(Aegis::Lower)+FVector(0,0,22+Pulse*12));
        for (auto& Lamp:GalleryLights) Lamp->GetLightComponent()->SetIntensity(1400+3900*Pulse);
    }
    HazardTime-=Delta;
    if (HazardTime<=0 && Aegis::Surge(T,Relief.Dry,Low.X,Low.Y,Low.Z))
    {
        Ward->Wound(7,Care::Trauma::Impact);
        HazardTime=1;
        Notify(TEXT("Flood surge    /    Use the yellow crossing or seal intake A"));
    }
    if (T.Mission==11 && !Relief.BackupLights())
        for (auto& Lamp:ShelterLamps) Lamp->GetLightComponent()->SetIntensity(550+390*FMath::Sin(6*CityClock));
    if (Gunshot) { PanicUntil=CityClock+5; NoisePoint=Here; }
    CityDelay-=Delta;
    if (CityDelay>0) return;
    CityDelay=.1f;
    for (auto& Pair:Witnesses)
    {
        auto* Person=Pair.Value.Get();
        if (Person->IsHidden()) continue;
        const FVector Gap=Here-Person->GetActorLocation();
        if (Gap.Size()<560) Person->SetActorRotation(Gap.GetSafeNormal2D().Rotation());
    }
    if (!bWaiting && (TrailMarks.IsEmpty() || FVector::Dist(TrailMarks.Last(),Here)>100))
    {
        TrailMarks.Add(Here);
        if (TrailMarks.Num()>18) TrailMarks.RemoveAt(0);
    }
    const FVector Home=Base+Deck(Aegis::Residential);
    bool Arrived[]={true,true};
    for (int i=0;i<Locals.Num();++i)
    {
        auto* Person=Locals[i].Get();
        if (Person->IsHidden() || (i<=2 && T.Has("ClosePort"))) continue;
        const bool Clinic=i<7;
        if (i>=3 && i<=10 && T.Has(Clinic ? "Clinic" : "Homes")) continue;
        const bool Leaving=i>=3 && i<=10 && S->CompletedObjectives.Contains(Clinic ? FName("Evac.Clinic") : FName("Evac.Homes"));
        const FVector At=Person->GetActorLocation();
        const bool Fear=(T.Mission==11 && i>=3 && i<=10 && Relief.Exposed(Clinic)) || (CityClock<PanicUntil && FVector::DistSquared(At,NoisePoint)<1800.*1800.) ||
            (T.World.Alarm && T.World.Coordinated() && (i>10 || i%2==0));
        FVector Goal;
        float Speed=Fear ? 295.f : 116.f;
        if (i==0 && !T.Has("Cross")) Goal=Base+Deck(Aegis::Military)+FVector(-1390,820,90);
        else if (i==0)
        {
            Goal=bWaiting ? Rally : TrailMarks.Num()>2 ? TrailMarks[TrailMarks.Num()-3] : Here;
            Speed=Fear ? 300 : 480;
            if (!bWaiting && UnderAim) Goal=At;
            if (!bWaiting && FVector::DistSquared(At,Here)>2300.*2300.) Goal=Here;
        }
        else if (i==1) Goal=Home+FVector(-1190,740+45*FMath::Sin(CityClock),90);
        else if (i==2 && T.Mission>=11) Goal=Home+FVector(-560,1250,90);
        else if (i==2) Goal=Base+Deck(Aegis::Industry)+FVector(-1050,850+82*FMath::Sin(CityClock),90);
        else if (i<=10)
        {
            const FVector Local=At-Home;
            const double Lane=Aegis::Gallery(i);
            if (Leaving)
            {
                // The outer galleries lead around the apartment walls to the shelter.
                const bool Guide=Relief.HasGuide(Clinic);
                Speed=Guide ? 320 : Relief.Exposed(Clinic) ? 158 : 213;
                if (Relief.Exposed(Clinic) && FVector::Dist2D(At,Here)>1250 && !At.Equals(Base))
                    S->CompletedObjectives.AddUnique(Clinic ? FName("Rescue.ClinicDelay") : FName("Rescue.HomesDelay"));
                const auto Route=Aegis::Escort(i,Local.X,Local.Y,FVector::Dist2D(At,Here),Guide);
                Goal=Home+FVector(Route.X,Route.Y,90);
                if (At.Equals(Base)) Goal=Home+FVector(Lane,0,90);
                if (!Route.AtShelter) Arrived[Clinic ? 0 : 1]=false;
            }
            else Goal=Home+FVector(Lane,Fear ? -1180. : 390*FMath::Sin(CityClock*.33+i),90);
        }
        else Goal=Base+Deck(i<15 ? Aegis::Industry : Aegis::Hub)+
            FVector(Fear ? -1250. : 1140*FMath::Sin(.32*CityClock+i),-190.+i%4*112,90);
        const double Gap=FVector::Dist(At,Goal);
        if ((!bWaiting && i==0 && Gap>2300) || At.Equals(Base)) Person->SetActorLocation(Goal);
        else if (Gap>18)
        {
            const FVector Motion=(Goal-At).GetSafeNormal()*FMath::Min(Gap,double(Speed)*.1);
            Person->SetActorLocation(At+Motion);
            Person->SetActorRotation(FRotator(0,Motion.Rotation().Yaw,0));
        }
        if (FVector::DistSquared(Here,Goal)<3500.*3500.) Person->Pose(.1f,Gap>18 ? Speed : 0,false);
    }
    if (T.Mission==11)
    {
        if (Arrived[0] && S->CompletedObjectives.Contains("Evac.Clinic") && !T.Has("Clinic")) EnterCityEvent("Clinic");
        if (Arrived[1] && S->CompletedObjectives.Contains("Evac.Homes") && !T.Has("Homes")) EnterCityEvent("Homes");
    }
}
