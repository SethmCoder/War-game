#include "ExpeditionPlayerController.h"
#include "ExpeditionCharacter.h"
#include "ExpeditionGameMode.h"
#include "FieldReader.h"
#include "ExpeditionGameInstance.h"
#include "FieldCatalog.h"
#include "Engine/World.h"

void AExpeditionPlayerController::SelectGroup(int32 Index)
{
    const auto* Hale=Cast<AExpeditionCharacter>(GetPawn());
    if (!Hale) return;
    Group=Pack::Cycle(Index,0,Pack::Count);
    Rows.Reset();
    if (Group==Pack::Ammunition && Hale->Gun.Spare>0) Rows.Add("Reserve rounds");
    for (const auto& Item : Hale->Inventory)
        if (Item.Value>0 && Pack::Find(TCHAR_TO_UTF8(*Item.Key.ToString())).Group==Group)
            Rows.Add(Item.Key);
    Rows.Sort([](FName A,FName B){ return A.LexicalLess(B); });
    Row=0;
}

void AExpeditionPlayerController::SelectRow(int32 Index)
{
    Row=Pack::Cycle(Index,0,Rows.Num());
}

void AExpeditionPlayerController::UseSelected()
{
    auto* Hale=Cast<AExpeditionCharacter>(GetPawn());
    auto* Raid=GetWorld()->GetAuthGameMode<AExpeditionGameMode>();
    if (!Hale || !Raid || Panel!="Inventory" || !Rows.IsValidIndex(Row)) return;
    const FName Key=Rows[Row];
    if (Hale->Inventory.FindRef(Key)<=0) return;
    UsePackItem(Key);
}

void AExpeditionPlayerController::UsePackItem(FName Key)
{
    auto* Hale=Cast<AExpeditionCharacter>(GetPawn());
    auto* Raid=GetWorld()->GetAuthGameMode<AExpeditionGameMode>();
    if (!Hale || !Raid || Hale->Inventory.FindRef(Key)<=0) return;
    const auto& Entry=Pack::Find(TCHAR_TO_UTF8(*Key.ToString()));
    switch (Entry.Action)
    {
        case Pack::Treat: Heal(); break;
        case Pack::Equip:
            if (Key=="Carbine" && GetGameInstance<UExpeditionGameInstance>()->CampaignPart()==2 && !GetGameInstance<UExpeditionGameInstance>()->CityTrail().Has("Issue")) break;
            if (Hale->EquippedWeapon==Key)
            {
                Hale->ResetAction();
                Hale->EquippedWeapon=NAME_None;
                Raid->Feedback=TEXT("Weapon stowed");
                break;
            }
            Hale->ResetAction();
            Hale->EquippedWeapon=Key;
            Raid->Feedback=Key.ToString()+TEXT(" equipped");
            break;
        case Pack::Wear:
            if (Hale->SetGear(Hale->EquippedGear==Key ? NAME_None : Key))
                Raid->Feedback=Hale->EquippedGear.IsNone() ? TEXT("Headlamp off") : TEXT("Headlamp on");
            break;
        case Pack::Eat: {
            auto& Body=GetGameInstance<UExpeditionGameInstance>()->Records;
            if (Hale->Stamina>=100 && Body.Water>=100) { Raid->Feedback=TEXT("Stamina full"); break; }
            Body.Water=100;
            Hale->Stamina=FMath::Min(100.f,Hale->Stamina+45);
            if (--Hale->Inventory.FindChecked(Key)==0) Hale->Inventory.Remove(Key);
            SelectGroup(Group);
            Raid->Feedback=TEXT("Rations consumed");
            break;
        }
        case Pack::Read: ReadFile(Key); break;
        default: break;
    }
}

void AExpeditionPlayerController::ReadFile(FName Key)
{
    auto& Log=GetGameInstance<UExpeditionGameInstance>()->Records;
    if (!Log.Archive.Contains(Key)) return;
    Reader=CreateWidget<UFieldReader>(this,UFieldReader::StaticClass());
    if (!Reader) return;
    bWorldFile=Panel.IsNone();
    if (bWorldFile) ShowPanel("Reading");
    bFromTablet=TabletView.IsValid();
    if (bFromTablet) LeaveTablet(false);
    Log.Reviewed.AddUnique(Key);
    Reader->Document=Key;
    Reader->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    Reader->AddToViewport(20);
    Panel="Document";
}

void AExpeditionPlayerController::AnalyzeFile()
{
    if (!Reader || Panel!="Document") return;
    auto& R=GetGameInstance<UExpeditionGameInstance>()->Records;
    if (!R.Archive.Contains(Reader->Document)) return;
    R.Analyzed.AddUnique(Reader->Document);
    if (auto* Game=GetWorld()->GetAuthGameMode<AExpeditionGameMode>())
        Game->Feedback=TEXT("Analyzed    /    Available on your intelligence board");
}
void AExpeditionPlayerController::ZoomFile() { if (Reader) Reader->Magnify(); }
void AExpeditionPlayerController::FlipFile() { if (Reader) Reader->RotatePaper(); }
void AExpeditionPlayerController::CloseDocument()
{
    if (Reader) { Reader->RemoveFromParent(); Reader=nullptr; }
    if (bWorldFile) { bWorldFile=false; CloseMenu(); return; }
    if (bFromTablet) { ShowTablet(DeskSite); return; }
    Panel="Inventory";
}
