#include "Engine/TextureRenderTarget2D.h"
#include "FieldInquiry.h"
#include "ExpeditionHUD.h"
#include "ExpeditionCharacter.h"
#include "ArchiveGuard.h"
#include "ExpeditionPlayerController.h"
#include "ExpeditionGameMode.h"
#include "ExpeditionInteractable.h"
#include "FieldCatalog.h"
#include "FieldOps.h"
#include "ExpeditionGameInstance.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"

void AExpeditionHUD::NotifyHitBoxClick(FName BoxName)
{
    Super::NotifyHitBoxClick(BoxName);
    auto* PC=Cast<AExpeditionPlayerController>(GetOwningPlayerController());
    if (!PC || PC->Panel.IsNone()) return;
    if(PC->Panel=="Inquiry" && BoxName.ToString().StartsWith(TEXT("Proof")))
    {
        PC->EvidenceKey(FCString::Atoi(*BoxName.ToString().Mid(5)));
        return;
    }
    PC->Activate(BoxName);
}

void AExpeditionHUD::DrawHUD()
{
    auto* PC = Cast<AExpeditionPlayerController>(GetOwningPlayerController());
    auto* Player = PC ? Cast<AExpeditionCharacter>(PC->GetPawn()) : nullptr;
    auto* Raid = GetWorld()->GetAuthGameMode<AExpeditionGameMode>();
    if (!Player || !Raid || !Canvas) return;
    const float W = Canvas->SizeX, H = Canvas->SizeY;
    if (W<=0 || H<=0) return;
    const float S = FMath::Min(W/1280.f,H/720.f);
    const float PadX=PC->Panel.IsNone() ? 0 : (W-1280*S)*.5f;
    const float PadY=PC->Panel.IsNone() ? 0 : (H-720*S)*.5f;
    const FLinearColor Ink(.01,.024,.025,.88), Paper(.9,.95,.89), Gold(1,.68,.18);
    auto Text = [&](FString Value, float X, float Y, float Size = 1.4f)
    {
        DrawText(Value,Paper,PadX+X*S,PadY+Y*S,nullptr,Size*S);
    };
    auto FitText=[&](const FString& Line,float X,float Y,float Width,float Size,FLinearColor Color)
    {
        float Measured=0,Height=0;
        GetTextSize(Line,Measured,Height,nullptr,Size*S);
        const float Fit=FMath::Min(1.f,Width*S/FMath::Max(1.f,Measured));
        DrawText(Line,Color,PadX+X*S,PadY+Y*S,nullptr,Size*S*Fit);
    };
    if (Raid->InScene())
    {
        DrawRect(FLinearColor::Black,0,0,W,80*S);
        DrawRect(FLinearColor::Black,0,H-80*S,W,80*S);
        if (PC->Subtitles || Raid->RecallIndex>=0) FitText(Raid->Subtitle,60,H/S-52,W/S-120,PC->LargeCaptions ? 1.85 : 1.32,Paper);
        if(Raid->RecallIndex>=0)
        {
            const auto& Memory=History::Entries[Raid->RecallIndex];
            FitText(UTF8_TO_TCHAR(Memory.Title),42,30,410,1.2,Gold);
            const bool Inspect=!History::CanAdvance(Raid->RecallIndex,Raid->RecallBeat,Raid->MemoryEye.X,Raid->MemoryEye.Y);
            if(History::Format(Raid->RecallIndex)==History::Kind::Playable && Raid->RecallBeat>0)
            {
                const bool Collect=Raid->RecallBeat==1;
                const TCHAR* Prompt=Inspect ? (Collect ? TEXT("WASD    Move forward and right    /    ") : TEXT("WASD    Move forward and left    /    ")) : TEXT("Enter    ");
                const char* Action=Collect ? History::Detail(Raid->RecallIndex) : History::ReturnAction(Raid->RecallIndex);
                FitText(FString(Prompt)+UTF8_TO_TCHAR(Action),W/S-705,30,670,1.1,Paper);
            }
            else FitText(
                Raid->RecallBeat==1 && !Raid->Reviewing ? TEXT("Left / Right    Choose focus       Enter    Continue") :
                TEXT("Enter    Continue"),W/S-620,30,590,1.1,Paper);
        }
        else Text(TEXT("Enter    Skip"),W/S-160,32,1.1);
        return;
    }
    const auto& Records=PC->GetGameInstance<UExpeditionGameInstance>()->Records;
    const FVector Here = Player->GetActorLocation();
    #include "DeskHUD.inl"
    const FVector Goal = Raid->Target();
    const auto Route=Raid->Passage();
    const bool AtSea=Route.Zone!=SeaRoute::Port;
    if (PC->Panel != NAME_None)
    {
        if (PC->Panel!="Wheel") DrawRect(Ink,0,0,W,H);
        float MouseX=-1,MouseY=-1;
        PC->GetMousePosition(MouseX,MouseY);
        MouseX-=PadX;
        MouseY-=PadY;
        auto PanelRect=[&](FLinearColor Color,float X,float Y,float DX,float DY)
        {
            DrawRect(Color,PadX+X,PadY+Y,DX,DY);
        };
        auto Button=[&](FName Id,FString Label,float X,float Y,float Width)
        {
            const bool Over=MouseX>=X*S && MouseX<=(X+Width)*S && MouseY>=Y*S && MouseY<=(Y+38)*S;
            AddHitBox(FVector2D(PadX+X*S,PadY+Y*S),FVector2D(Width*S,38*S),Id,true);
            const bool Focus=PC->FocusedAction==Id;
            const bool Pressed=Over && PC->IsInputKeyDown(EKeys::LeftMouseButton);
            if (Over || Focus) PanelRect(FLinearColor(.85,.61,.16,Pressed ? .39f : Over ? .17f : .08f),X*S,Y*S,Width*S,38*S);
            if (Focus && !Pressed) PanelRect(Gold,X*S,Y*S,2*S,38*S);
            FitText(Label,X+9,Y+6,Width-18,1.36f,Over ? Gold : Paper);
        };
        if (PC->Panel=="Wheel")
        {
            PanelRect(Ink,485*S,300*S,310*S,117*S);
            FitText(PC->PendingItem.IsNone() ? TEXT("QUICK ACCESS") : TEXT("ASSIGN    /    ")+PC->PendingItem.ToString(),508,318,272,1.3,Gold);
            FitText(PC->PendingItem.IsNone() ? TEXT("Arrows    Select     Enter    Use") : TEXT("Select the same slot to clear"),508,355,266,1.08,Paper);
            for (int i=0;i<6;++i)
            {
                const double A=i*PI/3;
                const float X=640+304*FMath::Sin(A),Y=360-194*FMath::Cos(A);
                const FName Key=Records.Quick.FindRef(i);
                const int Qty=Player->Inventory.FindRef(Key);
                const FName Id(*FString::Printf(TEXT("Sector%d"),i));
                const FLinearColor Accent=i==PC->Sector ? Gold : Paper;
                DrawLine(PadX+(640+(X-640)*.56)*S,PadY+(360+(Y-360)*.56)*S,PadX+X*S,PadY+Y*S,Accent,S*2);
                PanelRect(Ink,(X-108)*S,(Y-28)*S,216*S,62*S);
                PanelRect(Accent,(X-108)*S,(Y-28)*S,216*S,3*S);
                Button(Id,Key.IsNone() ? TEXT("Unassigned") : Key.ToString(),X-104,Y-24,208);
                FitText(Key.IsNone() ? TEXT("Assign from inventory") : Qty ? FString::Printf(TEXT("Available    %d"),Qty) : TEXT("Unavailable"),
                    X-95,Y+11,189,.95,Accent);
            }
            Button("Back",TEXT("Back"),560,596,160);
            return;
        }
        if (PC->Panel=="Tablet") return;
        if (PC->Panel=="Board")
        {
            Text(TEXT("AEGIS    /    INTELLIGENCE BOARD"),105,80,2.25f);
            Text(TEXT("01    DEAD CALM      /      PATROL VESSEL"),106,139,1.1f);
            PanelRect(FLinearColor(.052,.112,.124),105*S,209*S,455*S,151*S);
            PanelRect(FLinearColor(.052,.112,.124),710*S,209*S,455*S,151*S);
            Text(Route.Freight ? TEXT("Night manifest") : TEXT("Civilian freight    /    Missing"),129,227);
            Text(Route.Terminal ? TEXT("Berth log") : TEXT("Naval freight    /    Missing"),734,227);
            if (Route.Freight)
            {
                Text(TEXT("02.10    C-12    Market produce"),129,280,1.2f);
                Text(TEXT("02.40    K-47    Clinic refrigeration"),129,315,1.2f);
            }
            if (Route.Terminal)
            {
                Text(TEXT("02.40    K-47    Military optics"),734,280,1.2f);
                Text(TEXT("03.20    V-09    Patrol engines"),734,315,1.2f);
            }
            if (Route.Linked)
            {
                DrawLine(PadX+560*S,PadY+324*S,PadX+710*S,PadY+289*S,Gold,3*S);
                Text(TEXT("K-47 confirmed    /    Public dispatch routes military freight."),107,414);
                Text(TEXT("NEXT LEAD    /    Central Hub transit administration"),107,471);
            }
            else if (Route.CanLink())
            {
                Text(TEXT("Which dispatch carries both civilian and military cargo?"),106,406);
                Button("Civil",TEXT("Link C-12"),105,462,209);
                Button("Shared",TEXT("Link K-47"),361,462,209);
            }
            else Text(Raid->Objective(),106,410);
            FitText(Raid->Feedback,106,540,1050,1.16f,Gold);
            Button("Records",TEXT("Intelligence and storage"),755,618,372);
            Button("Back",TEXT("Esc    Return to deck"),105,618,280);
            return;
        }
        if (PC->Panel=="Confirm")
        {
            Text(TEXT("Return to title?"),120,175,2.6f);
            Text(TEXT("You have unsaved progress."),120,240);
            Button("Back",TEXT("Esc    Cancel"),112,314,360);
            Button("SaveExit",TEXT("Save and return"),112,366,360);
            Button("Discard",TEXT("Return without saving"),112,418,360);
            Text(Raid->Feedback,120,520,1.1f);
            return;
        }
        if (PC->Panel == "Title")
        {
            Text(TEXT("THE LOST EXPEDITION"),120,150,3.4);
            Text(TEXT("OPENING PROLOGUE    /    OPERATION BLACK TIDE"),120,225);
            PanelRect(Gold,120*S,271*S,48*S,3*S);
            Button("Continue",TEXT("C       Continue"),111,293,290);
            Button("Play",TEXT("Enter    New Game"),111,337,290);
            Button("Checkpoint",TEXT("F8    Load checkpoint"),111,381,230);
            Button("Manual",TEXT("F9    Load manual save"),380,381,280);
            Button("Settings",TEXT("F1    Settings"),111,425,215);
            Button("Display",TEXT("F11    Fullscreen"),380,425,245);
            FitText(TEXT("PART 2    /    AEGIS: THE FLOATING CITY"),762,262,418,1.22f,Gold);
            Button("DeadCalm",TEXT("Start Dead Calm"),753,294,370);
            Button("SeaResume",TEXT("Resume chapter"),753,338,370);
            FitText(TEXT("Chapter saves are separate from the campaign."),762,399,402,1.08f,Paper);
            Button("Namarra",TEXT("Start Part 1   /   Namarra"),753,441,395);
            FitText(TEXT("Starts at the briefing and writes a checkpoint."),762,496,405,1.0f,Paper);
            Button("Leave",TEXT("Q    Exit game"),111,469,210);
            Text(Raid->Feedback,120,560,1.15);
            return;
        }
        if (PC->Panel=="Settings")
        {
            Text(TEXT("SETTINGS"),120,72,2.3f);
            const int32 Start=PC->OptionIndex<8 ? 0 : 8;
            Button("SettingsPage",Start ? TEXT("Page 2 / 2") : TEXT("Page 1 / 2"),460,73,186);
            for (int32 I=Start;I<FMath::Min(Start+8,PC->OptionCount);++I)
            {
                if (I==PC->OptionIndex) PanelRect(Gold,110*S,(153+(I-Start)*47)*S,5*S,26*S);
                Text(PC->OptionLabel(I),140,152+(I-Start)*47);
                for (int32 Step : {-1,1})
                    Button(FName(*FString::Printf(TEXT("Adjust_%d_%d"),I,Step)),
                        Step<0 ? TEXT("<") : TEXT(">"),655+Step*26,146+(I-Start)*47,42);
            }
            Text(TEXT("Up / Down    Select       Left / Right    Adjust"),120,630);
            Button("Back",TEXT("Esc    Back"),650,624,170);
            return;
        }
        if (PC->Panel=="Document")
        {
            FitText(Raid->Feedback,110,581,790,1.02f,Paper);
            Button("Analyze",TEXT("B    Analyze"),928,574,168);
            Button("Back",PC->bWorldFile ? TEXT("Esc    Close") : PC->bFromTablet ? TEXT("Esc    Archive") : TEXT("Esc    Inventory"),100,627,210);
            Button("Previous",TEXT("< Sheet"),326,627,120);
            Button("Next",TEXT("Sheet >"),450,627,120);
            Button("ScrollUp",TEXT("Up"),574,627,80);
            Button("ScrollDown",TEXT("Down"),660,627,96);
            Button("Zoom",TEXT("Z    Zoom"),770,627,145);
            Button("Flip",TEXT("Y    Rotate"),928,627,168);
            return;
        }
        const auto& Done=PC->GetGameInstance<UExpeditionGameInstance>()->CompletedObjectives;
        const FString Chapter = Done.Contains("NE.Search") ? TEXT("FIND OUT WHAT HAPPENED") :
            Done.Contains("NE.Preparing") ? TEXT("EXPEDITION STAGING") : Route.Linked ? PC->GetGameInstance<UExpeditionGameInstance>()->CampaignTitle().ToUpper() : AtSea ? (Route.Zone==SeaRoute::Glass ? TEXT("GLASS FACILITY") :
            Route.Zone==SeaRoute::Graycap ? TEXT("GRAYCAP AIRFIELD") : Route.Zone==SeaRoute::Blackwater ? TEXT("BLACKWATER") : TEXT("AEGIS   /   DEAD CALM")) : Raid->PortOpen && Here.X-Raid->RegionOrigin().X>6350 ? TEXT("PORT KESTREL") : Raid->AtFort ? TEXT("FORT ARDENT") : Raid->RaidOver ? TEXT("WHITE RAIN") : TEXT("BLACK TIDE");
        Text(Chapter+TEXT("    /    ")+PC->Panel.ToString().ToUpper(),100,70,2);
        Button("Back",PC->bTabletMap || (PC->Panel!="Paused" && PC->OverlayParent=="Paused") ? TEXT("Esc    Back") : TEXT("Esc    Resume"),91,633,180);
        if (PC->Panel == "Inventory")
        {
            Text(FString::Printf(TEXT("LOAD   %.1f / %.1f kg"),Player->LoadUnits()*.5,Pack::Capacity*.5),949,83,1.2f);
            for (int I=0;I<Pack::Count;++I)
            {
                const float X=100+I*155;
                Button(FName(*FString::Printf(TEXT("Group%d"),I)),UTF8_TO_TCHAR(Pack::Groups[I]),X,133,149);
                if (PC->Group==I) PanelRect(Gold,X*S,174*S,143*S,2*S);
            }
            PanelRect(FLinearColor(.04,.053,.059),100*S,196*S,430*S,346*S);
            PanelRect(FLinearColor(.068,.085,.09),550*S,196*S,630*S,346*S);
            const int First=FMath::Max(0,PC->Row-6);
            for (int I=First;I<FMath::Min(First+7,PC->Rows.Num());++I)
            {
                const float Y=212+43*(I-First);
                if (PC->Row==I) PanelRect(Gold,107*S,Y*S,4*S,36*S);
                Button(FName(*FString::Printf(TEXT("Row%d"),I)),PC->Rows[I].ToString(),116,Y,400);
            }
            if (!PC->Rows.IsValidIndex(PC->Row)) Text(TEXT("No items in this category"),128,230);
            else
            {
                const FName Key=PC->Rows[PC->Row];
                const auto& Entry=Pack::Find(TCHAR_TO_UTF8(*Key.ToString()));
                Text(Key.ToString(),584,224,1.9f);
                Text(FString::Printf(TEXT("Quantity    %d     %s"),Key=="Reserve rounds" ? Player->Gun.Spare : Player->Inventory.FindRef(Key),
                    Key==Player->EquippedWeapon || Key==Player->EquippedGear ? TEXT("EQUIPPED") : TEXT("")),584,279);
                if (Pack::Critical(Entry.Name)) Text(TEXT("MISSION CRITICAL"),941,279,1.05f);
                FitText(UTF8_TO_TCHAR(Entry.Summary),584,329,558,1.13f,Paper);
                if (Entry.Group==Pack::Weapons)
                    Text(FString::Printf(TEXT("Condition   %d%%      Weight   %.1f kg"),Records.Quality(Key),Pack::Units(Entry.Name)*.5),584,420,1.08f);
                else Text(FString::Printf(TEXT("Stack weight   %.1f kg"),.5*(Key=="Reserve rounds" ? Pack::AmmoUnits(Player->Gun.Spare) : Pack::Units(Entry.Name)*Player->Inventory.FindRef(Key))),584,420,1.08f);
                if (Key=="Carbine") Text(FString::Printf(TEXT("Magazine   %d     Reserve   %d"),Player->Gun.Loaded,Player->Gun.Spare),584,385);
                if (FieldOps::Droppable(Entry.Name) && Key!=Player->EquippedGear)
                    Button("DropSelected",TEXT("G    Drop"),929,467,170);
                if (Entry.Action!=Pack::Inspect && Entry.Action!=Pack::Read)
                    Button("QuickWheel",PC->AltWheel ? TEXT("F2    Assign") : TEXT("V    Assign"),750,554,200);
                if (Entry.Action!=Pack::Inspect)
                    Button("UseItem",Entry.Action==Pack::Read ? TEXT("Enter    Read document") :
                        Entry.Action==Pack::Wear ? (Player->EquippedGear==Key ? TEXT("Enter    Unequip") : TEXT("Enter    Equip")) :
                        Entry.Action==Pack::Equip ? (Key==Player->EquippedWeapon ? TEXT("Enter    Stow") : TEXT("Enter    Equip")) :
                        Entry.Action==Pack::Eat ? TEXT("Enter    Consume") : TEXT("Enter    Apply dressing"),575,467,322);
            }
            FitText(Raid->Feedback,100,565,594,1.08f,Paper);
            Text(TEXT("Left / Right    Category      Up / Down    Item"),330,640,1.18f);
            if (Player->Inventory.Contains("Field dressing")) Button("Dress",TEXT("H    Heal"),1000,632,154);
        }
        else if (PC->Panel == "Map")
        {
            DrawLocalMap(Raid,Here,Goal,S,PadX,PadY);
            if (Raid->HasSignal(Here)) Button("MarkPosition",TEXT("Mark here / clear nearby"),607,70,359);
            else Text(TEXT("GPS unavailable"),787,76,1.13f);
            Text(Raid->Feedback,300,669,1.02f);
        }
        else
        {
            Text(Raid->Objective(),100,150);
            Button("Pack",TEXT("Tab    Inventory"),91,220,180);
            Button("Map",TEXT("M    Local plan"),290,220,180);
            Button("Settings",TEXT("F1    Settings"),490,220,180);
            Button("Display",TEXT("F11    Fullscreen"),690,220,195);
            Button("Save",TEXT("F5    Save"),91,270,180);
            Button("Manual",TEXT("F9    Load manual save"),290,270,255);
            Button("Checkpoint",TEXT("F8    Load checkpoint"),560,270,250);
            Button("Leave",TEXT("Q    Return to title"),300,633,230);
            Text(TEXT("WASD    Move       Shift    Sprint       Ctrl    Crouch       Space    Jump"),100,370);
            Text(TEXT("Mouse    Look       Wheel    Zoom       E    Interact       Alt    Dodge       Middle mouse    Melee lock"),100,420,1.16f);
            if (Route.Linked)
            {
                Text(TEXT("X    Switch weapon      Right mouse    Aim or guard      Left mouse    Fire, cut or jab      R    Reload"),100,465,1.14f);
                if (Route.Zone==SeaRoute::Desert)
                    Text(TEXT("T   Tablet     M   Map     Aircraft   B battery, G engine, W/S power, arrows pitch, Space brake"),100,505,1.12f);
                else if (Route.Zone==SeaRoute::Complex)
                    Text(TEXT("P    Camera      Left mouse    Photograph      T    Tablet and team radio      M    Survey"),100,505,1.14f);
                else Text(TEXT("F    Cross hold or follow      Shift + F    Send to ground in view      P    Photograph      T    Tablet"),100,505,1.14f);
            }
            else if (Raid->AtFort || AtSea)
            {
                Text(TEXT("I / J / L / K    Down / Left / Right / Up       U / O / N / comma    Diagonals"),100,465);
                Text(TEXT("Right mouse    Guard or time a parry       Left mouse    Cut"),100,505);
            }
            else
            {
                Text(TEXT("Right mouse    Aim       Left mouse    Fire       R    Reload"),100,465);
                Text(TEXT("F    Hold or follow during raid"),100,505);
            }
            Text(Raid->Feedback,100,550);
        }
        return;
    }
    if(Raid->DrivingAid)
    {
        DrawRect(Ink,0,0,W,60*S);
        const auto& Run=Raid->AidRun;
        FitText(FString::Printf(TEXT("CLINIC    W drive    A/D steer    Space brake    Backspace cancel    /    %.1f m ahead    %.1f m left    Stop between amber rails"),
            (Run.X-400800)/100.,(6100-Run.Y)/100.),20,18,W/S-40,1.25,Gold);
        return;
    }
    if (Raid->InAircraft)
    {
        DrawRect(Ink,0,0,W,60*S);
        FitText(Raid->Instruments(),24,18,W/S-48,1.4,Gold);
        DrawRect(Ink,0,H-54*S,W,54*S);
        FitText(TEXT("W/S power     A/D turn     Up/Down pitch     Space brake     C camera     G ignition     Backspace abort     Esc pause"),
            24,H/S-37,W/S-48,1.24,Paper);
        return;
    }
    if (Player->HitFlash>0)
    {
        const FLinearColor Crimson(.7f,.035f,.018f,Player->HitFlash*1.65f);
        DrawRect(Crimson,0,0,W,8*S);
        DrawRect(Crimson,0,H-8*S,W,8*S);
        DrawRect(Crimson,0,0,8*S,H);
        DrawRect(Crimson,W-8*S,0,8*S,H);
    }
    if (Player->Locked.IsValid())
    {
        const FVector P=Project(Player->Locked->GetActorLocation()+FVector(0,0,115));
        if (P.Z>0)
        {
            DrawRect(Gold,P.X-10*S,P.Y,20*S,2*S);
            DrawRect(Gold,P.X-S,P.Y-5*S,2*S,12*S);
        }
    }
    DrawRect(Ink,20*S,20*S,350*S,65*S);
    if (Player->Portrait)
        DrawTexture(Player->Portrait,304*S,21*S,63*S,63*S,0,0,1,1,FLinearColor::White,BLEND_Opaque);
    auto Meter=[&](const TCHAR* Label,float Y,float Value,FLinearColor Tint)
    {
        Text(Label,31,Y-5,1.f);
        DrawRect(FLinearColor(.16,.18,.18),96*S,Y*S,190*S,10*S);
        DrawRect(Tint,96*S,Y*S,1.9f*S*FMath::Clamp(Value,0.f,100.f),10*S);
    };
    Meter(TEXT("Health"),35,Player->Health,FLinearColor(.78,.18,.13));
    Meter(TEXT("Stamina"),60,Player->Stamina,Player->Stamina<Player->Evasion.Cost ? Gold : FLinearColor(.36,.68,.32));
    const FString StatusLine=FString::Printf(TEXT("%s%s%s%s"),Records.Bleed>1.5f ? TEXT("HEAVY BLEED   ") : Records.Bleed>0 ? TEXT("BLEED   ") : TEXT(""),
        Records.Burn>0 ? TEXT("BURN   ") : TEXT(""), Records.Fracture>0 ? TEXT("FRACTURE   ") : TEXT(""),Records.Water<20 ? TEXT("THIRST") : TEXT(""));
    FitText(StatusLine,28,119,350,1.15,Gold);
    FitText(FString::Printf(TEXT("Water   %.0f%%"),Records.Water),180,91,110,1,Paper);
    const int Bearing=(FMath::RoundToInt(PC->GetControlRotation().Yaw)+360)%360;
    const bool Fix=Raid->HasSignal(Here);
    FString Course=FString::Printf(TEXT("%03d°   %s"),Bearing,Fix ? TEXT("GPS") : TEXT("NO FIX"));
    if (const auto* Mark=Records.Marks.Find(Raid->MapSheet()); Fix && Mark)
        Course+=FString::Printf(TEXT("    Flag %03d°   %.0f m"),(360+FMath::RoundToInt((*Mark-Here).Rotation().Yaw))%360,FVector::Dist2D(*Mark,Here)/100);
    FitText(Course,W/S*.5f-121,27,238,1.12,Paper);
    if (Player->Viewfinder)
    {
        for (int i:{-1,1}) for (int j:{-1,1})
        {
            const float X=W*.5f+i*216*S,Y=H*.5f+j*122*S;
            DrawLine(X,Y,X-i*36*S,Y,Paper,2*S);
            DrawLine(X,Y,X,Y-j*36*S,Paper,2*S);
        }
        FitText(FString::Printf(TEXT("FIELD CAMERA   %.0f°    Wheel zoom    Fire capture    P close"),Player->Focal),W/S*.5f-216,H/S*.5f-159,432,1.1,Gold);
    }
    if (Player->Exhausted) Text(TEXT("Exhausted"),30,93,1.08f);
    DrawRect(Ink,W-470*S,20*S,450*S,56*S);
    const auto* CaseState=PC->GetGameInstance<UExpeditionGameInstance>();
    const auto* Lead=FieldInquiry::Lookup(Raid->Inquiry.Current);
    if(CaseState->CampaignPart()==0 || Raid->InAircraft || Raid->DrivingAid || CaseState->Records.Helming)
        FitText(Raid->Objective(),W/S-456,28,420,1.25,Paper);
    else if(Lead && Lead->Id/100==CaseState->CampaignPart() && !FExpeditionDesk::Solved(CaseState->CompletedObjectives,Lead->Id))
        FitText(UTF8_TO_TCHAR(Lead->Name),W/S-456,28,420,1.25,Paper);
    else FitText(TEXT("FIELD INVESTIGATION"),W/S-456,28,420,1.15,Paper);
    if (!Raid->Front.Title.IsEmpty())
    {
        DrawRect(Ink,W-470*S,76*S,450*S,27*S);
        FitText(Raid->Front.Title,W/S-456,52,420,1.1,Gold);
        FitText(Raid->Front.Hint,W/S-456,76,420,1.08,Paper);
    }
    else if (PC->ShowHints) Text(TEXT("T    Field tablet       M    Map"),W/S-456,52,1.1);
    DrawRect(Paper,W*.5f-2*S,H*.5f-2*S,4*S,4*S);
    if (Player->bAiming)
        for (int Side : {-1,1}) DrawRect(Paper,W*.5f+(Side*10-3)*S,H*.5f-S,6*S,2*S);
    FExpeditionPrompt Prompt;
    if (Player->FocusPrompt(Prompt))
    {
        const float Top=H*.5f+30*S;
        const FString Hint=Prompt.bAvailable ? Prompt.Description.ToString() : Prompt.Reason.ToString();
        DrawRect(Ink,W*.5f-205*S,Top,410*S,(Hint.IsEmpty() ? 66 : 94)*S);
        auto Center=[&](const FString& Line,float Y,float Size,FLinearColor Color)
        {
            float Width=0,Height=0;
            GetTextSize(Line,Width,Height,nullptr,Size*S);
            const float Fit=FMath::Min(1.f,390*S/FMath::Max(1.f,Width));
            DrawText(Line,Color,(W-Width*Fit)*.5f,Top+Y*S,nullptr,Size*S*Fit);
        };
        Center(FString::Printf(TEXT("[%s]  %s"),*Prompt.Key.ToString(),*Prompt.Action.ToString()),7,1.35f,
            Prompt.bAvailable ? Gold : FLinearColor(.65,.65,.65));
        Center(Prompt.DisplayName.ToString(),35,1.25f,Paper);
        if (!Hint.IsEmpty()) Center(Hint,62,1.1f,Gold);
    }
    if (Raid->Exposure > 0)
        DrawRect(Gold,W/2-100*S,H*.35f,200*S*Raid->Exposure,6*S);
    if (!Raid->Notice.IsEmpty()) FitText(Raid->Notice,28,H/S-86,W/S-410,1.18f,Paper);
    if (!Raid->Feedback.IsEmpty())
    {
        const float Size=Raid->Feedback.Len()>76 ? 1.05f : 1.24f;
        FitText(Raid->Feedback,28,H/S-55,W/S-410,Size,Paper);
    }
    if (Raid->UnderAim || Raid->Sight.Detected || Raid->Sight.LostTime>0 || Raid->Suspicion>.04f)
    {
        const FString Cue=Raid->UnderAim ? ((Raid->AtFort || AtSea) ? TEXT("GUARD NOW") : TEXT("IN SIGHTS")) :
            Raid->Sight.Detected ? TEXT("DETECTED") : Raid->Sight.LostTime>0 ? TEXT("SIGHT BROKEN") : TEXT("SUSPICIOUS");
        FitText(Cue,W/S*.5f-60,H/S*.27f,144,1.07f,Raid->Sight.Detected ? Gold : Paper);
        DrawRect(Ink,W*.5f-69*S,H*.315f,138*S,4*S);
        DrawRect(Gold,W*.5f-69*S,H*.315f,138*S*Raid->Suspicion,4*S);
    }
    const float X=W/S-350,Y=H/S-89;
    DrawRect(Ink,(X-12)*S,(Y-8)*S,340*S,72*S);
    FString Status;
    if (Player->EquippedWeapon=="Carbine")
    {
        const auto& Gun=Player->Gun;
        FitText(FString::Printf(TEXT("Carbine     %02d loaded    /    %d reserve"),Gun.Loaded,Gun.Spare),X,Y,309,1.25f,Paper);
        Status=Gun.Reloading ? TEXT("Reloading") : !Gun.Loaded ?
            (Gun.Spare ? TEXT("Magazine empty    /    R to reload") : TEXT("Out of ammunition")) :
            Player->bAiming ? TEXT("Aiming") : TEXT("Ready");
        if (Gun.Reloading) DrawRect(Gold,X*S,(Y+54)*S,302*S*(1-Gun.Delay/Gun.ReloadTime),3*S);
    }
    else if (Player->EquippedWeapon=="Machete")
    {
        const auto& Blade=Player->Blade;
        FitText(TEXT("Machete"),X,Y,300,1.26f,Paper);
        if (Player->ParryPulse>0) Status=TEXT("Parried    /    Counter");
        else if (Blade.Blocking) Status=Blade.GuardTime<=Blade.ParryWindow ? FString(TEXT("Parry window")) :
            FString::Printf(TEXT("Guard    /    %.0f stamina per block"),Blade.BlockCost);
        else if (Blade.Remaining>0)
            Status=FString::Printf(TEXT("%s    %s    -%.0f stamina"),Blade.Pending ? TEXT("Strike") : TEXT("Recovery"),
                UTF8_TO_TCHAR(RaidCombat::DirectionName(Blade.Direction)),RaidCombat::Cuts[Blade.Direction].Cost);
        else Status=Player->Locked.IsValid() ? TEXT("Target locked") : TEXT("Ready");
    }
    else FitText(Player->EquippedWeapon.IsNone() ? FString(TEXT("Unarmed")) : Player->EquippedWeapon.ToString(),X,Y,300,1.26f,Paper);
    if (Player->Blade.Remaining>0)
    {
        const auto& Action=Player->Blade;
        if (Action.Unarmed) Status=Action.Pending ? TEXT("Jab    /    -9 stamina") : TEXT("Recovering");
        DrawRect(Action.Pending ? Gold : Paper,X*S,(Y+54)*S,302*S*FMath::Clamp(Action.PhaseLeft(),0.f,1.f),3*S);
    }
    if (Player->Evasion.Active()) Status=FString::Printf(TEXT("Dodge    /    -%.0f stamina"),Player->Evasion.Cost);
    FitText(Status,X,Y+28,306,1.12f,Gold);
}
