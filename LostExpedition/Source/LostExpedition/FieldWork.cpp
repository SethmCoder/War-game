#include "GameFramework/PlayerController.h"
#include "ExpeditionGameMode.h"
#include "ExpeditionGameInstance.h"
#include "ExpeditionCharacter.h"
#include "ExpeditionPickup.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "WorkRules.h"
#include "FieldKit.h"
#include "ComplexRules.h"

FName AExpeditionGameMode::WorkKey(int Id,int Stage)
{
    return FName(*FString::Printf(TEXT("Work.%d.%d"),Id,Stage));
}

int AExpeditionGameMode::ActiveWork() const
{
    const auto& Flags=GetGameInstance<UExpeditionGameInstance>()->CompletedObjectives;
    for(auto Flag:Flags){
        const FString Key=Flag.ToString();
        if(Key.StartsWith(TEXT("Work.Active.")))return FCString::Atoi(*Key.Mid(12));
    }
    return 0;
}

bool AExpeditionGameMode::WorkComplete(int Id) const
{
    const auto* E=ExpeditionWork::Lookup(Id);
    if(!E)return false;
    const auto* State=GetGameInstance<UExpeditionGameInstance>();
    const auto& Flags=State->CompletedObjectives;
    if(!*E->Legacy)return Flags.Contains(WorkKey(Id,3));
    if(Id==3008)return Underworks::Read(Flags).Access();
    if(Id==3010)return Flags.Contains("HC.Charter") && Flags.Contains("HC.Tape");
    if(Id==3029)return Underworks::Read(Flags).Stable();
    if(Id==5029)return Narrows::Read(Flags).Decided();
    const FName Name(UTF8_TO_TCHAR(E->Legacy));
    return Flags.Contains(Name) || State->CollectedPickups.Contains(Name) ||
        State->HasCampaignEvent(UTF8_TO_TCHAR(E->Legacy));
}

bool AExpeditionGameMode::WorkAvailable(int Id) const
{
    const auto* E=ExpeditionWork::Lookup(Id);
    if(!E || *E->Legacy || WorkComplete(Id))return false;
    const auto* State=GetGameInstance<UExpeditionGameInstance>();
    const auto& Flags=State->CompletedObjectives;
    const int Part=State->CampaignPart();
    if(InAircraft || DrivingAid || State->Records.Helming || Flags.Contains("JO.11"))return false;
    if(Part==1 && (!AtFort && Passage().Zone==SeaRoute::Port))return false;
    if(Part==1 && (Flags.Contains("NE.Preparing")||Flags.Contains("NE.Search")))return false;
    // Work regions 2,3,4 correspond to Glass, Graycap and Blackwater.
    const auto Zone=Passage().Zone;
    const int Area=Zone==SeaRoute::Glass?2:Zone==SeaRoute::Graycap?3:Zone==SeaRoute::Blackwater?4:0;
    if(Part==2 && State->CityTrail().Mission<2 && E->Region!=5)return false;
    if(Part==3 && E->Region>=13 && !Underworks::Read(Flags).Access())return false;
    if(Part==3 && E->Region==14 && !Flags.Contains("HC.Seal"))return false;
    if(Part==5 && E->Region==20 && !Flags.Contains("JO.7"))return false;
    return ExpeditionWork::Permit(*E,Part,Area,PortOpen,
        Part==4?DryLake::Read(Flags).East():Flags.Contains("JO.3"),
        Flags.Contains("DB.Solo"),Flags.Contains("JO.7"));
}

FVector AExpeditionGameMode::WorkPoint(int Id,int Index) const
{
    const auto* E=ExpeditionWork::Lookup(Id);
    if(!E || *E->Legacy || Index<0 || Index>1)return FVector::ZeroVector;
    const auto& Point=ExpeditionWork::Markers[ExpeditionWork::Place(*E,Index)];
    return (E->Region<2?RegionOrigin():SeaOrigin())+FVector(Point.X,Point.Y,Point.Z);
}

void AExpeditionGameMode::RefreshWork()
{
    for(auto& W:WorkActors)if(W.IsValid())W->Destroy();
    WorkActors.Reset();
    const int Id=ActiveWork();
    if(!WorkAvailable(Id) || !Block)return;
    const auto* E=ExpeditionWork::Lookup(Id);
    const auto* State=GetGameInstance<UExpeditionGameInstance>();
    for(int Index=0;Index<(E->Pay && !ExpeditionWork::Audit(*E)?1:2);++Index)
    {
        const FName Key=WorkKey(Id,Index+1);
        if(State->CompletedObjectives.Contains(Key))continue;
        const FVector Base=WorkPoint(Id,Index);
        // Find a supporting surface near the named landmark. Keep clear of its interaction proxy.
        FVector Spot=Base+FVector(105,0,48);
        for(int i=0;i<8;++i)
        {
            const FVector Offset=FRotator(0,45*((i+Id)%8),0).Vector()*135;
            FHitResult Hit;
            FCollisionQueryParams Params(NAME_None,false,GetWorld()->GetFirstPlayerController()?GetWorld()->GetFirstPlayerController()->GetPawn():nullptr);
            if(GetWorld()->LineTraceSingleByChannel(Hit,Base+Offset+FVector(0,0,145),
                Base+Offset-FVector(0,0,75),ECC_Visibility,Params) && Hit.ImpactNormal.Z>.8 &&
                !GetWorld()->LineTraceTestByChannel(Base+FVector(0,0,155),Hit.ImpactPoint+FVector(0,0,42),ECC_Visibility,Params))
            { Spot=Hit.ImpactPoint+FVector(0,0,17);break; }
        }
        auto* Object=GetWorld()->SpawnActor<AExpeditionPickup>(Spot,FRotator::ZeroRotator);
        if(!Object)continue;
        Object->PersistentId=Key;
        Object->ItemId=FName(UTF8_TO_TCHAR(E->Title));
        Object->Mesh->SetStaticMesh(Block);
        Object->SetActorScale3D(FVector(.48,.39,.32));
        FieldKit::Attach(Object->Mesh,E->Pay?"StoresChest":"Register");
        WorkActors.Add(Object);
    }
}

