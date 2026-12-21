#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Styling/SlateBrush.h"
#include "FieldReader.generated.h"

UCLASS()
class LOSTEXPEDITION_API UFieldReader : public UUserWidget
{
    GENERATED_BODY()
public:
    FName Document;
    void Scroll(float Distance);
    void TurnPage(int32 Step);
    void Magnify();
    void RotatePaper();
    int32 ProfilePage=0;
    int32 Leaf=0,Sheets=1,Zoom=0;
    bool Flipped=false;
    TSharedRef<SWidget> Paper();
    TSharedPtr<class SBox> Frame;
    virtual TSharedRef<SWidget> RebuildWidget() override;
    virtual void ReleaseSlateResources(bool ReleaseChildren) override;
private:
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> Photo;
    FSlateBrush Print;
    TSharedPtr<class SScrollBox> Page;
};
