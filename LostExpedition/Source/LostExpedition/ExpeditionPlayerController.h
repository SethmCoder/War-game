#pragma once
#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "ExpeditionPlayerController.generated.h"
class UUserWidget;
UCLASS()
class LOSTEXPEDITION_API AExpeditionPlayerController : public APlayerController
{
    GENERATED_BODY()
public:
    FName Panel;
    FName ReturnPanel;
    FName OverlayParent;
    FName FocusedAction;
    void Back();
    void Activate(FName Id);
    void OpenTablet();
    void ShowTablet(FName Site);
    void LeaveTablet(bool Resume);
    void ReadFile(FName Key);
    FName DeskSite;
    FVector DeskOrigin=FVector::ZeroVector;
    bool AtDesk() const;
    bool bFromTablet=false,bWorldFile=false;
    void ZoomFile();
    void FlipFile();
    void AnalyzeFile();
    bool bTabletMap=false;
    TSharedPtr<SWidget> TabletView;
    void MoveFocus(int32 Step);
    int32 OptionIndex = 0;
    static constexpr int32 OptionCount = 14;
    float StickScale=1,ExposureBias=0;
    bool ShowHints=true,LargeCaptions=false,AltWheel=false;
    void ApplyWheelKey();
    float Sensitivity = 1.f;
    float Volume = 1.f;
    bool InvertPitch = false;
    bool Subtitles = true;
    bool SmoothCamera = true;
    void ContinueGame();
    void Options();
    void OptionUp();
    void OptionDown();
    void OptionLeft();
    void OptionRight();
    void ChangeOption(int32 Direction);
    FString OptionLabel(int32 Index) const;
    virtual void BeginPlay() override;
    void BeginRaid();
    void ExitGame();
    void SaveManual();
    void LoadManual();
    void LoadCheckpoint();
    void Restore(int32 Slot);
    void Heal();
    int32 Group=0, Row=0;
    TArray<FName> Rows;
    void SelectGroup(int32 Index);
    void SelectRow(int32 Index);
    void UseSelected();
    void UsePackItem(FName Key);
    void QuickWheel();
    void ResolveSlot(int32 Index);
    void MarkPosition();
    FName PendingItem;
    int32 Sector=0;
    void DropSelected();
    void CloseDocument();
    UPROPERTY(Transient) TObjectPtr<class UFieldReader> Reader;
    void Fullscreen();
    void ShowPanel(FName Name);
    void EvidenceKey(int Key);
    template<int Digit> void EvidenceDigit(){EvidenceKey(Digit);}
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
