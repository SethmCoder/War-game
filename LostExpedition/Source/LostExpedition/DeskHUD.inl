// Included in DrawHUD after resolving player, scale and scene visibility.
if(PC->Panel=="Inquiry")
{
    const auto& Board=Raid->Inquiry;
    const auto* File=FieldInquiry::Lookup(Board.Current);
    if(!File)return;
    const auto& Flags=PC->GetGameInstance<UExpeditionGameInstance>()->CompletedObjectives;
    const float X=(W-1080*S)*.5f,Y=(H-580*S)*.5f;
    DrawRect(Ink,0,0,W,H);
    DrawRect(FLinearColor(.82f,.78f,.65f),X,Y,1080*S,580*S);
    DrawRect(FLinearColor(.44f,.13f,.065f),X,Y,10*S,580*S);
    auto Print=[&](const FString& Line,float Row,float Size)
    {
        float Width=0,Height=0;
        GetTextSize(Line,Width,Height,nullptr,Size*S);
        DrawText(Line,FLinearColor(.022f,.048f,.042f),X+48*S,Y+Row*S,nullptr,
            Size*S*FMath::Min(1.f,975*S/FMath::Max(Width,1.f)));
    };
    Print(Board.Remote?TEXT("FIELD RECORD    /    SECOND SOURCE"):TEXT("FIELD RECORD    /    ORIGINAL"),34,1.25f);
    Print(UTF8_TO_TCHAR(File->Name),76,2.25f);
    const char* Record=Board.Remote?File->Remote:File->Local;
    Print(UTF8_TO_TCHAR(Record),151,1.47f);
    for(int Key=1;Key<=3;++Key)
    {
        const char* Action=FieldInquiry::Option(*File,Board.Remote,Key);
        Print(FString::Printf(TEXT("%d       %s"),Key,UTF8_TO_TCHAR(Action)),172+Key*58,1.55f);
    }
    auto Hit=[&](int Digit,float Left,float Top,float Width)
    {
        AddHitBox(FVector2D(X+Left*S,Y+Top*S),FVector2D(Width*S,45*S),
            FName(*FString::Printf(TEXT("Proof%d"),Digit)),true,4);
    };
    for(int i=1;i<=3;++i)Hit(i,36,165+i*58,1000);
    Hit(0,870,500,190);
    if(Board.Current>=100)Hit(4,280,500,540);
    Hit(5,35,446,900);
    Print(Board.Response,401,1.25f);
    if(Flags.Contains(FExpeditionDesk::Token(Board.Current,Board.Remote?5:6)))Print(TEXT("5    Compare the other record"),456,1.15f);
    else Print(Board.Current<100?TEXT("Different sites hold different accounts."):
        TEXT("Related records can support a second account. Review the tablet for leads."),456,1.15f);
    Print(TEXT("1 - 3    Commit"),513,1.15f);
    if(Board.Current>=100)DrawText(TEXT("4    Stand and fight"),Ink,X+330*S,Y+513*S,nullptr,1.15f*S);
    DrawText(TEXT("0    Leave"),Ink,X+908*S,Y+513*S,nullptr,1.15f*S);
    return;
}
