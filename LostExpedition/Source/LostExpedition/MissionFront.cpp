#include "MissionFront.h"
#include "ArchiveGuard.h"
#include "CitySite.h"
#include "CityPlan.h"
#include "ComplexRules.h"
#include "DesertRules.h"
#include "ExpeditionCharacter.h"
#include "ExpeditionGameInstance.h"
#include "ExpeditionGameMode.h"
#include "ExpeditionPickup.h"
#include "JointRules.h"
#include "SeaStation.h"
#include "SectorRules.h"
#include "Engine/World.h"

namespace
{
    int SectorFor(UExpeditionGameInstance& State,AActor* Target)
    {
        if(auto* Site=Cast<ACitySite>(Target))
        {
            if(Site->Index<0 || Site->Index>=Aegis::SiteCount)return 0;
            const auto Type=Aegis::Sites[Site->Index].Type;
            if(Type==Aegis::Witness || Type==Aegis::Pump || Type==Aegis::Range)return 0;
            if(std::string_view(Aegis::Sites[Site->Index].Event)=="City.LabKit" || Type==Aegis::Optional)return 0;
        }
        const auto& Done=State.CompletedObjectives;
        const int Part=State.CampaignPart();
        if(Part==2 && (Cast<ACitySite>(Target) || Cast<ASeaStation>(Target)))
        {
            const int Chapter=State.CityTrail().Mission;
            return Chapter>=1 && Chapter<=12 ? 200+Chapter : 0;
        }
        if(Part==1)
        {
            if(auto* Stop=Cast<ASeaStation>(Target))
            {
                switch(Stop->Station)
                {
                    case SeaRoute::Samples:return 107;
                    case SeaRoute::Plan:return 108;
                    case SeaRoute::Orders:return 109;
                    case SeaRoute::Command:return 110;
                    default:return 0;
                }
            }
        }
        auto* Pickup=Cast<AExpeditionPickup>(Target);
        if(!Pickup)return 0;
        const FString Key=Pickup->PersistentId.ToString();
        if(Part==1)
        {
            static const TCHAR* const Sites[]={TEXT("NE.Report"),TEXT("FA.Relay"),TEXT("NE.Canopy"),
                TEXT("NE.Leave"),TEXT("PK.Rook"),TEXT("PK.Report")};
            if(Key=="PK.Safe")return 111;
            if(Key=="FA.Radio")return 112;
            for(int i=0;i<6;++i)if(Key==Sites[i])return 101+i;
        }
        // Optional intel and maintenance remain available during an investigation.
        if(Key.StartsWith(TEXT("DB.Note")) || Key=="JO.13" || Key=="JO.14" || Key=="JO.15")return 0;
        if(Part==3 && Underworks::Find(TCHAR_TO_UTF8(*Key))>=Underworks::Photograph)return 0;
        if(Part==3 && Key.StartsWith(TEXT("HC.")))
        {
            const int Index=Underworks::Read(Done).Chapter();
            if(Index<10)return 301+Index;
        }
        if(Part==4 && Key.StartsWith(TEXT("DB.")))
        {
            const int Index=DryLake::Read(Done).Stage();
            if(Index<12)return 401+Index;
        }
        if(Part==5 && Key.StartsWith(TEXT("JO.")))
        {
            const auto Progress=Narrows::Read(Done);
            if(!Progress.Has(11))return 501+(Progress.Next()==15 ? 3 : Progress.Next());
        }
        return 0;
    }
    FName SectorKey(int Mission,int Stage,int Slot=-1)
    {
        return FName(*FString::Printf(TEXT("Front.%d.%d.%d"),Mission,Stage,Slot));
    }
    int Look(const AExpeditionCharacter& Player)
    {
        return ExpeditionSector::Wrap(FMath::RoundToInt(Player.GetControlRotation().Yaw/45.f));
    }
}

void FMissionFront::Reset()
{
    for(auto& Ref:Patrol)
    {
        if(Ref.IsValid())Ref->Destroy();
        Ref.Reset();
    }
    Title.Reset();
    Hint.Reset();
    Mission=Stage=Cursor=0;
    Marked=false;
    Hold=0;
    Locked=Solved=false;
    Wait=0;
}

