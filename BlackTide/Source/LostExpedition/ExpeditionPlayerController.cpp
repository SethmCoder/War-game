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
    return Raid && (Raid->InScene() || Raid->InLift());
}

void AExpeditionPlayerController::SetupInputComponent()
{
    Super::SetupInputComponent();
    InputComponent->BindAction("Journal",IE_Pressed,this,&AExpeditionPlayerController::Journal).bExecuteWhenPaused=true;
    InputComponent->BindAction("SquadOrder",IE_Pressed,this,&AExpeditionPlayerController::Order);
    InputComponent->BindAction("BeginRaid",IE_Pressed,this,&AExpeditionPlayerController::BeginRaid).bExecuteWhenPaused = true;
    InputComponent->BindAction("ExitGame",IE_Pressed,this,&AExpeditionPlayerController::ExitGame).bExecuteWhenPaused = true;
    InputComponent->BindAction("SaveManual",IE_Pressed,this,&AExpeditionPlayerController::SaveManual).bExecuteWhenPaused = true;
    InputComponent->BindAction("LoadManual",IE_Pressed,this,&AExpeditionPlayerController::LoadManual).bExecuteWhenPaused = true;
    InputComponent->BindAction("Checkpoint",IE_Pressed,this,&AExpeditionPlayerController::LoadCheckpoint).bExecuteWhenPaused = true;
    InputComponent->BindAction("Heal",IE_Pressed,this,&AExpeditionPlayerController::Heal).bExecuteWhenPaused = true;
    InputComponent->BindAction("Fullscreen",IE_Pressed,this,&AExpeditionPlayerController::Fullscreen).bExecuteWhenPaused = true;
    auto& Pause = InputComponent->BindAction("Pause", IE_Pressed, this, &AExpeditionPlayerController::OpenPause); Pause.bExecuteWhenPaused = true;
    auto& Inventory = InputComponent->BindAction("Inventory", IE_Pressed, this, &AExpeditionPlayerController::OpenInventory); Inventory.bExecuteWhenPaused = true;
    auto& Map = InputComponent->BindAction("Map", IE_Pressed, this, &AExpeditionPlayerController::OpenMap); Map.bExecuteWhenPaused = true;
}
void AExpeditionPlayerController::ToggleMenu(TSubclassOf<UUserWidget> WidgetClass)
{
    if (ActiveMenu) { CloseMenu(); return; }
    if (!WidgetClass) return;
    ActiveMenu = CreateWidget<UUserWidget>(this, WidgetClass);
    if (!ActiveMenu) return;
    ActiveMenu->AddToViewport(10); SetPause(true); bShowMouseCursor = true;
    FInputModeGameAndUI Mode; Mode.SetWidgetToFocus(ActiveMenu->TakeWidget()); SetInputMode(Mode);
}
void AExpeditionPlayerController::CloseMenu()
{
    Panel = NAME_None;
    if (ActiveMenu) { ActiveMenu->RemoveFromParent(); ActiveMenu = nullptr; }
    if(GetPawn() && !SceneActive(this))GetPawn()->EnableInput(this);
    SetPause(false); bEnableClickEvents=false; bShowMouseCursor = false; SetInputMode(FInputModeGameOnly());
}
void AExpeditionPlayerController::ShowPanel(FName Name)
{
    if (Panel == Name || ActiveMenu) { CloseMenu(); return; }
    if (auto* Hale = Cast<AExpeditionCharacter>(GetPawn())) Hale->Lower();
    Panel = Name;
    if(GetPawn())GetPawn()->DisableInput(this);
    bShowMouseCursor=bEnableClickEvents=true;
    FInputModeGameAndUI InputMode;
    InputMode.SetHideCursorDuringCapture(false);
    SetInputMode(InputMode);
    SetPause(true);
}
void AExpeditionPlayerController::Journal()
{
    if(!SceneActive(this) && Panel!="Title")ShowPanel("Journal");
}
void AExpeditionPlayerController::Order()
{
    if(Panel.IsNone())if(auto* Raid=GetWorld()->GetAuthGameMode<AExpeditionGameMode>())Raid->CommandSquad();
}
void AExpeditionPlayerController::BeginRaid()
{
    if (SceneActive(this))
    {
        GetWorld()->GetAuthGameMode<AExpeditionGameMode>()->FinishScene();
        return;
    }
    if(Panel.IsNone()){
        if(auto* Raid=GetWorld()->GetAuthGameMode<AExpeditionGameMode>())if(Raid->RaidOver)ShowPanel("Title");
        return;
    }
    if (Panel != "Title") return;
    if (auto* Raid = GetWorld()->GetAuthGameMode<AExpeditionGameMode>())
    {
        Raid->StartRaid();
        CloseMenu();
    }
}
void AExpeditionPlayerController::ExitGame()
{
    if (Panel == "Paused") ShowPanel("Title");
    else if (Panel == "Title") UKismetSystemLibrary::QuitGame(this,this,EQuitPreference::Quit,false);
}
void AExpeditionPlayerController::OpenPause()
{
    if (SceneActive(this)) return;
    if (Panel == "Title") return;
    if(auto* Raid=GetWorld()->GetAuthGameMode<AExpeditionGameMode>())
        if(Raid->RaidOver){ShowPanel("Title");return;}
    if (!Panel.IsNone()) CloseMenu();
    else if (PauseWidgetClass) ToggleMenu(PauseWidgetClass);
    else ShowPanel("Paused");
}
void AExpeditionPlayerController::OpenInventory()
{
    if (SceneActive(this)) return;
    if (Panel == "Title") return;
    if (InventoryWidgetClass) ToggleMenu(InventoryWidgetClass);
    else ShowPanel("Inventory");
}
void AExpeditionPlayerController::OpenMap()
{
    if (SceneActive(this)) return;
    if (Panel == "Title") return;
    if (MapWidgetClass) ToggleMenu(MapWidgetClass);
    else ShowPanel("Map");
}
void AExpeditionPlayerController::SaveManual()
{
    if (SceneActive(this)) return;
    if (Panel == "Title") return;
    if (auto* Raid = GetWorld()->GetAuthGameMode<AExpeditionGameMode>())
        Raid->Feedback = GetGameInstance<UExpeditionGameInstance>()->SaveCampaign(Cast<AExpeditionCharacter>(GetPawn()),0)
            ? TEXT("Manual save written") : TEXT("Save failed");
}
void AExpeditionPlayerController::LoadManual() { Restore(0); }
void AExpeditionPlayerController::LoadCheckpoint() { Restore(1); }
void AExpeditionPlayerController::Restore(int32 Slot)
{
    auto* Raid = GetWorld()->GetAuthGameMode<AExpeditionGameMode>();
    if (!Raid || SceneActive(this)) return;
    if (!GetGameInstance<UExpeditionGameInstance>()->LoadCampaign(Cast<AExpeditionCharacter>(GetPawn()),Slot))
    {
        Raid->Feedback = TEXT("No valid save in this slot");
        return;
    }
    Raid->SyncWorld();
    Raid->Feedback = TEXT("Progress restored");
    CloseMenu();
}
void AExpeditionPlayerController::Heal()
{
    auto* P = Cast<AExpeditionCharacter>(GetPawn());
    if (!P || P->Health >= 100 || Panel != "Inventory") return;
    if (int32* Count = P->Inventory.Find("Field dressing"); Count && *Count > 0)
    {
        P->RestoreHealth(35);
        if (--(*Count) == 0) P->Inventory.Remove("Field dressing");
    }
}
void AExpeditionPlayerController::Fullscreen()
{
    if (auto* Settings = UGameUserSettings::GetGameUserSettings())
    {
        Settings->SetFullscreenMode(Settings->GetFullscreenMode() == EWindowMode::Windowed ?
            EWindowMode::WindowedFullscreen : EWindowMode::Windowed);
        Settings->ApplySettings(false);
    }
}
