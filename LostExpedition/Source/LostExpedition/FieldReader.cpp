#include "FieldReader.h"
#include "FieldCatalog.h"
#include "Namarra.h"
#include "WardHistory.h"
#include "FieldOps.h"
#include "Engine/Texture2D.h"
#include "Widgets/Images/SImage.h"
#include "ExpeditionGameInstance.h"
#include "Engine/World.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Text/STextBlock.h"
#include "Styling/CoreStyle.h"

TSharedRef<SWidget> UFieldReader::Paper()
{
    const auto& Item=Pack::Find(TCHAR_TO_UTF8(*Document.ToString()));
    TSharedRef<SVerticalBox> Content=SNew(SVerticalBox);
    auto Line=[&](const char* Value,int Size,FLinearColor Colour)
    {
        if (!*Value) return;
        Content->AddSlot().AutoHeight().Padding(0,0,0,15)
        [
            SNew(STextBlock).Text(FText::FromString(UTF8_TO_TCHAR(Value)))
            .Font(FCoreStyle::GetDefaultFontStyle("Regular",Size))
            .ColorAndOpacity(Colour).WrapTextAt(780.f)
        ];
    };
    const auto Kind=FieldOps::Classify(Item.Name);
    const bool Radio=Kind==FieldOps::Communications;
    const FLinearColor Type=Radio ? FLinearColor(.65,1,.75) : FLinearColor(.91,.94,.88);
    const auto& Records=GetWorld()->GetGameInstance<UExpeditionGameInstance>()->Records;
    if (const auto* Image=Records.Photos.Find(Document); Image && Image->Valid())
    {
        if (!Photo)
        {
            Photo=UTexture2D::CreateTransient(320,180,PF_B8G8R8A8);
            auto& Data=Photo->GetPlatformData()->Mips[0].BulkData;
            void* Dest=Data.Lock(LOCK_READ_WRITE);
            FMemory::Memcpy(Dest,Image->Pixels.GetData(),Image->Pixels.Num());
            Data.Unlock();
            Photo->UpdateResource();
            Print.SetResourceObject(Photo);
            Print.DrawAs=ESlateBrushDrawType::Image;
        }
        Content->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0,0,0,12)
            [SNew(SBox).WidthOverride(576+96*Zoom).HeightOverride(324+54*Zoom)[SNew(SImage).Image(&Print)]];
    }
    Line(FieldOps::Sections[Kind],12,Type);
    // The physical tags use the same paired three-stroke mark as the recovered forms.
    if (Document=="Legacy inscription" || Document=="Sample provenance" || Document=="Shift register" ||
        Document=="Trial register" || Document=="Final transfer" || Document=="Routing register")
    {
        auto Seal=SNew(SHorizontalBox);
        const FLinearColor Ink=Kind==FieldOps::Research ? FLinearColor(.29,.8,.68) : FLinearColor(.9,.56,.23);
        for (int i=0;i<6;++i)
        {
            Seal->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(i==3 ? 17.f : 3.f,0,3,0)
            [
                SNew(SBox).WidthOverride(5).HeightOverride(i%3==1 ? 32 : 21)
                [SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(Ink)]
            ];
        }
        Seal->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(24,0)
        [
            SNew(STextBlock).Text(FText::FromString(Kind==FieldOps::Research ? TEXT("17   /   INTAKE") : TEXT("K-47   /   DUPLICATE")))
                .ColorAndOpacity(Ink).Font(FCoreStyle::GetDefaultFontStyle("Bold",14))
        ];
        Content->AddSlot().AutoHeight().Padding(0,0,0,16)[Seal];
    }
    Line(Item.Title,23,FLinearColor(1,.69,.24));
    Line(Item.Source,14,FLinearColor(.8,.84,.84));
    Line(Item.Found,13,FLinearColor(.62,.69,.69));
    TArray<FString> Lines;
    FString(UTF8_TO_TCHAR(Item.Body)).ParseIntoArray(Lines,TEXT("\n\n"),true);
    Sheets=FMath::Max(1,(Lines.Num()+2)/3);
    Leaf=FMath::Clamp(Leaf,0,Sheets-1);
    for (int i=3*Leaf;i<FMath::Min(Lines.Num(),3*Leaf+3);++i)
        Line(TCHAR_TO_UTF8(*Lines[i]),16+Zoom*4,Type);
    if (Kind==FieldOps::Maps)
    {
        if (Document=="Operations map") Line("N   |   Barracks     Stores\n    =======================   Yard\nS   |   Workshop     Service",16+Zoom*4,Type);
        if (Document=="Partial chart") Line("Blackwater     .   .   .   .      /      ?\n                         Soundings end",16+Zoom*4,Type);
    }
    if (Document=="Personnel binder")
    {
        Sheets=Namarra::Count;
        Leaf=Pack::Cycle(ProfilePage,0,Sheets);
        const auto& Person=Namarra::Roster[Leaf];
        Line(Leaf==1?History::WardProfile.Name:Person.Name,21+Zoom*2,Type);
        Line(Person.Post,17,Type);
        Line(Leaf<Namarra::Military ? "MILITARY   /   ID print pending" : "CIVILIAN   /   ID print pending",12,Type);
        Line(Person.History,16+Zoom*3,Type);
        Line("PREPARATION    /    HANDWRITTEN",12,FLinearColor(1,.69,.24));
        Line(Person.Note,16+Zoom*3,Type);
    }
    const FString End=FString::Printf(TEXT("SHEET   %d / %d"),Leaf+1,Sheets);
    Line(TCHAR_TO_UTF8(*End),12,Type);
    return SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
        .BorderBackgroundColor(Radio ? FLinearColor(.018,.076,.06) : Kind==FieldOps::Logistics ?
            FLinearColor(.045,.078,.116) : FLinearColor(.082,.069,.048)).Padding(32)
        [
            SAssignNew(Page,SScrollBox)
            +SScrollBox::Slot()[Content]
        ];
}
TSharedRef<SWidget> UFieldReader::RebuildWidget()
{
    return SNew(SScaleBox).Visibility(EVisibility::SelfHitTestInvisible).Stretch(EStretch::ScaleToFit)
    [
        SNew(SBox).Visibility(EVisibility::SelfHitTestInvisible).WidthOverride(1280).HeightOverride(720)
        .Padding(FMargin(190,62,190,126))
        [
            SAssignNew(Frame,SBox)[Paper()]
        ]
    ];
}
void UFieldReader::TurnPage(int32 Step)
{
    Leaf=Pack::Cycle(Leaf,Step,Sheets);
    ProfilePage=Leaf;
    if (Frame.IsValid()) Frame->SetContent(Paper());
}
void UFieldReader::Magnify()
{
    Zoom=(Zoom+1)%3;
    TurnPage(0);
}
void UFieldReader::RotatePaper()
{
    Flipped=!Flipped;
    SetRenderTransformAngle(Flipped ? 180.f : 0.f);
}
void UFieldReader::Scroll(float Distance)
{
    if (Page.IsValid()) Page->SetScrollOffset(FMath::Clamp(Page->GetScrollOffset()+Distance,0.f,Page->GetScrollOffsetOfEnd()));
}
void UFieldReader::ReleaseSlateResources(bool ReleaseChildren)
{
    Super::ReleaseSlateResources(ReleaseChildren);
    Frame.Reset();
    Page.Reset();
}