bool FMissionFront::Intercept(AExpeditionGameMode& Game,AExpeditionCharacter& Player,AActor* Target)
{
    auto& State=*Player.GetGameInstance<UExpeditionGameInstance>();
    if(Game.InAircraft || Game.DrivingAid || State.Records.Helming)return false;
    // Collected independent reports can settle a case before its principal site is visited.
    if(auto* Item=Cast<AExpeditionPickup>(Target))
    {
        const FString Name=Item->PersistentId.ToString();
        int Survey=0;
        const int Dry=DryLake::Find(TCHAR_TO_UTF8(*Name));
        const int Deep=Underworks::Find(TCHAR_TO_UTF8(*Name));
        if(Dry>=DryLake::Optional && State.CampaignPart()==4)Survey=401+Dry-DryLake::Optional;
        if(Deep>=Underworks::Photograph && State.CampaignPart()==3)
            for(int i=0;i<10;++i)if(Underworks::Missions[i].Optional==Deep)Survey=301+i;
        if(Name=="JO.13" || Name=="JO.14")Survey=508;
        if(Name=="PK.Cargo")Survey=111;
        if(Name=="PK.Ledger")Survey=106;
        if(Name=="PK.Courier")Survey=105;
        if(Name=="FA.Fuse")Survey=112;
        if(Survey && !FExpeditionDesk::Solved(State.CompletedObjectives,Survey) && !State.CompletedObjectives.Contains(FExpeditionDesk::Token(Survey,6)))
        {
            Game.Inquiry.Open(Player,Survey,true,Target);
            return true;
        }
    }
    const int Id=SectorFor(State,Target);
    if(!Id)return false;
    if(Mission)
    {
        if(Mission==Id && Player.bIsCrouched)
        {
            Reset();
            State.CompletedObjectives.Remove(FExpeditionDesk::Token(Id,4));
            Game.Inquiry.Open(Player,Id,false,Target);
            return true;
        }
        else return true;
    }
    if(FExpeditionDesk::Solved(State.CompletedObjectives,Id))return false;
    int Index=0;
    while(Index<ExpeditionSector::Challenges && State.CompletedObjectives.Contains(SectorKey(Id,Index)))++Index;
    if(Index==ExpeditionSector::Challenges)return false;
    if(!State.CompletedObjectives.Contains(FExpeditionDesk::Token(Id,4)) && Index==0)
    {
        const auto* Item=Cast<AExpeditionPickup>(Target);
        const bool Other=Item && (Item->PersistentId=="HC.Bypass" || Item->PersistentId=="HC.Drain" || Item->PersistentId=="JO.12");
        // A previous verified file from this operation gives the team a basis
        // for a follow-up interview at the live site, even after a reload.
        const bool FollowUp=Player.bIsCrouched &&
            State.CompletedObjectives.Contains(FExpeditionDesk::Token(Id,5)) &&
            (State.CompletedObjectives.Contains(FExpeditionDesk::Token(Id,6)) ||
             (Id%100>1 && FExpeditionDesk::Solved(State.CompletedObjectives,Id-1)));
        if(Other || FollowUp)
        {
            Game.Inquiry.Open(Player,Id,true,Target);
            return true;
        }
        Game.Inquiry.Open(Player,Id,false,Target);
        return true;
    }
    Mission=Id;
    Stage=Index;
    Wait=2;
    Game.Notify(TEXT("Incoming patrols. Secure the sector, then retry the objective."));
    return true;
}

bool FMissionFront::Decode(AExpeditionCharacter& Player)
{
    if(!Locked)return false;
    Solved=Look(Player)==ExpeditionSector::Answer(Mission,Stage);
    if(!Solved)Player.GetWorld()->GetAuthGameMode<AExpeditionGameMode>()->Notify(TEXT("Signal rejected. Each step is 45 degrees."));
    return true;
}

