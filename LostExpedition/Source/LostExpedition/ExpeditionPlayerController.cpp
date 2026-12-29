#include "ExpeditionPlayerController.h"
#include "Blueprint/UserWidget.h"
#include "Components/InputComponent.h"
#include "ExpeditionCharacter.h"
#include "ExpeditionGameInstance.h"
#include "ExpeditionGameMode.h"
#include "Engine/World.h"
#include "GameFramework/GameUserSettings.h"
#include "Kismet/KismetSystemLibrary.h"

static bool SceneActive(AExpeditionPlayerController* PC)
{
    auto* Raid = PC->GetWorld()->GetAuthGameMode<AExpeditionGameMode>();
    return Raid && Raid->InScene();
}

void AExpeditionPlayerController::EvidenceKey(int Key)
{
    if(Panel!="Inquiry")return;
    if(auto* Game=GetWorld()->GetAuthGameMode<AExpeditionGameMode>())
        if(auto* PawnActor=Cast<AExpeditionCharacter>(GetPawn())) Game->Inquiry.Choose(*Game,*PawnActor,Key);
}

void AExpeditionPlayerController::SetupInputComponent()
{
    Super::SetupInputComponent();
    InputComponent->BindKey(EKeys::Zero,IE_Pressed,this,&AExpeditionPlayerController::EvidenceDigit<0>).bExecuteWhenPaused=true;
    InputComponent->BindKey(EKeys::One,IE_Pressed,this,&AExpeditionPlayerController::EvidenceDigit<1>).bExecuteWhenPaused=true;
    InputComponent->BindKey(EKeys::Two,IE_Pressed,this,&AExpeditionPlayerController::EvidenceDigit<2>).bExecuteWhenPaused=true;
    InputComponent->BindKey(EKeys::Three,IE_Pressed,this,&AExpeditionPlayerController::EvidenceDigit<3>).bExecuteWhenPaused=true;
    InputComponent->BindKey(EKeys::Four,IE_Pressed,this,&AExpeditionPlayerController::EvidenceDigit<4>).bExecuteWhenPaused=true;
    InputComponent->BindKey(EKeys::Five,IE_Pressed,this,&AExpeditionPlayerController::EvidenceDigit<5>).bExecuteWhenPaused=true;
    InputComponent->BindAction("QuickWheel",IE_Pressed,this,&AExpeditionPlayerController::QuickWheel);
    InputComponent->BindAction("MarkPosition",IE_Pressed,this,&AExpeditionPlayerController::MarkPosition);
    InputComponent->BindAction("ContinueGame",IE_Pressed,this,&AExpeditionPlayerController::ContinueGame).bExecuteWhenPaused = true;
    InputComponent->BindAction("Options",IE_Pressed,this,&AExpeditionPlayerController::Options).bExecuteWhenPaused = true;
    InputComponent->BindAction("OptionUp",IE_Pressed,this,&AExpeditionPlayerController::OptionUp).bExecuteWhenPaused = true;
    InputComponent->BindAction("OptionDown",IE_Pressed,this,&AExpeditionPlayerController::OptionDown).bExecuteWhenPaused = true;
    InputComponent->BindAction("OptionLeft",IE_Pressed,this,&AExpeditionPlayerController::OptionLeft).bExecuteWhenPaused = true;
    InputComponent->BindAction("OptionRight",IE_Pressed,this,&AExpeditionPlayerController::OptionRight).bExecuteWhenPaused = true;
    InputComponent->BindAction("BeginRaid",IE_Pressed,this,&AExpeditionPlayerController::BeginRaid).bExecuteWhenPaused = true;
    InputComponent->BindAction("ExitGame",IE_Pressed,this,&AExpeditionPlayerController::ExitGame).bExecuteWhenPaused = true;
    InputComponent->BindAction("SaveManual",IE_Pressed,this,&AExpeditionPlayerController::SaveManual).bExecuteWhenPaused = true;
    InputComponent->BindAction("LoadManual",IE_Pressed,this,&AExpeditionPlayerController::LoadManual).bExecuteWhenPaused = true;
    InputComponent->BindAction("Checkpoint",IE_Pressed,this,&AExpeditionPlayerController::LoadCheckpoint).bExecuteWhenPaused = true;
    InputComponent->BindAction("Heal",IE_Pressed,this,&AExpeditionPlayerController::Heal).bExecuteWhenPaused = true;
    InputComponent->BindAction("Fullscreen",IE_Pressed,this,&AExpeditionPlayerController::Fullscreen).bExecuteWhenPaused = true;
    auto& Pause = InputComponent->BindAction("Pause", IE_Pressed, this, &AExpeditionPlayerController::OpenPause); Pause.bExecuteWhenPaused = true;
    auto& Inventory = InputComponent->BindAction("Inventory", IE_Pressed, this, &AExpeditionPlayerController::OpenInventory); Inventory.bExecuteWhenPaused = true;
    InputComponent->BindAction("AnalyzeFile",IE_Pressed,this,&AExpeditionPlayerController::AnalyzeFile).bExecuteWhenPaused=true;
    InputComponent->BindAction("ZoomFile",IE_Pressed,this,&AExpeditionPlayerController::ZoomFile).bExecuteWhenPaused=true;
    InputComponent->BindAction("FlipFile",IE_Pressed,this,&AExpeditionPlayerController::FlipFile).bExecuteWhenPaused=true;
    InputComponent->BindAction("DropSelected",IE_Pressed,this,&AExpeditionPlayerController::DropSelected).bExecuteWhenPaused=true;
    InputComponent->BindAction("Tablet",IE_Pressed,this,&AExpeditionPlayerController::OpenTablet).bExecuteWhenPaused=true;
    auto& Map = InputComponent->BindAction("Map", IE_Pressed, this, &AExpeditionPlayerController::OpenMap); Map.bExecuteWhenPaused = true;
}
void AExpeditionPlayerController::ToggleMenu(TSubclassOf<UUserWidget> WidgetClass)
{
    if (ActiveMenu) { CloseMenu(); return; }
    if (!WidgetClass) return;
    ActiveMenu = CreateWidget<UUserWidget>(this, WidgetClass);
    if (!ActiveMenu) return;
    if (GetPawn()) GetPawn()->DisableInput(this);
    ActiveMenu->AddToViewport(10); SetPause(WidgetClass==PauseWidgetClass); bShowMouseCursor = true;
    FInputModeGameAndUI Mode; Mode.SetWidgetToFocus(ActiveMenu->TakeWidget()); SetInputMode(Mode);
}
void AExpeditionPlayerController::CloseMenu()
{
    PendingItem=NAME_None;
    bTabletMap=bFromTablet=bWorldFile=false;
    if (TabletView.IsValid()) LeaveTablet(false);
    if (Reader) CloseDocument();
    OverlayParent=FocusedAction=NAME_None;
    Panel = NAME_None;
    bEnableClickEvents=false;
    bEnableMouseOverEvents=false;
    if (ActiveMenu) { ActiveMenu->RemoveFromParent(); ActiveMenu = nullptr; }
    auto* Mode=GetWorld()->GetAuthGameMode<AExpeditionGameMode>();
    if (GetPawn() && !SceneActive(this) && (!Mode || !(Mode->InAircraft || Mode->DrivingAid))) GetPawn()->EnableInput(this);
    SetPause(false); bShowMouseCursor = false; SetInputMode(FInputModeGameOnly());
}
void AExpeditionPlayerController::ShowPanel(FName Name)
{
    if (Panel==Name || ActiveMenu) { Back(); return; }
    if ((Name=="Inventory" || Name=="Map") && Panel!="Inventory" && Panel!="Map")
        OverlayParent=Panel;
    FocusedAction=Name=="Title" ? FName("Play") :
        (Name=="Paused" || Name=="Confirm" || Name=="Map" || Name=="Board") ? FName("Back") : NAME_None;
    if (auto* Hale = Cast<AExpeditionCharacter>(GetPawn()))
    {
        Hale->Lower();
        Hale->Viewfinder=false;
        Hale->StopSprint();
        Hale->StopJumping();
        Hale->UnCrouch();
        Hale->DisableInput(this);
    }
    if (Name=="Inventory")
    {
        const int32 Prior=Row;
        SelectGroup(Group);
        SelectRow(Prior);
    }
    Panel = Name;
    SetPause(Name=="Inquiry" || Name=="Title" || Name=="Paused" || Name=="Settings" || Name=="Confirm");
    bShowMouseCursor=true;
    bEnableClickEvents=true;
    bEnableMouseOverEvents=true;
    FInputModeGameAndUI Mode;
    Mode.SetHideCursorDuringCapture(false);
    SetInputMode(Mode);
}
void AExpeditionPlayerController::BeginRaid()
{
    if (SceneActive(this))
    {
        auto* Director=GetWorld()->GetAuthGameMode<AExpeditionGameMode>();
        if(Director->RecallIndex>=0) Director->AdvanceMemory();
        else Director->FinishScene();
        return;
    }
    if (Panel=="Wheel") { ResolveSlot(Sector); return; }
    if (Panel=="Map" && IsInputKeyDown(EKeys::Gamepad_FaceButton_Bottom)) { MarkPosition(); return; }
    if (Panel=="Inventory") { UseSelected(); return; }
    if (Panel=="Document") { Back(); return; }
    if (Panel=="Settings") { OptionRight(); return; }
    if (!Panel.IsNone()) Activate(FocusedAction);
}
void AExpeditionPlayerController::ExitGame()
{
    if (Panel=="Paused")
    {
        auto* State=GetGameInstance<UExpeditionGameInstance>();
        ShowPanel(State->Unsaved(Cast<AExpeditionCharacter>(GetPawn())) ? "Confirm" : "Title");
    }
    else if (Panel == "Title") UKismetSystemLibrary::QuitGame(this,this,EQuitPreference::Quit,false);
}
void AExpeditionPlayerController::OpenPause()
{
    if (SceneActive(this)) return;
    if (ActiveMenu) { CloseMenu(); return; }
    if (!Panel.IsNone()) Back();
    else if (PauseWidgetClass) ToggleMenu(PauseWidgetClass);
    else ShowPanel("Paused");
}
void AExpeditionPlayerController::OpenInventory()
{
    if (Panel=="Wheel") return;
    if (SceneActive(this) || Panel=="Settings" || Panel=="Confirm" || Panel=="Board") return;
    if (Panel == "Title") return;
    if (Panel=="Document") { if (IsInputKeyDown(EKeys::Gamepad_FaceButton_Top)) AnalyzeFile(); else Back(); return; }
    if (InventoryWidgetClass) ToggleMenu(InventoryWidgetClass);
    else ShowPanel("Inventory");
}
void AExpeditionPlayerController::OpenMap()
{
    if (Panel=="Wheel") return;
    if (SceneActive(this) || Panel=="Settings" || Panel=="Confirm" || Panel=="Board") return;
    if (Panel == "Title") return;
    if (Panel=="Document") return;
    if (MapWidgetClass) ToggleMenu(MapWidgetClass);
    else ShowPanel("Map");
}
void AExpeditionPlayerController::SaveManual()
{
    if (SceneActive(this) || Panel=="Settings" || Panel=="Confirm" || Panel=="Board") return;
    if (Panel=="Title") return;
    if (auto* Game=GetWorld()->GetAuthGameMode<AExpeditionGameMode>(); Game && (Game->InAircraft || Game->DrivingAid))
    { Game->Feedback=TEXT("Land and shut down before saving. Preflight checkpoint retained."); return; }
    if (auto* Raid = GetWorld()->GetAuthGameMode<AExpeditionGameMode>())
        Raid->Feedback = GetGameInstance<UExpeditionGameInstance>()->SaveCampaign(Cast<AExpeditionCharacter>(GetPawn()),0)
            ? TEXT("Manual save written") : TEXT("Save failed");
}
void AExpeditionPlayerController::LoadManual() { Restore(0); }
void AExpeditionPlayerController::LoadCheckpoint() { Restore(1); }
void AExpeditionPlayerController::Restore(int32 Slot)
{
    auto* Raid = GetWorld()->GetAuthGameMode<AExpeditionGameMode>();
    if (!Raid || Raid->InScene() || Panel=="Settings" || Panel=="Confirm" || Panel=="Board") return;
    if (Slot<2) Slot+=2;
    if (!GetGameInstance<UExpeditionGameInstance>()->LoadCampaign(Cast<AExpeditionCharacter>(GetPawn()),Slot))
    {
        Raid->Feedback = TEXT("No valid save in this slot");
        return;
    }
    Raid->SyncWorld();
    Raid->Notice.Reset();
    Raid->Feedback = Slot%2==1 ? TEXT("Checkpoint restored") : TEXT("Manual save restored");
    CloseMenu();
    auto* Campaign=GetGameInstance<UExpeditionGameInstance>();
    if (Campaign->CampaignPart()==5) return;
    if (Campaign->CompletedObjectives.Contains("DB.Depart")) { ShowPanel("Title"); Raid->Feedback=TEXT("Desert Base complete"); return; }
    if (Campaign->CampaignPart()==4) return;
    if (Campaign->CompletedObjectives.Contains("HC.Exit")) { ShowPanel("Title"); Raid->Feedback=TEXT("The Hidden Complex complete"); return; }
    if (Campaign->CampaignPart()==3) return;
    if (GetGameInstance<UExpeditionGameInstance>()->CityTrail().Has("Depart"))
        Raid->StartCityShot(Aegis::MissionCount,"Depart");
}
void AExpeditionPlayerController::Heal()
{
    auto* P = Cast<AExpeditionCharacter>(GetPawn());
    if (!P || (Panel!="Inventory" && Panel!="Wheel")) return;
    auto* Raid=GetWorld()->GetAuthGameMode<AExpeditionGameMode>();
    auto& Body=GetGameInstance<UExpeditionGameInstance>()->Records;
    if (P->Health>=100 && Body.Bleed==0 && Body.Burn==0 && Body.Fracture<=20) { if (Raid) Raid->Feedback=TEXT("Health is full"); return; }
    if (int32* Count = P->Inventory.Find("Field dressing"); Count && *Count > 0)
    {
        Care::Dress(Body);
        P->ReachTime=.64f;
        P->RestoreHealth(35);
        if (Raid) Raid->Feedback=TEXT("Dressing applied");
        if (--(*Count) == 0) P->Inventory.Remove("Field dressing");
        const int32 Prior=Row;
        SelectGroup(Group);
        SelectRow(Prior);
    }
}
void AExpeditionPlayerController::Fullscreen()
{
    if (auto* Settings = UGameUserSettings::GetGameUserSettings())
    {
        Settings->SetFullscreenMode(Settings->GetFullscreenMode() == EWindowMode::Windowed ?
            EWindowMode::WindowedFullscreen : EWindowMode::Windowed);
        Settings->ApplySettings(false);
        Settings->ConfirmVideoMode();
        Settings->SaveSettings();
    }
}
