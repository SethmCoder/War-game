#pragma once
#include "CoreMinimal.h"
#include "VaultPuzzle.h"
#include "GameFramework/PlayerController.h"
#include "ExpeditionPlayerController.generated.h"
class UUserWidget;
UCLASS()
class LOSTEXPEDITION_API AExpeditionPlayerController : public APlayerController
{
    GENERATED_BODY()
public:
    FName Panel;
    TideVault::Entry VaultEntry;
    FString VaultMessage;
    void Keypad(int Key);
    template<int Key> void PressDigit(){Keypad(Key);}
    void Journal();
    void Order();
    void BeginRaid();
    void ExitGame();
    void SaveManual();
    void LoadManual();
    void LoadCheckpoint();
    void Restore(int32 Slot);
    void Heal();
    void Fullscreen();
    void ShowPanel(FName Name);
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="UI") TSubclassOf<UUserWidget> PauseWidgetClass;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="UI") TSubclassOf<UUserWidget> InventoryWidgetClass;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="UI") TSubclassOf<UUserWidget> MapWidgetClass;
    UFUNCTION(BlueprintCallable, Category="UI") void CloseMenu();
    UFUNCTION(BlueprintCallable, Category="UI") void OpenPause();
    UFUNCTION(BlueprintCallable, Category="UI") void OpenInventory();
    UFUNCTION(BlueprintCallable, Category="UI") void OpenMap();
protected:
    virtual void SetupInputComponent() override;
private:
    UPROPERTY(Transient) TObjectPtr<UUserWidget> ActiveMenu;
    void ToggleMenu(TSubclassOf<UUserWidget> WidgetClass);
};