void FMissionFront::Tick(AExpeditionGameMode& Game,AExpeditionCharacter& Player,float Delta)
{
    using namespace ExpeditionSector;
    if(!Mission)return;
    auto& State=*Player.GetGameInstance<UExpeditionGameInstance>();
    if(State.CampaignPart()!=Mission/100 || Game.InAircraft || Game.DrivingAid || State.Records.Helming || Player.Health<=0)
    {
        Reset();
        return;
    }
    auto& Done=State.CompletedObjectives;
    const Pattern Setup=Plan(Mission,Stage);
    int Next=-1,Down=0,Live=0;
    for(int i=0;i<PatrolSize;++i)
    {
        auto* Enemy=Patrol[i].Get();
        if(Enemy && Enemy->Brain.State==RaidCombat::Mode::Down)
        {
            Enemy->Destroy();
            Enemy=nullptr;
            Patrol[i].Reset();
        }
        if(Enemy)
        {
            // Redeploy detached patrol members using the same slot. Never count a retreat as a kill.
            const FVector Pos=Enemy->GetActorLocation();
            FCollisionQueryParams Sight(NAME_None,false,Enemy);
            Sight.AddIgnoredActor(&Player);
            if(FVector::DistSquared(Pos,Player.GetActorLocation())>2500.*2500. ||
                Game.GetWorld()->LineTraceTestByChannel(Pos,Player.GetActorLocation(),ECC_Visibility,Sight))
                Lost[i]+=Delta;
            else Lost[i]=0;
            if(Lost[i]>12)
            {
                Lost[i]=0;
                Enemy->Destroy();
                Patrol[i].Reset();
                continue;
            }
            ++Live;
            if(Setup.RifleEvery && (i+1)%Setup.RifleEvery==0)Enemy->Advance(Delta,&Player,Game.Gunshot,false);
            else Enemy->AdvanceBlade(Delta,&Player,true);
        }
        else if(Done.Contains(SectorKey(Mission,Stage,i)))++Down;
        else if(Next<0)Next=i;
    }
    Title=FString::Printf(TEXT("%02d / 10    %s     |     %d / 100"),Stage+1,UTF8_TO_TCHAR(Setup.Name),Stage*10+Down);
    if(Down==PatrolSize)
    {
        if(!Marked){Rally=Player.GetActorLocation();Marked=true;}
        const double Distance=FVector::Dist2D(Rally,Player.GetActorLocation());
        if(Stage==2 && Distance<700)
        {
            Hint=FString::Printf(TEXT("Break contact    /    Move %.1f m from the last engagement"),(700.-Distance)/100.);
            return;
        }
        if(Stage==5 || Stage==8)
        {
            if(Stage==8 && Distance>300){Rally=Player.GetActorLocation();Hold=0;}
            const bool Still=Player.GetVelocity().Size()<10;
            const bool Ready=Stage==5 ? Player.bIsCrouched && Still : Still && Distance<300;
            Hold=Ready ? Hold+Delta : 0;
            if(Hold<4)
            {
                Hint=FString::Printf(TEXT("%s    /    %.1f s"),Stage==5 ? TEXT("Concealment   Crouch and stay still") :
                    Distance<300 ? TEXT("Upload   Hold position") : TEXT("Reacquiring uplink"),4.-Hold);
                return;
            }
        }
        if(!Clear(Down,Stage,Solved?0:1))
        {
            Locked=true;
            static const TCHAR* const Compass[]={TEXT("N"),TEXT("NE"),TEXT("E"),TEXT("SE"),TEXT("S"),TEXT("SW"),TEXT("W"),TEXT("NW")};
            Hint=FString::Printf(TEXT("Signal %s  %+d steps clockwise    |    Facing %s    E transmit"),
                Compass[Bearing(Mission,Stage)],Shift(Mission,Stage),Compass[Look(Player)]);
            return;
        }
        for(int i=0;i<PatrolSize;++i)Done.Remove(SectorKey(Mission,Stage,i));
        Done.AddUnique(SectorKey(Mission,Stage));
        Player.RestoreHealth(20);
        if(Player.EquippedWeapon=="Carbine")Player.Gun.Spare=FMath::Max(24,Player.Gun.Spare);
        ++Stage;
        Marked=false;
        Hold=0;
        Locked=Solved=false;
        Wait=5;
        if(Stage==Challenges)
        {
            Reset();
            Game.Notify(TEXT("Sector secured. Return to the objective."));
        }
        Game.Checkpoint();
        return;
    }
    Wait-=Delta;
    Hint=Live ? TEXT("Crouch + interact at the original site to disengage") : TEXT("Regroup    /    Move to clear ground");
    if(Next<0 || Live>=Setup.Limit || Wait>0)return;
    Wait=.6f;
    const FVector Here=Player.GetActorLocation();
    FCollisionQueryParams Query(NAME_None,false,&Player);
    for(int n=0;n<12;++n)
    {
        const float Angle=Player.GetControlRotation().Yaw+(Setup.Spread==180 ? 180 : 0)+(Next%2?1:-1)*(Setup.Spread==180 ? 50 : Setup.Spread)*.5f+n*30.f;
        const FVector Point=Here+FRotator(0,Angle,0).Vector()*(900-((Cursor+n)%3)*200);
        FHitResult Hit;
        auto* World=Game.GetWorld();
        if(!World->LineTraceSingleByChannel(Hit,Point+FVector(0,0,60),Point-FVector(0,0,190),ECC_Visibility,Query)
            || Hit.ImpactNormal.Z<.75f || FMath::Abs(Hit.ImpactPoint.Z+90-Here.Z)>65)continue;
        const FVector Start=Hit.ImpactPoint+FVector(0,0,90);
        if(World->LineTraceTestByChannel(Here,Start,ECC_Visibility,Query) ||
            World->OverlapBlockingTestByChannel(Start,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeCapsule(42,86),Query))continue;
        if(auto* Enemy=World->SpawnActor<AArchiveGuard>())
        {
            Lost[Next]=0;
            Patrol[Next]=Enemy;
            Enemy->Deploy(SectorKey(Mission,Stage,Next),Start,0,1.45f,false);
            Enemy->SetActorRotation(FRotator(0,(Here-Start).Rotation().Yaw,0));
            Wait=Setup.Seconds;
        }
        break;
    }
    ++Cursor;
}
