#include "ArchiveGuard.h"
#include "ExpeditionGameMode.h"
#include "ExpeditionCharacter.h"
#include "ExpeditionGameInstance.h"
#include "ExpeditionPlayerController.h"
#include "CityPlan.h"
#include "FieldCatalog.h"
#include "Engine/World.h"

FName AExpeditionGameMode::MapSheet() const
{
    if (BuiltZone==SeaRoute::Port) return AtFort ? FName("Fort") : RaidOver ? FName("Shore") : FName("Raid");
    return FName(*FString::Printf(TEXT("Sea%d"),int(BuiltZone)));
}

bool AExpeditionGameMode::HasSignal(FVector Here) const
{
    if (BuiltZone==SeaRoute::Complex) return false;
    if (BuiltZone==SeaRoute::AegisDock)
    {
        const auto& L=Aegis::Zones[Aegis::Lower];
        const FVector D=Here-SeaOrigin();
        return !(FMath::Abs(D.X-L.X)<1650 && FMath::Abs(D.Y-L.Y)<1650);
    }
    const FVector D=Here-RegionOrigin();
    return BuiltZone!=SeaRoute::Port || !AtFort || D.X< -730 || D.X>1700 || FMath::Abs(D.Y)>1240;
}

void AExpeditionPlayerController::MarkPosition()
{
    if (Panel!="Map" || !GetPawn()) return;
    auto* Game=GetWorld()->GetAuthGameMode<AExpeditionGameMode>();
    const FVector Here=GetPawn()->GetActorLocation();
    if (!Game || !Game->HasSignal(Here)) return;
    auto& Marks=GetGameInstance<UExpeditionGameInstance>()->Records.Marks;
    const auto Sheet=Game->MapSheet();
    if (Marks.Contains(Sheet) && FVector::Dist2D(Here,Marks.FindRef(Sheet))<120) Marks.Remove(Sheet);
    else Marks.Add(Sheet,Here);
}

void AExpeditionPlayerController::QuickWheel()
{
    auto* Game=GetWorld()->GetAuthGameMode<AExpeditionGameMode>();
    if (!Game || Game->InScene() || ActiveMenu) return;
    if (Panel=="Document") { ZoomFile(); return; }
    if (Panel=="Wheel") { Back(); return; }
    if (!Panel.IsNone() && Panel!="Inventory") return;
    PendingItem=NAME_None;
    if (Panel=="Inventory")
    {
        if (!Rows.IsValidIndex(Row)) return;
        const auto Verb=Pack::Find(TCHAR_TO_UTF8(*Rows[Row].ToString())).Action;
        if (Verb==Pack::Inspect || Verb==Pack::Read) return;
        PendingItem=Rows[Row];
    }
    ShowPanel("Wheel");
}

void AExpeditionPlayerController::ResolveSlot(int32 Index)
{
    auto* P=Cast<AExpeditionCharacter>(GetPawn());
    if (!P || Panel!="Wheel" || Index<0 || Index>=6) return;
    auto& Quick=GetGameInstance<UExpeditionGameInstance>()->Records.Quick;
    if (!PendingItem.IsNone())
    {
        if (P->Inventory.FindRef(PendingItem)>0)
        {
            const bool Clear=Quick.FindRef(Index)==PendingItem;
            for (int i=0;i<6;++i) if (Quick.FindRef(i)==PendingItem) Quick.Remove(i);
            if (!Clear) Quick.Add(Index,PendingItem);
        }
        Back();
        return;
    }
    const FName Item=Quick.FindRef(Index);
    if (P->Inventory.FindRef(Item)<=0) return;
    if (Item!=P->EquippedWeapon && Item!=P->EquippedGear) UsePackItem(Item);
    CloseMenu();
}

bool AExpeditionPlayerController::AtDesk() const
{
    return GetPawn() && !DeskSite.IsNone() && FVector::Dist(GetPawn()->GetActorLocation(),DeskOrigin)<160;
}

FString AExpeditionGameMode::JointReport(AExpeditionCharacter* Ward) const
{
    const auto* S=GetGameInstance<UExpeditionGameInstance>();
    const auto& T=S->CityTrail();
    const FVector Here=Ward->GetActorLocation();
    FString Report;
    if (!RaidOver)
        Report=Orders.Hold ? TEXT("Entry team    /    Holding position") : TEXT("Entry team    /    Following");
    else if (T.Has("Saran") && !T.Has("Regroup")) Report=TEXT("Security alert    /    Team separated");
    else Report=TEXT("Local observations only");
    int Seen=0;
    auto Check=[&](const AArchiveGuard* Person,const FString& Name)
    {
        if (!Person || Person->IsHidden()) return;
        const FVector Delta=Person->GetActorLocation()-Here;
        if (Delta.Size()>1800 || FVector::DotProduct(Delta.GetSafeNormal(),Ward->GetBaseAimRotation().Vector())<.56) return;
        FCollisionQueryParams Params(NAME_None,false,Ward);
        Params.AddIgnoredActor(Person);
        if (GetWorld()->LineTraceTestByChannel(Ward->GetPawnViewLocation(),Person->GetActorLocation(),ECC_Visibility,Params)) return;
        Report+=FString::Printf(TEXT("\n%s    /    %03d°    %.1f m    %s"),*Name,
            (360+FMath::RoundToInt(Delta.Rotation().Yaw))%360,Delta.Size()/100,
            Person->Brain.State==RaidCombat::Mode::Down ? TEXT("Down") : TEXT("Active"));
        ++Seen;
    };
    if (!RaidOver)
        for (int i=0;i<Squad.Num();++i) Check(Squad[i],FString::Printf(TEXT("Entry %02d"),i+1));
    if (Locals.Num()>=3)
    {
        if (T.Has("Cross")) Check(Locals[0],bWaiting ? TEXT("Cross   /   Hold") : TEXT("Cross"));
        if (T.Has("Imani")) Check(Locals[1],TEXT("Imani"));
        if (T.Has("Rook")) Check(Locals[2],TEXT("Rook"));
    }
    if (!Seen) Report+=TEXT("\nNo visual contact");
    if (T.Has("Regroup")) Report+=FString::Printf(TEXT("\nSheltered groups    %d / 2"),int(T.Has("Homes"))+int(T.Has("Clinic")));
    return Report;
}
