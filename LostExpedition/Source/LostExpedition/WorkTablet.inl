// Included in the existing Slate tablet. Active state lives in campaign save flags.
int WorkPage=0;
int WorkDetail=0;
bool WorkPast=false;
void WorkList(AExpeditionGameMode* Game,AExpeditionCharacter* Ward,UExpeditionGameInstance* State,bool Jobs)
{
    using namespace ExpeditionWork;
    const int Part=State->CampaignPart();
    if(Part<1 || Part>5)return;
    const auto& Done=State->CompletedObjectives;
    const int Active=Game->ActiveWork();
    const auto Show=[&](const Entry& E)
    {
        const int Id=E.Id;
        const bool Paid=Game->WorkComplete(Id);
        Line(FString(UTF8_TO_TCHAR(E.Title))+TEXT("    /    ")+UTF8_TO_TCHAR(E.Group),true);
        if(E.Pay)
        {
            Line(FString(TEXT("Client request    /    "))+UTF8_TO_TCHAR(E.Brief));
            if(!*E.Legacy)Line(TEXT("Ward's job is to recover the client's field packet and deliver it for processing."));
        }
        else Line(UTF8_TO_TCHAR(E.Brief));
        if(Paid)
        {
            if(*E.Intel)Line(FString(TEXT("Local intelligence    /    "))+UTF8_TO_TCHAR(E.Intel));
            if(Audit(E))Line(TEXT("Local contacts reduce guard sight range while crouched in this part. Does not stack."));
            if(Id==4021)Line(TEXT("Outbound beacon    /    Ridge corridor within 130 m of center at 25–75 m."));
            if(Id==4022)Line(TEXT("Outbound beacon    /    Upper crossing to 210 m within 85 m of center."));
            if(Id==4027)Line(TEXT("Return beacon    /    Diversion within 155 m of center at 45–100 m."));
            if(!E.Pay && !*E.Legacy && !Done.Contains(Game->WorkKey(Id,4)))
            {
                Line(TEXT("Claim one supply allowance"));
                for(const FName Item:{FName("Field dressing"),FName("Water and rations")})
                    Button(Item.ToString(),[this,State,Game,Ward,Id,Item]{
                        const FName Claim=Game->WorkKey(Id,4);
                        if(!Game->WorkComplete(Id) || State->CompletedObjectives.Contains(Claim))return;
                        if(!Ward->CanCarry(Item)){Message=TEXT("No pack space. Claim later.");Refresh();return;}
                        Ward->AddItem(Item);
                        State->CompletedObjectives.AddUnique(Claim);
                        Game->Checkpoint();
                        Message=TEXT("Supplies packed.");Refresh();
                    });
            }
            if(Id==1021)Line(TEXT("Glass service launch    /    Stand to sail for Graycap or crouch to take the dredger to Blackwater."));
            if(Id==1027)Line(TEXT("Southern cut surveyed    /    Southing 2250 to 2800."));
            if(Id==1019)Line(TEXT("Restored buoy    /    Channel margin extended by 150 cm on either side."));
            return;
        }
        if(*E.Legacy)return;
        if(!Game->WorkAvailable(Id))
        {
            Line(TEXT("Field team out of reach."));
            return;
        }
        if(Id!=Active)
        {
            Button(Active?TEXT("Track instead    /    Retain previous evidence"):TEXT("Track this assignment"),[this,Game,Id]{
                Game->SelectWork(Id);WorkDetail=0;Message.Reset();Refresh();
            });
            return;
        }
        const bool A=Done.Contains(Game->WorkKey(Id,1)),B=Done.Contains(Game->WorkKey(Id,2));
        const auto& First=Markers[Place(E,0)];
        const auto& Second=Markers[Place(E,1)];
        const auto* ProblemFile=Problem(Id);
        if(!A)Line(FString(TEXT("Search near    /    "))+UTF8_TO_TCHAR(First.Label));
        else if(Audit(E))Line(FString::Printf(TEXT("Draft serial    /    %d"),Serial(Id)-Correction(Id)));
        else if(E.Pay)Line(FString::Printf(TEXT("Collected    /    Packet %d"),Serial(Id)));
        else if(ProblemFile)Line(UTF8_TO_TCHAR(ProblemFile->A));
        const bool Desk=E.Pay && Game->AtWorkDesk(Id,Ward);
        if(E.Pay)Line(FString(TEXT("Return to    /    "))+UTF8_TO_TCHAR(Second.Label));
        else if(!B)Line(FString(TEXT("Second source    /    "))+UTF8_TO_TCHAR(Second.Label));
        else if(ProblemFile)Line(UTF8_TO_TCHAR(ProblemFile->B));
        if(Audit(E))Line(B?FString::Printf(TEXT("Apply ledger correction %+d to draft serial."),Correction(Id)):FString(TEXT("Inspect the amended ledger at the return point.")));
        if(A && (E.Pay?(Desk && (!Audit(E)||B)):B))
        {
            for(int i=0;i<3;++i)
            {
                const FString Label=E.Pay?FString::Printf(TEXT("Sign receipt %d    /    $%d"),Slip(Id,i),E.Pay):
                    FString(UTF8_TO_TCHAR(ProblemFile->Option[Choice(Id,i)]));
                Button(Label,[this,Game,Ward,Id,i]{
                    Message=Game->SettleWork(Id,i,Ward);Refresh();
                });
            }
        }
        else Line(TEXT("Inspect marked field material with E. Return here to review the evidence."));
    };
    const auto* Current=Lookup(Active);
    if(Current && bool(Current->Pay)==Jobs && Current->Id/1000==Part)
    {
        Show(*Current);
        Button(TEXT("Stand down    /    Keep collected material"),[this,Game]{Game->SelectWork(0);Message.Reset();Refresh();});
    }
    TArray<int> Visible;
    int Closed=0;
    for(int n=1;n<=(Jobs?120:30);++n)
    {
        const int Id=1000*Part+(Jobs?100:0)+n;
        const auto& E=*Lookup(Id);
        const bool Complete=Game->WorkComplete(Id);
        if(Complete)++Closed;
        if(Id==Active || (Jobs && *E.Legacy))continue;
        if(WorkPast?Complete:Game->WorkAvailable(Id))Visible.Add(Id);
    }
    Line(FString::Printf(TEXT("%s    /    %d of %d closed"),Jobs?TEXT("Side work"):TEXT("Operations"),Closed,Jobs?120:30),true);
    Button(WorkPast?TEXT("Show available work"):TEXT("Review completed files"),[this]{WorkPast=!WorkPast;WorkDetail=WorkPage=0;Refresh();});
    WorkPage=FMath::Clamp(WorkPage,0,FMath::Max(0,(Visible.Num()-1)/6));
    if(WorkPage)Button(TEXT("Previous six"),[this]{--WorkPage;WorkDetail=0;Refresh();});
    for(int j=WorkPage*6;j<FMath::Min(Visible.Num(),WorkPage*6+6);++j)
    {
        const int Id=Visible[j];
        const auto& E=*Lookup(Id);
        Button(FString(UTF8_TO_TCHAR(E.Title))+(E.Pay?FString::Printf(TEXT("    /    $%d"),E.Pay):FString()),[this,Id]{
            WorkDetail=WorkDetail==Id?0:Id;Refresh();
        });
        if(WorkDetail==Id)Show(E);
    }
    if(Visible.Num()>WorkPage*6+6)Button(TEXT("Next six"),[this]{++WorkPage;WorkDetail=0;Refresh();});
}
