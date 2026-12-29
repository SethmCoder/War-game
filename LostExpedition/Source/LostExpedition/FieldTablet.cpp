#include "MissionLedger.h"
#include "WorkRules.h"
#include "FieldInquiry.h"
#include "FieldDesk.h"
#include "ExpeditionPlayerController.h"
#include "ExpeditionGameInstance.h"
#include "ExpeditionGameMode.h"
#include "ExpeditionCharacter.h"
#include "FieldOps.h"
#include "Engine/World.h"
#include "Sound/SoundBase.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/GameViewportClient.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Text/STextBlock.h"
#include "Styling/CoreStyle.h"
#include "Framework/Application/SlateApplication.h"

namespace
{
class SFieldTablet : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SFieldTablet) {}
        SLATE_ARGUMENT(AExpeditionPlayerController*, Officer)
    SLATE_END_ARGS()

    void Construct(const FArguments& Args)
    {
        PC=Args._Officer;
        if (PC->bFromTablet) Section=1;
        PC->bFromTablet=false;
        ChildSlot[
            SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
            [
                SNew(SBox).WidthOverride(1200).HeightOverride(680)
                [
                    SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                    .BorderBackgroundColor(FLinearColor(.028,.055,.055)).Padding(28)
                    [
                        SNew(SVerticalBox)
                        +SVerticalBox::Slot().AutoHeight()[SAssignNew(Tabs,SHorizontalBox)]
                        +SVerticalBox::Slot().FillHeight(1).Padding(0,18)[SAssignNew(Content,SScrollBox)]
                    ]
                ]
            ]
        ];
        Refresh();
    }
    TSharedPtr<SWidget> InitialFocus() const { return FirstButton.Pin(); }
    virtual bool SupportsKeyboardFocus() const override { return true; }
    virtual FReply OnPreviewKeyDown(const FGeometry& G,const FKeyEvent& E) override
    {
        if (E.GetKey()==EKeys::Escape || E.GetKey()==EKeys::Gamepad_FaceButton_Right)
        {
            if (PC.IsValid()) PC->LeaveTablet(true);
            return FReply::Handled();
        }
        return SCompoundWidget::OnPreviewKeyDown(G,E);
    }
