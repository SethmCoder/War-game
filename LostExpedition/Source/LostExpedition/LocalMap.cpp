#include "SeaLayout.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "ExpeditionHUD.h"
#include "Engine/World.h"
#include "ExpeditionGameMode.h"
#include "ExpeditionGameInstance.h"
#include "ComplexRules.h"
#include "ExpeditionPickup.h"
#include "LocalAtlas.h"
#include "CityPlan.h"
#include "KestrelRules.h"

namespace
{
    Atlas::Region CurrentArea(const AExpeditionGameMode* Raid)
    {
        return Raid->AtFort ? Atlas::Fort : Raid->RaidOver ? Atlas::Landing : Atlas::Archive;
    }
}

void AExpeditionGameMode::Survey(float Delta,FVector Position)
{
    SurveyDelay-=Delta;
    if (SurveyDelay>0) return;
    SurveyDelay=.25f;
    const auto Area=CurrentArea(this);
    auto* State=GetGameInstance<UExpeditionGameInstance>();
    auto& Known=State->DiscoveredLocations;
    if(State->CompletedObjectives.Contains("NE.Preparing") || State->CompletedObjectives.Contains("NE.Search"))
    {
        const FVector OfficePos=Position-Landing-FVector(15000,0,0);
        const int Room=Atlas::OfficeRoom(OfficePos.X,OfficePos.Y);
        if(Room>=0) Known.AddUnique(FName(*FString::Printf(TEXT("Office.%d"),Room)));
        return;
    }
    auto* Observer=GetWorld()->GetFirstPlayerController();
    const FCollisionQueryParams Sight(NAME_None,false,Observer?Observer->GetPawn():nullptr);
    const FVector Local=Position-RegionOrigin();
    const int Cell=Atlas::Cell(Area,FMath::FloorToInt(Local.X),FMath::FloorToInt(Local.Y));
    if (Atlas::OnSheet(Cell,Area,PortOpen)) State->Explored.AddUnique(Cell);
    // A raised viewpoint surveys visible ground only, never hidden caches.
    if(Local.Z>265 && Local.Z<1200 && Area==Atlas::Fort)
    {
        for(int dx=-2;dx<=2;++dx)for(int dy=-2;dy<=2;++dy)
        {
            const int X=FMath::FloorToInt(Local.X)+dx*Atlas::Tile,Y=FMath::FloorToInt(Local.Y)+dy*Atlas::Tile;
            const int TileId=Atlas::Cell(Area,X,Y);
            if(Atlas::OnSheet(TileId,Area,PortOpen) && !State->Explored.Contains(TileId) &&
                !GetWorld()->LineTraceTestByChannel(Position,RegionOrigin()+FVector(X,Y,40),ECC_Visibility,Sight))
                State->Explored.AddUnique(TileId);
        }
    }
    for (const auto& P : Atlas::Points)
    {
        if (P.Area!=Area || (P.X>6350 && !PortOpen)) continue;
        const double Radius=P.Kind==Atlas::Optional ? 335 : 535;
        if (FVector::DistSquared2D(Local,FVector(P.X,P.Y,0))<=Radius*Radius &&
            !GetWorld()->LineTraceTestByChannel(Position+FVector(0,0,55),RegionOrigin()+FVector(P.X,P.Y,155),ECC_Visibility,
                Sight))
            Known.AddUnique(FName(UTF8_TO_TCHAR(P.DiscoveryKey())));
    }
}

