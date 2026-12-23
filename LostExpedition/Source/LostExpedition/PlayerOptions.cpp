#include "ExpeditionPlayerController.h"
#include "ExpeditionGameInstance.h"
#include "FieldReader.h"
#include "PreferenceRules.h"
#include "ExpeditionGameMode.h"
#include "Engine/World.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/InputSettings.h"
#include "GameFramework/PlayerInput.h"
#include "Misc/ConfigCacheIni.h"

namespace
{
    constexpr auto Section = TEXT("LostExpedition.Preferences");
}

void AExpeditionPlayerController::BeginPlay()
{
    Super::BeginPlay();
    GConfig->GetFloat(Section,TEXT("StickScale"),StickScale,GGameUserSettingsIni);
    GConfig->GetFloat(Section,TEXT("ExposureBias"),ExposureBias,GGameUserSettingsIni);
    GConfig->GetBool(Section,TEXT("ShowHints"),ShowHints,GGameUserSettingsIni);
    GConfig->GetBool(Section,TEXT("LargeCaptions"),LargeCaptions,GGameUserSettingsIni);
    GConfig->GetBool(Section,TEXT("AltWheel"),AltWheel,GGameUserSettingsIni);
    StickScale=Preferences::Level(StickScale,0,2,30);
    ExposureBias=FMath::Clamp(ExposureBias,-2.f,2.f);
    ApplyWheelKey();
    GConfig->GetFloat(Section,TEXT("Sensitivity"),Sensitivity,GGameUserSettingsIni);
    GConfig->GetFloat(Section,TEXT("Volume"),Volume,GGameUserSettingsIni);
    GConfig->GetBool(Section,TEXT("InvertPitch"),InvertPitch,GGameUserSettingsIni);
    GConfig->GetBool(Section,TEXT("Subtitles"),Subtitles,GGameUserSettingsIni);
    GConfig->GetBool(Section,TEXT("SmoothCamera"),SmoothCamera,GGameUserSettingsIni);
    Sensitivity=Preferences::Level(Sensitivity,0,2,30);
    Volume=Preferences::Level(Volume,0,0,10);
}

void AExpeditionPlayerController::ContinueGame()
{
    if (Panel!="Title") return;
    const int32 Slot=GetGameInstance<UExpeditionGameInstance>()->LatestSlot(2);
    if (Slot>=0) Restore(Slot);
    else if (auto* Raid=GetWorld()->GetAuthGameMode<AExpeditionGameMode>())
        Raid->Feedback=TEXT("No valid save yet. Press Enter to start.");
}

void AExpeditionPlayerController::Options()
{
    if (Panel=="Settings") { Back(); return; }
    if (Panel!="Title" && Panel!="Paused") return;
    ReturnPanel=Panel;
    ShowPanel("Settings");
}

void AExpeditionPlayerController::OptionUp()
{
    if (Panel=="Wheel") { Sector=(Sector+5)%6; return; }
    if (Panel=="Title" || Panel=="Paused" || Panel=="Confirm" || Panel=="Board") { MoveFocus(-1); return; }
    if (Panel=="Document" && Reader) { Reader->Scroll(-145); return; }
    if (Panel=="Inventory") { SelectRow(Row-1); return; }
    if (Panel=="Settings") OptionIndex=(OptionIndex+OptionCount-1)%OptionCount;
}
void AExpeditionPlayerController::OptionDown()
{
    if (Panel=="Wheel") { Sector=(Sector+1)%6; return; }
    if (Panel=="Title" || Panel=="Paused" || Panel=="Confirm" || Panel=="Board") { MoveFocus(1); return; }
    if (Panel=="Document" && Reader) { Reader->Scroll(145); return; }
    if (Panel=="Inventory") { SelectRow(Row+1); return; }
    if (Panel=="Settings") OptionIndex=(OptionIndex+1)%OptionCount;
}
void AExpeditionPlayerController::OptionLeft()
{
    if (Panel=="Wheel") { Sector=(Sector+5)%6; return; }
    if (Panel=="Title" || Panel=="Paused" || Panel=="Confirm" || Panel=="Board") { MoveFocus(-1); return; }
    if (Panel=="Document" && Reader) { Reader->TurnPage(-1); return; }
    if (Panel=="Inventory") { SelectGroup(Group-1); return; }
    ChangeOption(-1);
}
void AExpeditionPlayerController::OptionRight()
{
    if (Panel=="Wheel") { Sector=(Sector+1)%6; return; }
    if (Panel=="Title" || Panel=="Paused" || Panel=="Confirm" || Panel=="Board") { MoveFocus(1); return; }
    if (Panel=="Document" && Reader) { Reader->TurnPage(1); return; }
    if (Panel=="Inventory") { SelectGroup(Group+1); return; }
    ChangeOption(1);
}