private:
    TWeakObjectPtr<AExpeditionPlayerController> PC;
    TSharedPtr<SHorizontalBox> Tabs;
    TWeakPtr<SWidget> FirstButton;
    TSharedPtr<SScrollBox> Content;
    #include "WorkTablet.inl"
    int Tens=0,Units=0;
    int Section=0,Filter=FieldOps::Total,Rank=1;
    FName Left,Right;
    FString Search,Note,Message;
    void Line(const FString& Text,bool Heading=false)
    {
        Content->AddSlot().Padding(6,7)[SNew(STextBlock).Text(FText::FromString(Text))
            .Font(FCoreStyle::GetDefaultFontStyle(Heading ? "Bold" : "Regular",Heading ? 18 : 15))
            .ColorAndOpacity(Heading ? FLinearColor(1,.72,.32) : FLinearColor(.83,.91,.88)).WrapTextAt(1080)];
    }
    void Button(FString Label,TFunction<void()> Action,bool Tab=false)
    {
        auto B=SNew(SButton).ContentPadding(FMargin(6,8))
            .ButtonColorAndOpacity(FLinearColor(.13,.22,.21))
            .OnClicked_Lambda([this,Action](){
                if (PC.IsValid()) Action();
                return FReply::Handled();
            })[SNew(STextBlock).Text(FText::FromString(Label)).ColorAndOpacity(FLinearColor::White)
                .Font(FCoreStyle::GetDefaultFontStyle("Regular",14))];
        if (!FirstButton.IsValid()) FirstButton=B;
        if (Tab) Tabs->AddSlot().AutoWidth().Padding(3)[B];
        else Content->AddSlot().Padding(6,3)[B];
    }
    void Edit(bool Query)
    {
        Content->AddSlot().Padding(6,6)[SNew(SEditableTextBox)
            .HintText(FText::FromString(Query ? TEXT("Search title, text or source") : TEXT("Theory or question")))
            .Text(FText::FromString(Query ? Search : Note))
            .OnTextChanged_Lambda([this,Query](const FText& T){(Query ? Search : Note)=T.ToString().Left(160);})];
    }
    void Refresh()
    {
        if (!PC.IsValid()) return;
        FirstButton.Reset();
        Tabs->ClearChildren();
        Content->ClearChildren();
        Content->ScrollToStart();
        const TCHAR* Labels[]={TEXT("Major Missions"),TEXT("Files"),TEXT("Comms"),TEXT("Board"),TEXT("Storage")};
        for (int i=0;i<(PC->DeskSite.IsNone() ? 4 : 5);++i)
            Button(FString(Section==i ? TEXT("> ") : TEXT(""))+Labels[i],[this,i]{ Section=i; WorkPage=WorkDetail=0;WorkPast=false;Message.Reset(); Refresh(); },true);
        Button(TEXT("Side Quests"),[this]{Section=7;WorkPage=WorkDetail=0;WorkPast=false;Message.Reset();Refresh();},true);
        Button(TEXT("Memory Archive"),[this]{ Section=6; Refresh(); },true);
        Button(TEXT("Field report"),[this]{ Section=5; Refresh(); },true);
        Button(TEXT("Map"),[this]{
            auto* Officer=PC.Get();
            Officer->LeaveTablet(false);
            Officer->bTabletMap=true;
            Officer->ShowPanel("Map");
        },true);
        Button(TEXT("Esc   Close"),[this]{PC->LeaveTablet(true);},true);
        auto* State=PC->GetGameInstance<UExpeditionGameInstance>();
        auto* Game=PC->GetWorld()->GetAuthGameMode<AExpeditionGameMode>();
        auto* Ward=Cast<AExpeditionCharacter>(PC->GetPawn());
        if (!Game || !Ward) return;
        auto& R=State->Records;
        Line(FString(TEXT("CAPT. ELIAS WARD     /     "))+UTF8_TO_TCHAR(History::Sections[State->StorySection()]),true);
        if (!Message.IsEmpty()) Line(Message);
        if (Section==0)
        {
            const int Part=State->StorySection();
            const auto& Brief=LedgerRules::Campaign[Part];
            const auto& Found=State->CollectedPickups;
            const auto& Done=State->CompletedObjectives;
            const bool Complete=Done.Contains("JO.11");
            Line(FString(UTF8_TO_TCHAR(Brief.Name))+(Complete?TEXT("    /    Complete"):TEXT("    /    Active")),true);
            Line(FString(TEXT("Final goal    /    "))+UTF8_TO_TCHAR(Brief.Goal));
            Line(FString(TEXT("Initial lead    /    "))+UTF8_TO_TCHAR(Brief.Lead));
            if(!Complete)Line(TEXT("Current objective    /    ")+Game->Objective(),true);
            WorkList(Game,Ward,State,false);
            for(int Past=0;Past<Part;++Past)
                Line(FString(TEXT("Complete    /    "))+UTF8_TO_TCHAR(LedgerRules::Campaign[Past].Name));
            Line(TEXT("FIELD ACCOUNTS    /    Only recovered material is shown"),true);
            for(const auto& File:FieldInquiry::Files)
            {
                const auto Seen=[&](int Route){return Done.Contains(FExpeditionDesk::Token(File.Id,Route));};
                if(!Seen(5) && !Seen(6) && !Seen(7))continue;
                const bool Settled=FExpeditionDesk::Solved(Done,File.Id);
                Line(FString(UTF8_TO_TCHAR(File.Name))+(Settled?TEXT("    /    Reading accepted"):TEXT("    /    Open question")),true);
                if(Seen(5))Line(UTF8_TO_TCHAR(File.Local));
                if(Seen(6))Line(UTF8_TO_TCHAR(File.Remote));
                else if(!Settled && Seen(5) && File.Id%100>1 && FExpeditionDesk::Solved(Done,File.Id-1))
                    Line(TEXT("Prior testimony available. Crouch while inspecting the site to request another account."));
                if(Seen(7))Line(TEXT("Independent conclusion from the evidence board"));
                else if(Seen(1))Line(UTF8_TO_TCHAR(File.First));
                else if(Seen(2))Line(UTF8_TO_TCHAR(File.Second));
            }
            Line(TEXT("KNOWN INTELLIGENCE"),true);
            if(Part==1 && Game->PortOpen)
            {
                Line(Found.Contains("PK.Report") ? TEXT("Kestrel    /    Complete") : TEXT("Kestrel    /    Identify who moved the freight"));
                if(Found.Contains("PK.Imani"))Line(TEXT("Imani offered help in exchange for relief work."));
                if(Found.Contains("PK.Courier"))Line(TEXT("The courier's card opens detention."));
                if(Found.Contains("PK.Ledger"))Line(TEXT("Transit ledger    /    The incoming lot appears on service credentials."));
                if(Found.Contains("PK.Cargo"))Line(TEXT("Cold chain seal    /    Cold chain 46, return pallet 19. Service crews use the inbound number."));
                if(Done.Contains("PK.Override"))Line(TEXT("Detention service lock released."));
                else if(!Found.Contains("PK.Rook") && (Found.Contains("PK.Cargo")||Found.Contains("PK.Ledger")))
                {
                    Button(FString::Printf(TEXT("Service lock    %d%d    /    Rotate first wheel"),Tens,Units),[this]{Tens=(Tens+1)%10;Refresh();});
                    Button(TEXT("Rotate second wheel"),[this]{Units=(Units+1)%10;Refresh();});
                    Button(TEXT("Transmit code"),[this,State,Game]{
                        if(LedgerRules::Decode(Tens,Units)){
                            State->CompletedObjectives.AddUnique("PK.Override");
                            Game->Checkpoint();
                            Message=TEXT("Service lock released");
                        }else Message=TEXT("Code rejected");
                        Refresh();
                    });
                }
            }
            if(State->CampaignPart()==5){
                Line(TEXT("PART V    /    THE JOINT OPERATION"),true);
                const auto P=Narrows::Read(State->CompletedObjectives);
                for(int i=0;i<16;i++) if(P.Has(i)) Line(UTF8_TO_TCHAR(Narrows::Posts[i].Title));
            }
            else if (State->CampaignPart()==4)
            {
                const auto Progress=DryLake::Read(State->CompletedObjectives);
                for(int i=0;i<Progress.Stage();++i)
                    Line(FString(TEXT("Complete    /    "))+UTF8_TO_TCHAR(DryLake::Chapters[i].Name));
            }
            else if (State->CampaignPart()==3)
            {
                const auto P=Underworks::Read(State->CompletedObjectives);
                Line(P.Crisis() ? TEXT("Rail trench flooding. Stay on the side routes.") : TEXT("Hidden Complex    /    Local survey only"));
                for (int i=0;i<P.Chapter();++i)
                    Line(FString(TEXT("Complete    /    "))+UTF8_TO_TCHAR(Underworks::Missions[i].Title));
            }
            else if(Part==2 || Part==1) Line(Part==2 ? TEXT("The vessel carries the evidence recovered in Namarra. Determine what sustains the offshore operation.") :
                TEXT("Investigate Directorate activity across Namarra. Protect the expedition record."));
            const auto& Trail=State->CityTrail();
            if (State->CampaignPart()==2 && Trail.Mission>=2 && Trail.Mission<=Aegis::MissionCount)
            {
                Line(State->CampaignLead());
                for (int i=1;i<Trail.Mission-1;++i)
                    Line(FString(TEXT("Complete    /    "))+UTF8_TO_TCHAR(Aegis::Chapters[i].Title));
            }
            if (Game->AtFort && !State->CollectedPickups.Contains("FA.Tag"))
                Line(TEXT("Optional    /    Account for missing personnel"));
            if (Game->PortChoice && Found.Contains("PK.Imani")) Line(TEXT("Available    /    Clinic supplies and the missing courier"));
            for (const auto& M:FieldOps::History)
            {
                const FName Id(UTF8_TO_TCHAR(M.Id));
                if (State->CompletedObjectives.Contains(Id) || State->CollectedPickups.Contains(Id) ||
                    State->HasCampaignEvent(UTF8_TO_TCHAR(M.Id))) Line(TEXT("Complete    /    ")+FString(UTF8_TO_TCHAR(M.Outcome)));
            }
            Line(TEXT("DISCOVERED INFORMATION"),true);
            for(FName File: R.Archive)Line(File.ToString());
            Line(TEXT("KNOWN LOCATIONS"),true);
            for (FName Name:State->DiscoveredLocations)
                if (!Name.ToString().Contains(TEXT("."))) Line(Name.ToString());
        }
        else if(Section==7)
        {
            Line(FString::Printf(TEXT("MARKET ACCOUNT    /    $%d"),R.MarketBalance),true);
            WorkList(Game,Ward,State,true);
            const FVector Local=Ward->GetActorLocation()-Game->RegionOrigin();
            const bool Nearby=State->StorySection()==1 && Game->AtFort && Game->PortOpen &&
                LedgerRules::AtMarket(Local.X,Local.Y);
            bool Any=false;
            for(const auto& Job:LedgerRules::Jobs)
            {
                const FName Paid(UTF8_TO_TCHAR(Job.Paid));
                const bool Delivered=State->CompletedObjectives.Contains(Paid);
                const bool Found=State->CollectedPickups.Contains(FName(UTF8_TO_TCHAR(Job.Pickup)));
                if(!Found && !Delivered && !Nearby && !State->CollectedPickups.Contains("PK.Imani"))continue;
                Any=true;
                Line(FString::Printf(TEXT("%s    /    $%d    /    %s"),UTF8_TO_TCHAR(Job.Name),Job.Pay,
                    Delivered?TEXT("Complete"):TEXT("Open")),true);
                if(!Found && !Delivered)Line(UTF8_TO_TCHAR(Job.Lead));
                if(Delivered)continue;
                Line(Found?TEXT("Recovered    /    Return to the market counters"):TEXT("Find the missing property."));
                if(Nearby && Found)Button(TEXT("Return property and collect payment"),[this,State,Game,Paid,Job]{
                    if(!LedgerRules::CanRedeem(State->CollectedPickups.Contains(FName(UTF8_TO_TCHAR(Job.Pickup))),
                        State->CompletedObjectives.Contains(Paid),true))return;
                    State->CompletedObjectives.AddUnique(Paid);
                    State->Records.MarketBalance+=Job.Pay;
                    Game->Checkpoint();
                    Message=TEXT("Payment received");
                    Refresh();
                });
            }
            if(!Any && State->CampaignPart()==1)Line(TEXT("No Kestrel counter requests received."));
            const int Chapter=State->CampaignPart();
            const FVector SeaLocal=Ward->GetActorLocation()-Game->SeaOrigin();
            const bool Supply=(Chapter==2 && FVector::Dist2D(SeaLocal,FVector(1860,0,0))<420) ||
                (Chapter==3 && State->CompletedObjectives.Contains("HC.Base") && FVector::Dist2D(SeaLocal,FVector(1470,1020,0))<420) ||
                (Chapter==4 && FVector::Dist2D(SeaLocal,FVector(2100,-3150,0))<420) ||
                (Chapter==5 && (FVector::Dist2D(SeaLocal,FVector(5000,-3200,0))<420 ||
                FVector::Dist2D(SeaLocal,FVector(403300,4900,0))<420));
            if(Nearby || (Supply && !Game->InAircraft && !Game->DrivingAid))
            {
                Line(TEXT("MARKET    /    Purchases and repairs"),true);
                for(const auto& Offer:LedgerRules::Stock)
                {
                    const FName Item(UTF8_TO_TCHAR(Offer.Item));
                    Button(FString::Printf(TEXT("%s%s    /    $%d"),Item=="Machete"?TEXT("Service "):TEXT("Buy "),
                        UTF8_TO_TCHAR(Offer.Item),Offer.Cost),[this,Ward,Game,State,Offer,Item]{
                        auto& Record=State->Records;
                        const bool Repair=Item=="Machete";
                        const bool Available=Repair ? Ward->Inventory.FindRef(Item)>0 && Record.Quality(Item)<100 :
                            Ward->CanCarry(Item) && (Item!="Headlamp" || !Ward->Inventory.Contains(Item));
                        if(!LedgerRules::CanBuy(Record.MarketBalance,Offer.Cost,Available,true))
                            Message=Available?TEXT("Insufficient funds"):TEXT("Check pack space, equipment or condition");
                        else{
                            if(Repair)Record.Condition.Add(Item,100);
                            else Ward->AddItem(Item);
                            Record.MarketBalance-=Offer.Cost;
                            Game->Checkpoint();
                            Message=TEXT("Transaction recorded");
                        }
                        Refresh();
                    });
                }
            }
        }
        else if (Section<=2)
        {
            Edit(true);
            Button(TEXT("Search"),[this]{Refresh();});
            if (Section==1) Button(TEXT("Filter    /    ")+FString(UTF8_TO_TCHAR(FieldOps::Sections[Filter])),
                [this]{Filter=(Filter+1)%(FieldOps::Total+1); Refresh();});
            if (Section==2 && State->CampaignPart()==3)
            {
                const auto P=Underworks::Read(State->CompletedObjectives);
                Line(TEXT("FIELD RADIO    /    Local circuit"),true);
                if (P.Has(Underworks::Base))
                {
                    Button(TEXT("Ask Imani about the watch"),[this,P]{
                        Message=P.Has(Underworks::Rescue) ? TEXT("Imani    Three out. I made each one give me a name.") :
                            P.Has(Underworks::Drain) ? TEXT("Imani    I keep calling. No answer from the shaft.") :
                            P.Has(Underworks::Census) ? TEXT("Imani    The relief crew missed roll call. Don't let that repeater die.") :
                            TEXT("Imani    Check the medical bay for the shift list.");
                        Refresh();
                    });
                    Button(TEXT("Ask Cross about clearance"),[this,P]{
                        Message=P.Has(Underworks::LogWest) ? TEXT("Cross    I carried a hold order. The watch got permission to advance. Find the other copy.") :
                            P.Access() ? TEXT("Cross    My people guarded the steel door. Nobody told us what was behind it.") :
                            TEXT("Cross    My pass will alert the watch. Try the south maintenance valve if you want quiet.");
                        Refresh();
                    });
                    Button(TEXT("Ask Rook about the circuit"),[this,P]{
                        Message=P.Stable() ? TEXT("Rook    Dispatch lift is down at the post. Take the last carbon.") :
                            P.Crisis() ? TEXT("Rook    Use the side bays. Pump switch south, repeater north. Only one can run.") :
                            P.Has(Underworks::Tape) ? TEXT("Rook    An answer doesn't tell us who was listening.") :
                            TEXT("Rook    Find the wire recorder in Signals. I need the original interval.");
                        Refresh();
                    });
                }
                else Line(TEXT("Establish a field post to open the circuit."));
            }
            int Found=0;
            for (FName Id:R.Archive)
            {
                const auto& E=Pack::Find(TCHAR_TO_UTF8(*Id.ToString()));
                const auto Category=FieldOps::Classify(E.Name);
                if (Section==2 ? Category!=FieldOps::Communications : Filter!=FieldOps::Total && Filter!=Category) continue;
                const FString Title(UTF8_TO_TCHAR(E.Title));
                const FString Source(UTF8_TO_TCHAR(E.Found));
                if (!Search.IsEmpty() && !(Title+Source+Id.ToString()+UTF8_TO_TCHAR(E.Source)+UTF8_TO_TCHAR(E.Body)).Contains(Search)) continue;
                ++Found;
                FName Clip=NAME_None;
                if (Id=="Priority broadcast") Clip="Colonel";
                if (Id=="Harbor message") Clip="Vale";
                if (Id=="Cross briefing") Clip="Officer";
                if (Id=="Machinist memo") Clip="Machinist";
                if (Id=="Lab dictation") Clip="LabNote";
                if (!Clip.IsNone() && Game->EffectsAvailable(Clip))
                    Button(TEXT("Play    /    ")+Title,[this,Game,Clip]{Game->PlayRecording(Clip,PC->Volume);});
                if ((Id=="Ghost Traffic" || Id=="Two Witnesses" || Id=="Blind vector" || Id=="Wire spool" || Id=="Patterned transmission" || Id=="Receiver fragment") && Game->EffectsAvailable("Pattern"))
                    Button(TEXT("Play receiver capture"),[this,Game]{Game->PlayRecording("Pattern",PC->Volume);});
                const FString Date=R.Acquired.FindRef(Id);
                Line((R.Analyzed.Contains(Id) ? FString(TEXT("Analyzed")) : R.Reviewed.Contains(Id) ? FString(TEXT("Reviewed")) : FString(TEXT("Unread")))+TEXT("    /    ")+Date);
                const FString Location=Ward->Inventory.Contains(Id) ? TEXT("pack") : R.Fort.Contains(Id) ? TEXT("fort") :
                    R.Vessel.Contains(Id) ? TEXT("vessel") : TEXT("copy");
                Button(Title+TEXT("    /    ")+Source+TEXT("    /    ")+Location+
                    (R.Analyzed.Contains(Id) ? TEXT("    /    examined") : TEXT("    /    new")),[this,Id]{PC->ReadFile(Id);});
            }
            if (!Found) Line(TEXT("No matching records."));
        }
        else if(Section==6)
        {
            Line(UTF8_TO_TCHAR(History::WardProfile.Name),true);
            Line(UTF8_TO_TCHAR(History::WardProfile.Service));
            if(R.Recollections.FindRef("B2")==5)Line(UTF8_TO_TCHAR(History::WardProfile.Home));
            int Shown=0;
            for(int i:History::Timeline)
            {
                const auto& M=History::Entries[i];
                const FName Key(UTF8_TO_TCHAR(M.Id));
                const int Beat=R.Recollections.FindRef(Key);
                if(!History::VisibleInArchive(Beat))continue;
                ++Shown;
                Line(FString(UTF8_TO_TCHAR(M.Id))+TEXT("   /   ")+UTF8_TO_TCHAR(M.Title),true);
                Line(FString(UTF8_TO_TCHAR(History::Sections[M.Part]))+TEXT("   /   ")+UTF8_TO_TCHAR(M.Event));
                if(Beat<5){Line(TEXT("Incomplete    /    Return to the field to resume"));continue;}
                Line(TEXT("Complete    /    Personal account. Compare with independent records."));
                Line(FString(UTF8_TO_TCHAR(M.People))+TEXT("   /   ")+UTF8_TO_TCHAR(M.Status));
                if(i==3 && R.Responses.FindRef(Key)==2)Line(TEXT("Daughter    You do the mixing."));
                if(i==5 && R.Responses.FindRef(Key)==2)Line(TEXT("Arlen    Rear count entrusted to Tom."));
                if(i==11 && R.Responses.FindRef(Key)==2)Line(TEXT("Cross    His original carbon was retained."));
                Line(TEXT("Ward's account    /    ")+FString(UTF8_TO_TCHAR(M.Last)));
                if(i==3)Line(TEXT("Wife    You checked fourteen names every evening. Did you ever count yourself?"));
                Line(UTF8_TO_TCHAR(M.Reaction));
                const FName File(UTF8_TO_TCHAR(M.Evidence));
                if(!File.IsNone() && R.Archive.Contains(File))
                {
                    Button(TEXT("Compare record    /    ")+File.ToString(),[this,File]{PC->ReadFile(File);});
                    for(const auto& Pair:R.Links)
                    {
                        FString A,B;
                        if(Pair.Key.Split(TEXT("|"),&A,&B) && (A==File.ToString()||B==File.ToString()))
                            Line((Pair.Value==3?TEXT("Disputed    /    "):Pair.Value==2?TEXT("Confirmed by player    /    "):TEXT("Working link    /    "))+Pair.Key);
                    }
                }
                Button(TEXT("Recall    /    ")+Key.ToString(),[this,Game,i]{
                    auto* Officer=PC.Get();
                    Officer->LeaveTablet(true);
                    if(!Officer->Panel.IsNone())Officer->CloseMenu();
                    Game->RecallScene(i,true);
                });
            }
            if(!Shown)Line(TEXT("No completed recollections yet."));
        }
        else if (Section==5)
        {
            Line(TEXT("FIELD REPORT    /    Last visual check"),true);
            Line(Game->Objective());
            Line(Game->JointReport(Ward));
            Button(TEXT("Check again"),[this]{Refresh();});
        }
        else if (Section==3) Board(R);
        else Storage(*Ward,R);
        if (PC->TabletView.IsValid() && FirstButton.IsValid())
            FSlateApplication::Get().SetKeyboardFocus(FirstButton.Pin(),EFocusCause::Navigation);
    }

    void Board(FFieldRecords& R)
    {
        const TCHAR* Grades[]={TEXT("Unknown"),TEXT("Suspected"),TEXT("Confirmed"),TEXT("Contradictory")};
        Line(TEXT("PLAYER ANNOTATIONS    /    Classifications do not grant mission progress."));
        Line(TEXT("A filed theory needs two examined records, a classification and a reason. Your notes stay private."));
        if (R.Analyzed.IsEmpty()) Line(TEXT("Use B while inspecting an archived record before pinning it."));
        auto Order=R.Analyzed;
        Order.StableSort([&](FName A,FName B){return R.PinOrder.FindRef(A)<R.PinOrder.FindRef(B);});
        for (FName Id:Order)
        {
            if (!R.Pins.Contains(Id))
                Button(TEXT("Pin    /    ")+Id.ToString(),[this,Id,&R]{R.Pins.AddUnique(Id); Refresh();});
            else Button(TEXT("Select    /    ")+Id.ToString(),[this,Id,&R]{
                if (Left.IsNone() || !Right.IsNone()) {Left=Id; Right=NAME_None; Note.Reset();}
                else if (Left!=Id)
                {
                    Right=Id;
                    const FString Key=Pair();
                    Note=R.Notes.FindRef(Key);
                    Rank=R.Links.Contains(Key) ? R.Links.FindRef(Key) : 1;
                }
                Refresh();
            });
        }
        if (!Left.IsNone())
            for (int Delta:{-1,1})
                Button(Delta<0 ? TEXT("Move first card up") : TEXT("Move first card down"),[this,&R,Order,Delta]() mutable {
                    const int i=Order.IndexOfByKey(Left);
                    if (i>=0 && Order.IsValidIndex(i+Delta)) Order.Swap(i,i+Delta);
                    for (int j=0;j<Order.Num();++j) R.PinOrder.Add(Order[j],j);
                    Refresh();
                });
        Line((Left.IsNone() ? FString(TEXT("?")) : Left.ToString())+TEXT("     <---------->     ")+
            (Right.IsNone() ? FString(TEXT("?")) : Right.ToString()),true);
        if (FieldOps::CanLink(R.Pins.Contains(Left),R.Pins.Contains(Right),Left==Right,Rank))
        {
            const auto& A=Pack::Find(TCHAR_TO_UTF8(*Left.ToString()));
            const auto& B=Pack::Find(TCHAR_TO_UTF8(*Right.ToString()));
            Line(Left.ToString()+TEXT("    /    ")+UTF8_TO_TCHAR(A.Summary));
            Line(Right.ToString()+TEXT("    /    ")+UTF8_TO_TCHAR(B.Summary));
            Edit(false);
            Button(FString(TEXT("Classification    /    "))+Grades[Rank],[this]{Rank=(Rank+1)%4; Refresh();});
            Button(TEXT("Save connection"),[this,&R]{R.Links.Add(Pair(),Rank); R.Notes.Add(Pair(),Note);
                auto* Session=PC->GetGameInstance<UExpeditionGameInstance>();
                auto* Mode=PC->GetWorld()->GetAuthGameMode<AExpeditionGameMode>();
                const int Id=LedgerRules::Corroborate(TCHAR_TO_UTF8(*Left.ToString()),TCHAR_TO_UTF8(*Right.ToString()),Rank,
                    R.Analyzed.Contains(Left) && R.Analyzed.Contains(Right),!Note.TrimStartAndEnd().IsEmpty());
                Message=TEXT("Filed as a personal interpretation.");
                if(Session && Mode)
                {
                    if(FExpeditionDesk::ApplyFinding(*Mode,Id))
                        Message=TEXT("Independent finding accepted. The original site can now be investigated directly.");
                    Mode->Checkpoint();
                }
                Refresh();});
            if (R.Links.Contains(Pair())) Button(TEXT("Remove connection"),[this,&R]{
                R.Links.Remove(Pair()); R.Notes.Remove(Pair()); Note.Reset(); Refresh();
            });
        }
        for (const auto& Link:R.Links)
            Line(FString(Grades[FMath::Clamp(Link.Value,0,3)])+TEXT("    /    ")+Link.Key.Replace(TEXT("|"),TEXT("  <-->  "))+TEXT("    ")+R.Notes.FindRef(Link.Key));
    }
    FString Pair() const
    {
        return Left.LexicalLess(Right) ? Left.ToString()+TEXT("|")+Right.ToString() : Right.ToString()+TEXT("|")+Left.ToString();
    }
    void Storage(AExpeditionCharacter& Ward,FFieldRecords& R)
    {
        const bool Fort=PC->DeskSite=="Fort";
        if (!Fort && PC->DeskSite!="Vessel") return;
        if (!PC->AtDesk()) { Line(TEXT("Out of reach")); return; }
        auto& Stock=Fort ? R.Fort : R.Vessel;
        Line(FString::Printf(TEXT("%s    /    Pack %.1f of %.1f kg    /    Stow gear before deposit"),
            Fort ? TEXT("FORT ARDENT") : TEXT("PATROL VESSEL"),Ward.LoadUnits()*.5,Pack::Capacity*.5),true);
        for (bool Deposit:{true,false})
        {
            Line(Deposit ? TEXT("CARRIED") : TEXT("IN STORAGE"),true);
            auto& Source=Deposit ? Ward.Inventory : Stock;
            for (const auto& Stack:Source)
            {
                const FName Id=Stack.Key;
                if (Id=="Reserve rounds") continue;
                const bool Allowed=Pack::CanMove(TCHAR_TO_UTF8(*Id.ToString()),Ward.EquippedWeapon==Id || Ward.EquippedGear==Id,Fort);
                if (!Allowed) { Line(Id.ToString()+TEXT("    /    secured")); continue; }
                Button(FString::Printf(TEXT("%s one    /    %s    ×%d"),Deposit ? TEXT("Deposit") : TEXT("Retrieve"),
                    *Id.ToString(),Stack.Value),[this,Deposit,Id,&Stock,&Ward]{
                    if (!PC->AtDesk()) return;
                    auto& From=Deposit ? Ward.Inventory : Stock;
                    auto& To=Deposit ? Stock : Ward.Inventory;
                    if (!FieldOps::CanTransfer(Deposit,From.FindRef(Id),Ward.LoadUnits(),Pack::Units(TCHAR_TO_UTF8(*Id.ToString())),true))
                        Message=TEXT("Insufficient space");
                    else
                    {
                        if (--From.FindChecked(Id)==0) From.Remove(Id);
                        ++To.FindOrAdd(Id);
                        Message=TEXT("Transfer recorded");
                    }
                    Refresh();
                });
            }
            const int Rounds=Deposit ? Ward.Gun.Spare : Stock.FindRef("Reserve rounds");
            if (Rounds>0) Button(FString::Printf(TEXT("Move reserve magazine    /    %d rounds available"),Rounds),
                [this,Deposit,&Stock,&Ward]{
                    if (!PC->AtDesk()) return;
                    int& Stored=Stock.FindOrAdd("Reserve rounds");
                    int& Spare=Ward.Gun.Spare;
                    const int Count=FMath::Min(12,Deposit ? Spare : FMath::Min(Stored,36-Spare));
                    if (Deposit || Ward.LoadUnits()-Pack::AmmoUnits(Spare)+Pack::AmmoUnits(Spare+Count)<=Pack::Capacity)
                    {
                        Spare+=Deposit ? -Count : Count;
                        Stored+=Deposit ? Count : -Count;
                    }
                    if (!Stored) Stock.Remove("Reserve rounds");
                    Refresh();
                });
        }
        for (FName Weapon:{FName("Carbine"),FName("Machete")})
            if (Ward.Inventory.Contains(Weapon) && R.Quality(Weapon)<100)
                Button(TEXT("Workshop    /    Service ")+Weapon.ToString(),[this,Weapon,&R]{
                    R.Condition.Add(Weapon,100); Message=TEXT("Weapon serviced"); Refresh();
                });
    }
};
}