void AExpeditionGameMode::SelectWork(int Id)
{
    if(Id && !WorkAvailable(Id))return;
    auto& Done=GetGameInstance<UExpeditionGameInstance>()->CompletedObjectives;
    Done.RemoveAll([](FName Key){return Key.ToString().StartsWith(TEXT("Work.Active."));});
    if(Id)Done.AddUnique(FName(*FString::Printf(TEXT("Work.Active.%d"),Id)));
    RefreshWork();
    Checkpoint();
}

void AExpeditionGameMode::ReadWork(AExpeditionPickup* Object,AExpeditionCharacter* Ward)
{
    const int Id=ActiveWork();
    if(!Ward || !IsValid(Object) || !WorkAvailable(Id) ||
        FVector::DistSquared(Ward->GetActorLocation(),Object->GetActorLocation())>FMath::Square(420.0))return;
    if(!WorkActors.ContainsByPredicate([Object](const auto& W){return W.Get()==Object;}))return;
    auto& Done=GetGameInstance<UExpeditionGameInstance>()->CompletedObjectives;
    const FName Key=Object->PersistentId;
    if(Done.Contains(Key) || (Key!=WorkKey(Id,1) && Key!=WorkKey(Id,2)))return;
    Done.AddUnique(Key);
    Object->SetCollected(true);
    Sound("Receiver",Ward->GetActorLocation());
    const auto* E=ExpeditionWork::Lookup(Id);
    if(ExpeditionWork::Audit(*E))Notify(TEXT("Ledger fragment recovered. Review both records in Side Quests."));
    else if(E->Pay)Notify(FString::Printf(TEXT("Sealed packet %d recovered. Check Side Quests."),ExpeditionWork::Serial(Id)));
    else
    {
        const auto* Puzzle=ExpeditionWork::Problem(Id);
        if(Puzzle)Notify(UTF8_TO_TCHAR(Key==WorkKey(Id,1)?Puzzle->A:Puzzle->B));
    }
    Checkpoint();
}

bool AExpeditionGameMode::AtWorkDesk(int Id,const AExpeditionCharacter* Ward) const
{
    if(!Ward || !WorkAvailable(Id))return false;
    const FVector Spot=WorkPoint(Id,1);
    const FVector Here=Ward->GetActorLocation();
    return FVector::Dist2D(Here,Spot)<=360 && FMath::Abs(Here.Z-Spot.Z)<260 &&
        !GetWorld()->LineTraceTestByChannel(Here+FVector(0,0,55),Spot+FVector(0,0,155),ECC_Visibility,
            FCollisionQueryParams(NAME_None,false,Ward));
}

FString AExpeditionGameMode::SettleWork(int Id,int Option,AExpeditionCharacter* Ward)
{
    if(!Ward || Id!=ActiveWork() || !WorkAvailable(Id) || Option<0 || Option>=3)return TEXT("Assignment unavailable.");
    auto* State=GetGameInstance<UExpeditionGameInstance>();
    auto& Done=State->CompletedObjectives;
    const auto& E=*ExpeditionWork::Lookup(Id);
    const bool A=Done.Contains(WorkKey(Id,1)),B=Done.Contains(WorkKey(Id,2));
    const bool Near=E.Pay && AtWorkDesk(Id,Ward);
    if(!A || (E.Pay?(!Near || (ExpeditionWork::Audit(E) && !B)):!B))return TEXT("Missing field material or out of reach.");
    if(!ExpeditionWork::Resolve(Id,A,B,Near,WorkComplete(Id),Option))
    {
        if(!E.Pay){
            Inquiry.Cooldown=GetWorld()->GetTimeSeconds()+8;
            Gunshot=true;
            return TEXT("The account conflicts with the evidence. Nearby guards heard the call.");
        }
        return TEXT("The receipt does not match. No payment issued.");
    }
    if(!E.Pay && Inquiry.Cooldown>GetWorld()->GetTimeSeconds())return TEXT("Radio busy. Let the watch settle first.");
    if(!ExpeditionWork::Wallet(State->Records.MarketBalance+E.Pay))return TEXT("Account requires review.");
    Done.AddUnique(WorkKey(Id,3));
    State->Records.MarketBalance+=E.Pay;
    if(*E.Intel)Done.AddUnique(WorkKey(Id/1000*1000,9));
    if(Id==1021)State->DiscoveredLocations.AddUnique("Blackwater Naval Base");
    if(Id==3018 || Id==3020)Done.AddUnique("Evidence.Sync");
    if(Id==1018 || Id==2013 || Id==3027 || Id==4025 || Id==5005)Ward->RestoreHealth(25);
    if(Id==1015 || Id==1022 || Id==1023 || Id==1024)RefreshSea();
    if(Id==2007 || Id==2008 || Id==2016 || Id==2019 || Id==2024)RefreshCity();
    SelectWork(0);
    return E.Pay?FString::Printf(TEXT("Payment received   +$%d    /    %s"),E.Pay,UTF8_TO_TCHAR(E.Intel)):
        FString(TEXT("Field finding recorded   /   "))+UTF8_TO_TCHAR(E.Title);
}
