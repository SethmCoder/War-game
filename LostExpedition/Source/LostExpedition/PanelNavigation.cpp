#include "ExpeditionPlayerController.h"
#include "ExpeditionGameMode.h"
#include "ExpeditionGameInstance.h"
#include "ExpeditionCharacter.h"
#include "Engine/World.h"
#include "FieldCatalog.h"
#include "PanelRules.h"

void AExpeditionPlayerController::Back()
{
    if (Panel=="Wheel" && !PendingItem.IsNone()) { PendingItem=NAME_None; ShowPanel("Inventory"); return; }
    if (Panel=="Map" && bTabletMap)
    {
        bTabletMap=false;
        ShowTablet(DeskSite);
        return;
    }
    switch (Panels::ReturnTo(Panel,ReturnPanel,OverlayParent))
    {
        case Panels::Destination::Stay: return;
        case Panels::Destination::Title: ShowPanel("Title"); return;
        case Panels::Destination::Inventory: CloseDocument(); return;
        case Panels::Destination::Pause: ShowPanel("Paused"); return;
        case Panels::Destination::Game: CloseMenu(); return;
    }
}

void AExpeditionPlayerController::MoveFocus(int32 Step)
{
    TArray<FName> Buttons;
    if (Panel=="Title") Buttons={"Continue","Play","AfterTide","DeadCalm","SeaResume","Checkpoint","Manual","Settings","Display","Leave"};
    else if (Panel=="Board")
    {
        Buttons={"Back","Records"};
        if (auto* Game=GetWorld()->GetAuthGameMode<AExpeditionGameMode>())
            if (Game->Passage().CanLink()) Buttons={"Back","Civil","Shared","Records"};
    }
    else if (Panel=="Paused") Buttons={"Back","Pack","Map","Settings","Display","Save","Manual","Checkpoint","Leave"};
    else if (Panel=="Confirm") Buttons={"Back","SaveExit","Discard"};
    if (Buttons.IsEmpty()) return;
    const int Index=FMath::Max(0,Buttons.IndexOfByKey(FocusedAction));
    FocusedAction=Buttons[(Index+Step+Buttons.Num())%Buttons.Num()];
}

void AExpeditionPlayerController::Activate(FName Id)
{
    if (Panel.IsNone()) return;
    if (Id=="QuickWheel") { QuickWheel(); return; }
    if (Id=="MarkPosition") { MarkPosition(); return; }
    if (Panel=="Wheel")
        for (int i=0;i<6;++i)
            if (Id==FName(*FString::Printf(TEXT("Sector%d"),i))) { ResolveSlot(i); return; }
    if (Id=="Back") { Back(); return; }
    if (Panel=="Board")
    {
        if (Id=="Records") { ShowTablet("Vessel"); return; }
        if (Id=="Civil" || Id=="Shared")
            if (auto* Game=GetWorld()->GetAuthGameMode<AExpeditionGameMode>())
            {
                Game->CompareRecords(Id=="Shared");
                if (Game->Passage().Linked) FocusedAction="Back";
            }
        return;
    }
    if (Panel=="Settings")
    {
        if (Id=="SettingsPage") { OptionIndex=OptionIndex<8 ? 8 : 0; return; }
        for (int32 I=0;I<OptionCount;++I)
            for (int32 Step : {-1,1})
                if (Id==FName(*FString::Printf(TEXT("Adjust_%d_%d"),I,Step)))
                {
                    OptionIndex=I;
                    ChangeOption(Step);
                    return;
                }
        return;
    }
    if (Panel=="Inventory")
    {
        for (int I=0;I<Pack::Count;++I)
            if (Id==FName(*FString::Printf(TEXT("Group%d"),I))) { SelectGroup(I); return; }
        for (int I=0;I<Rows.Num();++I)
            if (Id==FName(*FString::Printf(TEXT("Row%d"),I))) { SelectRow(I); return; }
    }
    if (Panel=="Confirm")
    {
        if (Id=="SaveExit")
        {
            auto* State=GetGameInstance<UExpeditionGameInstance>();
            if (!State->SaveCampaign(Cast<AExpeditionCharacter>(GetPawn()),0))
            {
                if (auto* Raid=GetWorld()->GetAuthGameMode<AExpeditionGameMode>())
                    Raid->Feedback=TEXT("Save failed. Still paused.");
                return;
            }
        }
        else if (Id!="Discard") return;
        if (auto* Raid=GetWorld()->GetAuthGameMode<AExpeditionGameMode>())
            Raid->Feedback=Id=="SaveExit" ? TEXT("Manual save written") : TEXT("Returned without saving");
        ShowPanel("Title");
        return;
    }
    if (Panel=="Document")
    {
        if (Id=="Analyze") AnalyzeFile();
        if (Id=="Previous") OptionLeft();
        if (Id=="Next") OptionRight();
        if (Id=="Zoom") ZoomFile();
        if (Id=="Flip") FlipFile();
    }
    if (Id=="Continue") ContinueGame();
    else if (Id=="AfterTide" && Panel=="Title")
    {
        if(auto* Raid=GetWorld()->GetAuthGameMode<AExpeditionGameMode>())
            if(Raid->ImportBlackTide())CloseMenu();
    }
    else if (Id=="SeaResume" && Panel=="Title")
    {
        const int32 Slot=GetGameInstance<UExpeditionGameInstance>()->LatestSlot(2);
        if (Slot>=2) Restore(Slot);
        else if (auto* Game=GetWorld()->GetAuthGameMode<AExpeditionGameMode>())
            Game->Feedback=TEXT("No chapter save. Select Start Dead Calm.");
    }
    else if ((Id=="Play" || Id=="DeadCalm") && Panel=="Title")
    {
        if (auto* Raid=GetWorld()->GetAuthGameMode<AExpeditionGameMode>())
        {
            if (Id=="DeadCalm") Raid->StartDeadCalm(); else Raid->StartRaid();
            CloseMenu();
        }
    }
    else if (Id=="Manual") LoadManual();
    else if (Id=="Checkpoint") LoadCheckpoint();
    else if (Id=="Display") Fullscreen();
    else if (Id=="Settings") Options();
    else if (Id=="Leave") ExitGame();
    else if (Id=="Pack") OpenInventory();
    else if (Id=="Map") OpenMap();
    else if (Id=="Save") SaveManual();
    else if (Id=="Dress") Heal();
    else if (Id=="DropSelected") DropSelected();
    else if (Id=="UseItem") UseSelected();
    else if (Id=="ScrollUp") OptionUp();
    else if (Id=="ScrollDown") OptionDown();
}