void AExpeditionHUD::DrawLocalMap(AExpeditionGameMode* Raid,FVector Here,FVector Goal,float S,float OX,float OY)
{
    const auto* State=GetWorld()->GetGameInstance<UExpeditionGameInstance>();
    const auto& Taken=State->CollectedPickups;
    (void)Goal;
    const bool Fix=Raid->HasSignal(Here);
    const auto* Flag=State->Records.Marks.Find(Raid->MapSheet());
    const auto Area=CurrentArea(Raid);
    const auto View=Atlas::Project(Area,Raid->PortOpen);
    const auto Base=Raid->RegionOrigin();
    const FLinearColor Paper(.92,.95,.94), Green(.39,.83,.61), Blue(.49,.74,.94), Grey(.62,.67,.69);
    auto Label=[&](FString Text,float X,float Y,FLinearColor Tint,float Size=1.08f)
    {
        DrawText(Text,Tint,OX+X*S,OY+Y*S,nullptr,Size*S);
    };
    auto Shape=[&](float X,float Y,float DX,float DY,FLinearColor Tint)
    {
        DrawRect(Tint,OX+(View.X(X)-DX*.5f)*S,OY+(View.Y(Y)-DY*.5f)*S,DX*S,DY*S);
    };
    auto Route=[&](float A,float B,float C,float D)
    {
        DrawLine(OX+View.X(A)*S,OY+View.Y(B)*S,OX+View.X(C)*S,OY+View.Y(D)*S,FLinearColor(.34,.42,.38),3*S);
    };
    Label(Raid->Objective(),100,111,Paper,1.22f);
    DrawRect(FLinearColor(.045,.092,.086),OX+98*S,OY+146*S,1084*S,429*S);
    if (State->CompletedObjectives.Contains("NE.Preparing") || State->CompletedObjectives.Contains("NE.Search"))
    {
        const TCHAR* Names[]={TEXT("Operations"),TEXT("Personnel"),TEXT("Signals"),TEXT("Equipment"),
            TEXT("Records"),TEXT("Medical"),TEXT("Planning"),TEXT("Quarters")};
        for (int i=0;i<8;++i)
        {
            const bool Seen=State->DiscoveredLocations.Contains(FName(*FString::Printf(TEXT("Office.%d"),i)));
            if(!Atlas::Reveal(Seen,State->CompletedObjectives.Contains("NE.Map"),false)) continue;
            const float X=160+(i%4)*240,Y=i<4 ? 176 : 412;
            DrawRect(FLinearColor(.12,.22,.20),OX+X*S,OY+Y*S,232*S,130*S);
            Label(Names[i],X+20,Y+12,Paper);
        }
        const FVector Local=Here-Raid->Landing-FVector(15000,0,0);
        if(Fix)Label(TEXT("WARD"),625+Local.X*.24,352+Local.Y*.15,Green);
        return;
    }
    const auto Passage=Raid->Passage();
    if(!Raid->JointSites.IsEmpty())
    {
        const auto P=Narrows::Read(State->CompletedObjectives);
        const FVector Origin=Raid->SeaOrigin();
        auto Point=[&](FVector D){
            return P.Has(3)?FVector2D(235+D.Y*.055,363-(D.X-400000)*.016):
                FVector2D(777+D.Y*.08,365-D.X*.027);
        };
        for(int i=0;i<16;++i)
        {
            const FVector D=Raid->JointSites[i]->GetActorLocation()-Origin;
            if((D.X>200000)!=P.Has(3) || !P.Has(i)) continue;
            const auto Q=Point(D);
            Label(TEXT("+"),Q.X,Q.Y,Blue);
        }
        const auto Q=Point(Here-Origin);
        Label(TEXT("WARD"),Q.X,Q.Y+14,Green);
        Label(P.Has(3)?TEXT("NORTH NARROWS    /    Quay and tidal exchange"):TEXT("JOINT STAGING    /    West strip"),115,158,Grey);
        return;
    }
    if (Passage.Zone==SeaRoute::Desert)
    {
        const auto P=DryLake::Read(State->CompletedObjectives);
        const FVector Origin=Raid->SeaOrigin();
        const double Center=P.East()?410000:0;
        auto Point=[&](FVector D){return FVector2D(630+(D.Y- (P.East()?0:-3200))*.058,355-(D.X-Center)*.027);};
        const auto Runway=Point(FVector(Center,0,0));
        DrawRect(FLinearColor(.18,.24,.23),OX+(Runway.X-127)*S,OY+150*S,254*S,420*S);
        Label(P.East()?TEXT("EAST STRIP"):TEXT("STATION    /    RWY"),Runway.X-80,155,Grey);
        for (int i=0;i<DryLake::Count;++i)
        {
            if (!State->DiscoveredLocations.Contains(FName(UTF8_TO_TCHAR(DryLake::Stops[i].Key)))) continue;
            const auto Q=Point(Raid->DesertSites[i]->GetActorLocation()-Origin);
            if(Q.Y>150 && Q.Y<565) Label(TEXT("+"),Q.X,Q.Y,Blue);
        }
        const auto Pos=Point(Here-Origin);
        Label(TEXT("WARD"),Pos.X,Pos.Y,Green);

        Label(TEXT("North up    /    + surveyed post"),120,530,Grey);
        return;
    }
    if (Passage.Zone==SeaRoute::Complex)
    {
        for (int i=0;i<18;++i)
        {
            const FString RoomName=UTF8_TO_TCHAR(Underworks::Rooms[i]);
            if (!State->DiscoveredLocations.Contains(FName(*(TEXT("HC / ")+RoomName)))) continue;
            const float X=100+(i%6)*180,Y=150+(2-i/6)*140;
            DrawRect(FLinearColor(.11,.22,.20),OX+X*S,OY+Y*S,176*S,136*S);
            Label(RoomName,X+10,Y+10,Paper);
        }

        Label(TEXT("GPS unavailable    /    Surveyed rooms only"),100,592,Grey);
        return;
    }
    if (Passage.Linked)
    {
        const FVector Origin=Raid->SeaOrigin();
        auto PX=[](double X){return float(154+X*.048);};
        auto PY=[](double Y){return float(360+Y*.032);};
        auto Known=[&](int Id){return (Id==0 && State->HasCampaignEvent(TEXT("Dock"))) || State->DiscoveredLocations.Contains(FName(UTF8_TO_TCHAR(Aegis::Zones[Id].Name)));};
        for (const auto& Link:Aegis::Bridges)
        {
            if (!Known(Link.A) || !Known(Link.B)) continue;
            const auto& A=Aegis::Zones[Link.A];
            const auto& B=Aegis::Zones[Link.B];
            DrawLine(OX+S*PX(A.X),OY+S*PY(A.Y),OX+S*PX(B.X),OY+S*PY(B.Y),Grey,2*S);
        }
        for (int i=0;i<Aegis::DistrictCount;++i)
        {
            if (!Known(i)) continue;
            const auto& Z=Aegis::Zones[i];
            const bool Live=State->CityTrail().World.Running(Aegis::District(i));
            const float X=PX(Z.X),Y=PY(Z.Y);
            DrawRect(Live ? Green : Grey,OX+(X-35)*S,OY+(Y-13)*S,70*S,26*S);
            Label(UTF8_TO_TCHAR(Z.Name),X-59,Y-37,Paper);
            Label(State->DistrictCondition(FName(UTF8_TO_TCHAR(Aegis::DistrictIds[i]))),X-37,Y+15,Blue,.88);
        }
        const auto D=Here-Origin;
        if (Flag)
        {
            const FVector Mark=*Flag-Origin;
            Label(TEXT("X"),PX(Mark.X)-5,PY(Mark.Y)-9,Blue);
        }
        if (Fix) DrawRect(Paper,OX+(PX(D.X)-5)*S,OY+(PY(D.Y)-5)*S,10*S,10*S);
        Label(TEXT("Vessel"),119,387,Green);
        Label(TEXT("Ward     /     White square       Green     /     Active       Grey     /     Offline"),123,591,Paper);
        return;
    }
    if (Passage.Zone!=SeaRoute::Port)
    {
        const FVector Start=Raid->SeaOrigin();
        const bool Expanded=SeaRoute::HasAnnex(Passage.Zone);
        const float Mid=Expanded ? 459.f : 360.f;
        const float ScaleY=Expanded ? .049f : .106f;
        auto Pin=[&](FVector Position,FLinearColor Tint,const FString& Title)
        {
            const float X=255+float(Position.X)*.141f,Y=Mid+float(Position.Y)*ScaleY;
            DrawRect(Tint,OX+(X-6)*S,OY+(Y-6)*S,12*S,12*S);
            Label(Title,FMath::Min(X+13,1015.f),Y-24,Tint);
        };
        auto Strip=[&](float X,float Y,float DX,float DY,FLinearColor Tint)
        {
            DrawRect(Tint,OX+X*S,OY+Y*S,DX*S,DY*S);
        };
        Strip(142,Mid-490*ScaleY,226,980*ScaleY,FLinearColor(.12,.25,.26));
        Strip(368,Mid-180*ScaleY,99,360*ScaleY,Grey);
        Strip(467,Mid-1900*ScaleY,620,3800*ScaleY,FLinearColor(.105,.164,.174));
        const bool Surveyed=(Passage.Zone==SeaRoute::Glass && Passage.Research) ||
            (Passage.Zone==SeaRoute::Graycap && Passage.Flight) ||
            (Passage.Zone==SeaRoute::Blackwater && Passage.Naval);
        if (Expanded && Surveyed)
        {
            // Derive walls and cover from the same footprint as gameplay collision.
            Strip(467,Mid-6160*ScaleY,620,4260*ScaleY,FLinearColor(.15,.22,.23));
            SeaRoute::Layout(Passage.Zone,[&](SeaRoute::Vec P,SeaRoute::Vec Size,SeaRoute::Finish,bool Solid=true)
            {
                if (!Solid || P.Z-Size.Z*.5>190 || P.Z+Size.Z*.5<45 || P.X<1500 || P.X>=5900) return;
                Strip(255+float(P.X-Size.X*.5)*.141f,Mid+float(P.Y-Size.Y*.5)*ScaleY,
                    float(Size.X)*.141f,float(Size.Y)*ScaleY,FLinearColor(.29,.37,.38));
            });
            Label(TEXT("Field survey    /    Unverified sites omitted"),655,592,Blue);
        }
        for (int i=0;i<SeaRoute::Count;++i)
        {
            const auto& Site=SeaRoute::Sites[i];
            if (Site.Zone!=Passage.Zone || i==Passage.Next()) continue;
            if ((i==SeaRoute::Board && (Passage.Freight || Passage.Terminal)) || (i==SeaRoute::Samples && Passage.Research) ||
                (i==SeaRoute::Plan && Passage.Flight) || (i==SeaRoute::Command && Passage.Released) ||
                (i==SeaRoute::Clinic && Passage.Treated) || (i==SeaRoute::Diversion && Passage.Diverted) ||
                (i==SeaRoute::Recall && Passage.Recalled) || (i==SeaRoute::Orders && Passage.Naval) || (i==SeaRoute::Manifest && Passage.Freight) ||
                (i==SeaRoute::Berth && Passage.Terminal))
                Pin(FVector(Site.X,Site.Y,0),Green,UTF8_TO_TCHAR(Site.Label));
        }
        if (Flag) Pin(*Flag-Start,Blue,TEXT("Flag"));
        if (Fix) Pin(Here-Start,Paper,TEXT(""));
        Label(TEXT("Ward"),106,592,Paper);

        Label(TEXT("Known site"),324,592,Green);
        if (Passage.Zone==SeaRoute::AegisDock)
            Label(Passage.Linked ? TEXT("K-47 confirmed    /    Central Hub") :
                Passage.Moored ? TEXT("Cargo quay    /    Access open") : TEXT("Cargo quay    /    Locked"),655,592,Blue);
        return;
    }
    Label(TEXT("Dark terrain    /    Unknown"),850,592,Grey);
    const FLinearColor Explored(.10,.195,.16);
    for (const int32 Id : State->Explored)
    {
        if (!Atlas::OnSheet(Id,Area,Raid->PortOpen)) continue;
        const int X=Id%Atlas::Columns*Atlas::Tile-1600+Atlas::Tile/2;
        const int Y=Id%Atlas::AreaSize/Atlas::Columns*Atlas::Tile-2400+Atlas::Tile/2;
        Shape(X,Y,Atlas::Tile*View.Scale-1,Atlas::Tile*View.Scale-1,Explored);
    }
    const auto Block=FLinearColor(.14,.24,.22,.72);
    if (Area==Atlas::Fort)
    {
        if (Taken.Contains("FA.Plan")) for (int Side : {-1,1}) Shape(500,Side*710,2500*View.Scale,1090*View.Scale,Block);
        if (Taken.Contains("FA.Relay")) Route(0,0,5400,0);
        if (Raid->PortOpen)
        {
            if(Taken.Contains("PK.Imani")) Route(5400,0,7960,0);
            if (Taken.Contains("PK.Courier") && Taken.Contains("PK.Cargo"))
            {
                Route(7960,0,11200,0);
                Route(8890,0,8890,-1130);
                Route(10340,0,10340,1820);
            }
            if (Taken.Contains("PK.Safe"))
            {
                Route(11200,0,11800,-500);
                Route(11800,-500,13440,-500);
            }
        }
    }
    else if (Area==Atlas::Archive && (Taken.Contains("BT.Pass") || State->CompletedObjectives.Contains("BT.MapFile")))
    {
        Shape(4200,0,1700*View.Scale,1640*View.Scale,Block);
        Route(0,0,4420,0);
    }


    for (const auto& P : Atlas::Points)
    {
        if (P.Area!=Area || (P.X>6350 && !Raid->PortOpen)) continue;
        const FName Name(UTF8_TO_TCHAR(P.Name));
        const bool Known=State->DiscoveredLocations.Contains(FName(UTF8_TO_TCHAR(P.DiscoveryKey())));
        const bool Intel=*P.Intel && Taken.Contains(FName(UTF8_TO_TCHAR(P.Intel)));
        const bool Collected=*P.Collected && Taken.Contains(FName(UTF8_TO_TCHAR(P.Collected)));
        if (!Atlas::Visible(Known,Intel,Collected,P.Kind==Atlas::Optional)) continue;
        const auto Tint=P.Kind==Atlas::Military ? Blue : P.Kind==Atlas::Settlement ? Green : Grey;
        Shape(P.X,P.Y,12,12,Tint);
        const bool Visited=Collected || (Known && P.Kind!=Atlas::Settlement);
        if (!Visited) Shape(P.X,P.Y,7,7,Block);
        const FString Caption=P.Kind==Atlas::Optional ? TEXT("+ ")+Name.ToString() : Name.ToString();
        Label(Caption,FMath::Clamp(View.X(P.X)-30.f,106.f,1030.f),View.Y(P.Y)+P.LabelOffset,Tint);
    }
    if (Flag) Shape(Flag->X-Base.X,Flag->Y-Base.Y,14,14,Blue);
    if (Fix) Shape(Here.X-Base.X,Here.Y-Base.Y,9,9,Paper);
    Label(TEXT("Ward"),106,592,Paper);

    Label(TEXT("Military"),307,592,Blue);
    Label(TEXT("Town"),430,592,Green);
    Label(TEXT("Site     + Optional      Filled = visited      Hollow = intel"),530,592,Grey);
    Label(TEXT("Green terrain    Explored"),911,644,Green,1.f);
    if (Area==Atlas::Fort && !Raid->PortOpen && Taken.Contains("FA.Radio"))
        Label(TEXT("Radio contact    /    Port Kestrel to the east"),382,644,Green);
}
