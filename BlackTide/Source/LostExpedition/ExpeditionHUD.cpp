#include "FieldInquiry.h"
#include "ExpeditionHUD.h"
#include "ForestRules.h"
#include "ExpeditionGameInstance.h"
#include "ExpeditionCharacter.h"
#include "ExpeditionPlayerController.h"
#include "ExpeditionGameMode.h"
#include "ExpeditionPickup.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"

void AExpeditionHUD::DrawHUD()
{
    auto* PC = Cast<AExpeditionPlayerController>(GetOwningPlayerController());
    auto* Player = PC ? Cast<AExpeditionCharacter>(PC->GetPawn()) : nullptr;
    auto* Raid = GetWorld()->GetAuthGameMode<AExpeditionGameMode>();
    if (!Player || !Raid || !Canvas) return;
    const float W = Canvas->SizeX, H = Canvas->SizeY;
    const float S = FMath::Min(W/1280.f,H/720.f);
    const FLinearColor Ink(.01,.024,.025,.88), Paper(.9,.95,.89), Gold(1,.68,.18);
    auto Text = [&](FString Value, float X, float Y, float Size = 1.4f)
    {
        DrawText(Value,Paper,X*S,Y*S,nullptr,Size*S);
    };
    if(Raid->InLift())
    {
        DrawRect(Ink,0,0,W,H);
        const int Step=FMath::Clamp(int((3-Raid->LiftTime)*1.67f),0,4);
        const int Floor=Raid->Descending?Step:4-Step;
        Text(TEXT("SALTWATER   /   EXPRESS LIFT"),480,250,1.5);
        Text(Floor?FString::Printf(TEXT("F-%d"),Floor):FString(TEXT("G")),585,315,3.5);
        DrawRect(Gold,465*S,420*S,350*S*(1-Raid->LiftTime/3),4*S);
        return;
    }
    if (Raid->InScene())
    {
        DrawRect(FLinearColor::Black,0,0,W,80*S);
        DrawRect(FLinearColor::Black,0,H-80*S,W,80*S);
        if(!Raid->Subtitle.IsEmpty())Text(Raid->Subtitle,60,H/S-52,1.32);
        Text(TEXT("Enter    Skip"),W/S-160,32,1.1);
        return;
    }
    const auto* Campaign=PC->GetGameInstance<UExpeditionGameInstance>();
    const auto& Done=Campaign->CompletedObjectives;
    const FVector Here = Player->GetActorLocation();
    #include "DeskHUD.inl"

    if (PC->Panel != NAME_None)
    {
        DrawRect(Ink,0,0,W,H);
        const auto PanelButton=[&](FName Key,float X,float Y,float Width)
        {
            const FVector2D Pos((X-8)*S,(Y-6)*S),Size(Width*S,36*S);
            AddHitBox(Pos,Size,Key,true);
            float MX=0,MY=0;
            if(PC->GetMousePosition(MX,MY)&&MX>=Pos.X&&MY>=Pos.Y&&MX<Pos.X+Size.X&&MY<Pos.Y+Size.Y)
                DrawRect(Gold,Pos.X,Pos.Y+Size.Y-2,Size.X,2);
        };
        auto Records=[&](float Y)
        {
            FString Seals=TEXT("LAB     /     SEALS        ");
            FString Times=TEXT("F-4      /     ARRIVALS    ");
            for(const auto& Row:TideVault::Cargo)
            {
                Seals+=FString::Printf(TEXT("%s  %d       "),UTF8_TO_TCHAR(Row.Label),Row.Seal);
                Times+=FString::Printf(TEXT("%s  %02d:%02d       "),UTF8_TO_TCHAR(Row.Label),Row.Arrival/100,Row.Arrival%100);
            }
            Text(Done.Contains("BT.Research") ? Seals : FString(TEXT("Trial register unavailable")),100,Y,1.3);
            Text(Done.Contains("BT.Dispatch")?Times:FString(TEXT("F-4      /     Arrival log missing. Check dispatch on the vault floor.")),100,Y+38,1.3);
        };
        if(PC->Panel=="Keypad")
        {
            Text(TEXT("SALTWATER    /    F-4     +     SECURE RECORDS"),100,74,1.45);
            DrawRect(Gold,100*S,119*S,1080*S,2*S);
            Text(TEXT("Receiving clerk    /    First through the door, first in the register."),100,153,1.4);
            Records(208);
            const auto& Entry=PC->VaultEntry;
            for(int I=0;I<4;++I)
            {
                const float X=100+I*86;
                DrawRect(FLinearColor(.09,.17,.17),X*S,337*S,74*S,72*S);
                Text(I<Entry.Count?FString::FromInt(Entry.Digits[I]):FString(TEXT("_")),X+25,350,2.4);
            }
            Text(PC->VaultMessage,100,436,1.25);
            if(Entry.Attempts>=2)Text(TEXT("Moss    Find the earliest time. Which seal carries that name?"),100,477,1.12);
            for(int I=0;I<12;++I)
            {
                const int Key=I<9?I+1:I==9?-1:I==10?0:10;
                const float X=810+(I%3)*119,Y=337+(I/3)*61;
                const FName Id(*FString::Printf(TEXT("Pad%d"),Key+1));
                DrawRect(Key==10?FLinearColor(.17,.37,.29):FLinearColor(.09,.17,.17),X*S,Y*S,105*S,47*S);
                PanelButton(Id,X+8,Y+6,105);
                Text(Key<0?FString(TEXT("DEL")):Key==10?FString(TEXT("OK")):FString::FromInt(Key),X+36,Y+10,1.48);
            }
            Text(TEXT("0-9   Enter digits     Backspace   Delete     Enter   Submit"),100,554,1.15);
            PanelButton("Resume",100,634,230);
            Text(TEXT("Esc    Leave keypad"),100,634);
            return;
        }
        if (PC->Panel == "Title")
        {
            DrawRect(Gold,114*S,141*S,4*S,115*S);
            Text(TEXT("THE LOST EXPEDITION     /     TWO-MISSION OPERATION"),142,143,1.2);
            Text(TEXT("OPERATION BLACK TIDE"),142,178,3.5);
            Text(TEXT("SALTWATER ARCHIVE     /     CAPT. ELIAS WARD     /     8 PERSONNEL"),142,263);
            PanelButton("Start",120,335,340);
            if(Campaign->HasCampaign(1))PanelButton("Restore",120,400,365);
            if(Campaign->HasCampaign(0))PanelButton("Manual",545,400,300);
            PanelButton("Screen",120,455,197);
            PanelButton("Exit",325,455,230);
            Text(TEXT("Enter    New operation"),120,335,1.8);
            if(Campaign->HasCampaign(1)) Text(TEXT("F8    Restore checkpoint"),120,400);
            if(Campaign->HasCampaign(0)) Text(TEXT("F9    Manual save"),545,400);
            Text(TEXT("F11    Fullscreen"),120,455);
            Text(TEXT("Q    Exit game"),325,455);
            Text(Raid->Feedback,120,560);
            return;
        }
        Text(TEXT("BLACK TIDE    /    ")+PC->Panel.ToString().ToUpper(),100,70,2);
        PanelButton("Resume",100,640,196);
        Text(TEXT("Esc    Resume"),100,640);
        if(PC->Panel=="Inventory" && Player->Inventory.Contains("Field dressing"))PanelButton("Heal",100,340,390);
        if (PC->Panel == "Inventory")
        {
            int Row = 0;
            for (const auto& Item : Player->Inventory)
                Text(FString::Printf(TEXT("%s    x%d"),*Item.Key.ToString(),Item.Value),100,160+40*Row++);
            if (!Row) Text(TEXT("Pack empty"),100,160);
            if (Player->Inventory.Contains("Field dressing")) Text(TEXT("H    Apply dressing   +35 HP"),100,340);
            if (Player->Inventory.Contains("Namarra dossier"))
            {
                Text(TEXT("TRANSIT ORDER   /   NAMARRA"),100,410);
                Text(TEXT("Weapons trials moved offshore. Naval clearance required."),100,450);
                Text(TEXT("The seal on this copy matches no Directorate filing code."),100,490);
            }
        }
        else if (PC->Panel=="Journal")
        {
            Text(Raid->Objective(),100,119,1.22);
            Text(Done.Contains("BT.Dispatch") ? TEXT("Arrival register recovered") :
                Done.Contains("BT.Observed") && Done.Contains("BT.Bypass") ? TEXT("Signals desk and perimeter feed agree on the duty change.") :
                Done.Contains("BT.Power") ? TEXT("A live supply line crosses the forest") :
                Done.Contains("BT.Ruts") ? TEXT("Heavy traffic passed the clearing") :
                TEXT("No verified route on file"),100,155,1.1);
            if(!Done.Contains("BT.Kit") && !Done.Contains("BT.Observed"))Text(TEXT("No recollections recorded."),100,217);
            if(Done.Contains("BT.Kit")){
                Text(TEXT("The military past    /    Personal account"),100,210);
                Text(TEXT("Reyes caught me checking every pouch again. Arlen took the rear count."),100,247,1.17);
            }
            if(Done.Contains("BT.Observed")){
                Text(TEXT("The field telephone    /    Recollection"),100,320);
                Text(TEXT("At the river, two spotters called clear. It was one voice carried back along the line."),100,357,1.17);
            }
            if(Done.Contains("BT.Concussion")){
                Text(TEXT("The archive door    /    Incomplete"),100,430);
                Text(TEXT("Moss heard me give the all clear twice. I cannot account for the interval."),100,467,1.17);
            }
            if(Done.Contains("BT.Research") && !Done.Contains("BT.Archive"))
            {
                Records(520);
                Text(TEXT("Maintenance slip    /    Each relay must be higher than the last. Pump relief opens above 7 bar."),100,604,1.05);
            }
            if(Done.Contains("BT.Archive"))Text(TEXT("Independent record    /    Transit order recovered. Open Tab to inspect."),100,561,1.15);
        }
        else if (PC->Panel == "Map")
        {
            const FVector Local=Here-Raid->Landing;
            if(!TideForest::Compound(Local.X,Local.Y))
            {
                Text(TEXT("FOREST   /   5 MI RADIUS     +X EAST     +Y SOUTH"),100,140);
                DrawRect(FLinearColor(.05,.14,.1),95*S,182*S,1090*S,415*S);
                const double Scale=.0065/FMath::Max(1.,std::hypot(Local.X+67000.,Local.Y)/72000.);
                const double CX=(Local.X-67500.)*.5;
                const double CY=Local.Y*.5;
                const double Zoom=FMath::Min(FMath::Min(Scale,180./(15000.+FMath::Abs(CY))),520./(68000.+FMath::Abs(CX+67500.)));
                auto Dot=[&](double X,double Y,float Size,FLinearColor Color)
                {
                    DrawRect(Color,(640+(X-CX)*Zoom-Size*.5)*S,(390+(Y-CY)*Zoom-Size*.5)*S,Size*S,Size*S);
                };
                const double RoadEnd=TideInsertion::KnownRoad(Done.Contains("BT.Base"),Done.Contains("BT.Power"),Done.Contains("BT.Ruts"));
                for(double X=TideForest::Drop;X<RoadEnd;X+=500)
                    if(FMath::Abs((X-CX)*Zoom)<530)Dot(X,TideForest::Trail(X),4,FLinearColor(.38,.41,.29));
                if(FMath::Abs((TideForest::Drop-CX)*Zoom)<530)Dot(TideForest::Drop,0,12,Gold);
                if(Done.Contains("BT.Base") && FMath::Abs(CX*Zoom)<530)Dot(0,0,14,FLinearColor(.9,.25,.1));
                for(const auto& Post:TideForest::Sites)
                {
                    const FName Key(*FString::Printf(TEXT("BT.Cache.%s"),UTF8_TO_TCHAR(Post.Name)));
                    if(!Done.Contains(Key))continue;
                    if(FMath::Abs((Post.X-CX)*Zoom)>530 || FMath::Abs((Post.Y-CY)*Zoom)>195)continue;
                    Dot(Post.X,Post.Y,8,Done.Contains(Key)?FLinearColor::Gray:FLinearColor(.23,.84,.72));
                }
                Text(TEXT("Grey   Searched supplies"),710,150,1.05);
                Dot(Local.X,Local.Y,10,Paper);
                Text(FString::Printf(TEXT("White   Ward      Gold   Drop zone       %.2f mi from insertion"),std::hypot(Local.X-TideForest::Drop,Local.Y)/160934.4),320,640,1.15);
                return;
            }
            if(Local.Z<-1000)
            {
                Text(TEXT("F-4    /    SECURE RECORDS"),100,140);
                DrawRect(FLinearColor(.09,.16,.14),200*S,260*S,880*S,252*S);
                auto Pin=[&](FVector V,FLinearColor Color){
                    DrawRect(Color,(200+(V.X-450)*.19-6)*S,(386+V.Y*.16-6)*S,12*S,12*S);
                };
                DrawRect(Gold,800*S,260*S,5*S,Done.Contains("BT.Vault")?90*S:252*S);
                Text(TEXT("Lift"),204,214);
                Text(TEXT("Vault"),820,214);

                Pin(Local,Paper);
                Text(TEXT("White    Ward"),550,640);
                return;
            }
            Text(TEXT("LOCAL PLAN    /    Archive to the east"),100,140);
            auto Mark = [&](FVector V,float X,float Y,FLinearColor Color)
            {
                FVector D = V-Raid->Landing;
                DrawRect(Color,(260+D.X*.15-X*.075)*S,(380+D.Y*.15-Y*.075)*S,X*.15*S,Y*.15*S);
            };
            Mark(Raid->Landing+FVector(2200,0,0),6000,3200,FLinearColor(.09,.16,.14));
            if(Done.Contains("BT.Observed") || Done.Contains("BT.Access"))
            {
                Mark(Raid->Landing+FVector(4200,0,0),1700,1640,FLinearColor(.28,.36,.32));
                for(int Side:{-1,1}) Mark(Raid->Landing+FVector(2200+Side*380.,Side*450.,0),380,420,FLinearColor(.15,.23,.22));
                Mark(Raid->Landing+FVector(2750,-1080,0),140,140,Done.Contains("BT.Bypass")?Paper:Gold);
                Text(TEXT("Signals"),704,187,1.0);
            }

            Mark(Here,75,75,Paper);
            Text(TEXT("White    Ward"),600,640);
        }
        else
        {
            Text(Raid->Objective(),100,150);
            Text(TEXT("J    Memory archive          G    Squad order"),100,190);
            Text(TEXT("Tab    Inventory       M    Local plan       F11    Fullscreen"),100,230);
            Text(TEXT("F5    Save       F9    Load manual save       F8    Load checkpoint"),100,280);
            Text(TEXT("WASD    Move       Shift    Sprint       Ctrl    Crouch       Space    Jump"),100,370);
            Text(TEXT("Mouse    Look       Wheel    Zoom       E    Interact"),100,420);
            Text(TEXT("Right mouse    Aim       Left mouse    Fire       R    Reload"),100,465);
            Text(TEXT("G    Hold or follow       Avoid the red sweep       Q    Title"),100,505);
            Text(Raid->Feedback,100,550);
            int Index=0;
            for(FName Key:{FName("Pack"),FName("Plan"),FName("Journal"),FName("Save"),FName("Manual"),FName("Restore"),FName("Exit")})
            {
                const float Y=148+Index*56;
                const TCHAR* Labels[]={TEXT("Inventory"),TEXT("Local plan"),TEXT("Memories"),TEXT("Save game"),TEXT("Load save"),TEXT("Checkpoint"),TEXT("Title")};
                PanelButton(Key,1000,Y,192);
                Text(Labels[Index],1000,Y,1.22f);
                ++Index;
            }
        }
        return;
    }
    if(Raid->RaidOver)
    {
        const auto* State=PC->GetGameInstance<UExpeditionGameInstance>();
        DrawRect(Ink,120*S,148*S,990*S,420*S);
        Text(TEXT("OPERATION COMPLETE"),164,190,3);
        Text(TEXT("Saltwater Archive    /    Intelligence recovered"),164,281);
        Text(TEXT("Namarra Archipelago. Six islands. A classified naval program."),164,324);
        Text(State->CompletedObjectives.Contains("BT.Bypass")?TEXT("Signals    /    Scanner disabled"):TEXT("Signals    /    Scanner left active"),164,376);
        Text(TEXT("Enter    Return to title"),164,486,1.6);
        return;
    }
    if(Raid->Suspicion>.02f)DrawRect(Gold,W/2-70*S,H*.23f,140*S*Raid->Suspicion,4*S);
    Text(Raid->Orders.Hold?TEXT("G    Regroup"):TEXT("G    Hold position"),29,87,1.05);
    DrawRect(Ink,20*S,20*S,224*S,56*S);
    DrawRect(FLinearColor(.75,.14,.1),32*S,32*S,2*S*Player->Health,12*S);
    DrawRect(FLinearColor(.36,.68,.32),32*S,54*S,2*S*Player->Stamina,8*S);
    DrawRect(Ink,W-470*S,20*S,450*S,56*S);
    Text(Done.Contains("BT.Base")?TEXT("02    SALTWATER ARCHIVE"):TEXT("01    FOREST INSERTION"),W/S-456,28,1.25);
    Text(TEXT("J    Records      M    Survey"),W/S-456,52,1.1);
    if(Raid->Exposure>0)
    {
        const bool Delay=TideInsertion::HasTiming(Done);
        Text(Delay ? TEXT("Scanner delayed") : TEXT("Scanner tracking"),W/S-255,89,1.05);
        DrawRect(Gold,W-255*S,111*S,210*S*Raid->Exposure,4*S);
    }
    DrawRect(Paper,W/2-2,H/2-2,4,4);
    if (auto* Pickup = Cast<AExpeditionPickup>(Player->InteractionTarget()))
    {
        const auto Key=Pickup->PersistentId;
        const FString Action=Key.ToString().StartsWith(TEXT("BT.Cache."))?
            (Done.Contains(Key)?TEXT("Cache empty"):TEXT("Search field supplies")):Key=="BT.Down"?TEXT("Elevator to F-4"):
            Key=="BT.Up"?TEXT("Return to ground floor"):Key=="BT.Dispatch"?TEXT("Read arrival log"):
            Key=="BT.R40"?TEXT("Tune 40 kHz"):Key=="BT.R20"?TEXT("Tune 20 kHz"):Key=="BT.R60"?TEXT("Tune 60 kHz"):
            Key=="BT.P2"?TEXT("Toggle 2 bar"):Key=="BT.P4"?TEXT("Toggle 4 bar"):Key=="BT.P5"?TEXT("Toggle 5 bar"):
            Key=="BT.AmmoInner"?TEXT("Refill ammunition"):
            Key=="BT.Vault"?(Done.Contains("BT.Vault")?TEXT("Vault open"):TEXT("Use vault keypad")):
            Key=="BT.Kit" || Key=="BT.Ammo"?TEXT("Refill ammunition"):Key=="BT.Bypass"?TEXT("Disable scanner"):
            Key=="BT.Reader"?TEXT("Present clearance"):Key=="BT.Research"?TEXT("Copy trial seal register"):
            Key=="BT.Observed"?TEXT("View perimeter feed"):Pickup->ItemId.ToString();
        Text(TEXT("E    ")+Action,W/S/2-100,H/S/2+36);
    }
    if (Raid->Exposure > 0)
        DrawRect(Gold,W/2-100*S,H*.35f,200*S*Raid->Exposure,6*S);
    Text(Raid->Feedback,28,H/S-55);
    if (Raid->UnderAim) Text(TEXT("IN SIGHTS"),W/S/2-48,H/S*.29,1.15);
    if (Player->EquippedWeapon=="Carbine")
    {
        const auto& Gun = Player->Gun;
        const FString Status = Gun.Reloading ? TEXT("Reloading") : Gun.Loaded ? TEXT("Carbine") :
            Gun.Spare ? TEXT("R    Reload") : TEXT("Empty");
        Text(FString::Printf(TEXT("%s    %d / %d"),*Status,Gun.Loaded,Gun.Spare),W/S-230,H/S-55);
    }
    else Text(Player->EquippedWeapon.IsNone() ? FString(TEXT("Unarmed")) : Player->EquippedWeapon.ToString(),W/S-160,H/S-55);
}

void AExpeditionHUD::NotifyHitBoxClick(FName Key)
{
    auto* PC=Cast<AExpeditionPlayerController>(GetOwningPlayerController());
    if(!PC || PC->Panel.IsNone())return;
    if(PC->Panel=="Inquiry" && Key.ToString().StartsWith(TEXT("Proof")))
    {
        PC->Keypad(FCString::Atoi(*Key.ToString().Mid(5)));
        return;
    }
    if(PC->Panel=="Keypad" && Key.ToString().StartsWith(TEXT("Pad")))
    {
        PC->Keypad(FCString::Atoi(*Key.ToString().Mid(3))-1);
        return;
    }
    if(Key=="Start")PC->BeginRaid();
    else if(Key=="Restore")PC->LoadCheckpoint();
    else if(Key=="Manual")PC->LoadManual();
    else if(Key=="Save")PC->SaveManual();
    else if(Key=="Screen")PC->Fullscreen();
    else if(Key=="Exit")PC->ExitGame();
    else if(Key=="Heal")PC->Heal();
    else if(Key=="Resume")PC->CloseMenu();
    else if(Key=="Pack")PC->OpenInventory();
    else if(Key=="Plan")PC->OpenMap();
    else if(Key=="Journal")PC->Journal();
}