void AExpeditionPlayerController::ChangeOption(int32 Direction)
{
    auto* S=UGameUserSettings::GetGameUserSettings();
    if (!S || Panel!="Settings") return;
    switch (OptionIndex)
    {
        case 0: Sensitivity=Preferences::Level(Sensitivity,Direction,2,30); break;
        case 1: InvertPitch=!InvertPitch; break;
        case 2: SmoothCamera=!SmoothCamera; break;
        case 3: Volume=Preferences::Level(Volume,Direction,0,10); break;
        case 4: Subtitles=!Subtitles; break;
        case 5: S->SetVSyncEnabled(!S->IsVSyncEnabled()); break;
        case 6: S->SetFrameRateLimit(Preferences::Limit(S->GetFrameRateLimit(),Direction)); break;
        case 7: S->SetOverallScalabilityLevel(FMath::Clamp(S->GetOverallScalabilityLevel()+Direction,0,3)); break;
        case 8: Fullscreen(); break;
    }
    if (OptionIndex==9) StickScale=Preferences::Level(StickScale,Direction,2,30);
    if (OptionIndex==10) ExposureBias=FMath::Clamp(ExposureBias+.25f*Direction,-2.f,2.f);
    if (OptionIndex==11) ShowHints=!ShowHints;
    if (OptionIndex==12) LargeCaptions=!LargeCaptions;
    if (OptionIndex==13) { AltWheel=!AltWheel; ApplyWheelKey(); }
    if (OptionIndex>=5 && OptionIndex<=8)
    {
        if (OptionIndex<=7) S->ApplySettings(false);
        return;
    }
    GConfig->SetFloat(Section,TEXT("Sensitivity"),Sensitivity,GGameUserSettingsIni);
    GConfig->SetFloat(Section,TEXT("Volume"),Volume,GGameUserSettingsIni);
    GConfig->SetBool(Section,TEXT("InvertPitch"),InvertPitch,GGameUserSettingsIni);
    GConfig->SetBool(Section,TEXT("Subtitles"),Subtitles,GGameUserSettingsIni);
    GConfig->SetBool(Section,TEXT("SmoothCamera"),SmoothCamera,GGameUserSettingsIni);
    GConfig->SetFloat(Section,TEXT("StickScale"),StickScale,GGameUserSettingsIni);
    GConfig->SetFloat(Section,TEXT("ExposureBias"),ExposureBias,GGameUserSettingsIni);
    GConfig->SetBool(Section,TEXT("ShowHints"),ShowHints,GGameUserSettingsIni);
    GConfig->SetBool(Section,TEXT("LargeCaptions"),LargeCaptions,GGameUserSettingsIni);
    GConfig->SetBool(Section,TEXT("AltWheel"),AltWheel,GGameUserSettingsIni);
    GConfig->Flush(false,GGameUserSettingsIni);
}

FString AExpeditionPlayerController::OptionLabel(int32 Index) const
{
    auto* S=UGameUserSettings::GetGameUserSettings();
    if (!S) return FString();
    auto Toggle=[](bool Value) { return Value ? TEXT("On") : TEXT("Off"); };
    const TCHAR* Levels[]={TEXT("Low"),TEXT("Medium"),TEXT("High"),TEXT("Epic")};
    const int32 Quality=S->GetOverallScalabilityLevel();
    switch (Index)
    {
        case 0: return FString::Printf(TEXT("Mouse sensitivity      %.1f"),Sensitivity);
        case 1: return FString::Printf(TEXT("Invert vertical look      %s"),Toggle(InvertPitch));
        case 2: return FString::Printf(TEXT("Camera smoothing      %s"),Toggle(SmoothCamera));
        case 3: return FString::Printf(TEXT("Effects volume      %.0f%%"),Volume*100);
        case 4: return FString::Printf(TEXT("Cinematic subtitles      %s"),Toggle(Subtitles));
        case 5: return FString::Printf(TEXT("Vertical sync      %s"),Toggle(S->IsVSyncEnabled()));
        case 6: return S->GetFrameRateLimit()>0 ? FString::Printf(TEXT("Frame limit      %.0f FPS"),S->GetFrameRateLimit()) : FString(TEXT("Frame limit      Unlimited"));
        case 7: return FString::Printf(TEXT("Graphics      %s"),Quality>=0 && Quality<4 ? Levels[Quality] : TEXT("Custom"));
        case 9: return FString::Printf(TEXT("Controller sensitivity      %.1f"),StickScale);
        case 10: return FString::Printf(TEXT("Field exposure      %+.2f EV"),ExposureBias);
        case 11: return FString::Printf(TEXT("HUD hints      %s"),Toggle(ShowHints));
        case 12: return FString::Printf(TEXT("Large captions      %s"),Toggle(LargeCaptions));
        case 13: return AltWheel ? TEXT("Quick wheel key      F2") : TEXT("Quick wheel key      V");
        default: return S->GetFullscreenMode()==EWindowMode::Windowed ? TEXT("Display      Windowed") :
            S->GetFullscreenMode()==EWindowMode::WindowedFullscreen ? TEXT("Display      Borderless") : TEXT("Display      Full screen");
    }
}

void AExpeditionPlayerController::ApplyWheelKey()
{
    auto* Inputs=UInputSettings::GetInputSettings();
    TArray<FInputActionKeyMapping> Keys;
    Inputs->GetActionMappingByName("QuickWheel",Keys);
    for (const auto& Key:Keys)
        if (Key.Key==EKeys::V || Key.Key==EKeys::F2) Inputs->RemoveActionMapping(Key,false);
    Inputs->AddActionMapping(FInputActionKeyMapping("QuickWheel",AltWheel ? EKeys::F2 : EKeys::V),false);
    Inputs->ForceRebuildKeymaps();
}