void AExpeditionPlayerController::OpenTablet()
{
    auto* Game=GetWorld()->GetAuthGameMode<AExpeditionGameMode>();
    if (Game && !Game->InScene() && Panel.IsNone() && !ActiveMenu) ShowTablet(NAME_None);
}

void AExpeditionPlayerController::ShowTablet(FName Site)
{
    auto* Viewport=GetWorld()->GetGameViewport();
    if (!Viewport || TabletView.IsValid()) return;
    if (!Site.IsNone() && !bFromTablet && !bTabletMap && GetPawn()) DeskOrigin=GetPawn()->GetActorLocation();
    DeskSite=Site;
    ShowPanel("Tablet");
    auto View=SNew(SFieldTablet).Officer(this);
    TabletView=View;
    Viewport->AddViewportWidgetContent(TabletView.ToSharedRef(),40);
    FInputModeUIOnly InputMode;
    InputMode.SetWidgetToFocus(View->InitialFocus());
    SetInputMode(InputMode);
}

void AExpeditionPlayerController::LeaveTablet(bool Resume)
{
    if (TabletView.IsValid())
        if (auto* Viewport=GetWorld()->GetGameViewport()) Viewport->RemoveViewportWidgetContent(TabletView.ToSharedRef());
    TabletView.Reset();
    Panel=NAME_None;
    if (Resume)
    {
        if (DeskSite=="Vessel") ShowPanel("Board");
        else CloseMenu();
    }
    else
    {
        FInputModeGameAndUI Mode;
        Mode.SetHideCursorDuringCapture(false);
        SetInputMode(Mode);
    }
}
