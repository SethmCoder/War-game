#pragma once
#include "CoreMinimal.h"
#include "FieldRecords.generated.h"

USTRUCT()
struct FFieldImage
{
    GENERATED_BODY()
    enum { Width=320, Height=180 };
    UPROPERTY() TArray<uint8> Pixels;
    bool Valid() const { return Pixels.Num()==Width*Height*4; }
    bool operator==(const FFieldImage& B) const { return Pixels==B.Pixels; }
};

// Retain the original reflected names only to recover saves made off the deck.
USTRUCT()
struct FDeckFlight
{
    GENERATED_BODY()
    UPROPERTY() bool Aboard=false;
};

USTRUCT()
struct FFieldRecords
{
    GENERATED_BODY()
    UPROPERTY() FDeckFlight Flight;
    // 1 unlocked, 2-4 current beat, 5 recalled. Missing keys have never been encountered.
    UPROPERTY() TMap<FName,int32> Recollections;
    UPROPERTY() TMap<FName,int32> Responses;
    UPROPERTY() int32 MarketBalance=0;
    UPROPERTY() bool Helming=false;
    UPROPERTY() FVector PassagePose=FVector(6710,-540,0);
    UPROPERTY() float PassageSpeed=0;
    UPROPERTY() float Water=100;
    UPROPERTY() float Bleed=0;
    UPROPERTY() float Burn=0;
    UPROPERTY() float Fracture=0;
    UPROPERTY() TMap<int32,FName> Quick;
    UPROPERTY() TMap<FName,FVector> Marks;
    UPROPERTY() TMap<FName,FString> Acquired;
    UPROPERTY() TArray<FName> Reviewed;
    UPROPERTY() TMap<FName,int32> PinOrder;
    void File(FName Key,const FString& Location)
    {
        if (!Archive.Contains(Key))
            Acquired.Add(Key,Location+TEXT("   /   ")+FDateTime::UtcNow().ToString(TEXT("%Y-%m-%d %H:%M UTC")));
        Archive.AddUnique(Key);
    }
    // Discard retired instructions and their board references before validating links.
    void RemoveRetiredCard()
    {
        const FName Key("Lift card");
        Archive.Remove(Key);
        Reviewed.Remove(Key);
        Analyzed.Remove(Key);
        Pins.Remove(Key);
        PinOrder.Remove(Key);
        Acquired.Remove(Key);
        Fort.Remove(Key);
        Vessel.Remove(Key);
        for (auto It=Quick.CreateIterator();It;++It)
            if (It.Value()==Key) It.RemoveCurrent();
        auto Purge=[Key](auto& Table)
        {
            for (auto It=Table.CreateIterator();It;++It)
            {
                FString A,B;
                if (It.Key().Split(TEXT("|"),&A,&B) && (FName(*A)==Key || FName(*B)==Key))
                    It.RemoveCurrent();
            }
        };
        Purge(Links);
        Purge(Notes);
    }
    void Recover() { Water=100; Bleed=Burn=Fracture=0; }
    UPROPERTY() TMap<FName,FFieldImage> Photos;
    UPROPERTY() TArray<FName> Archive;
    UPROPERTY() TArray<FName> Analyzed;
    UPROPERTY() TArray<FName> Pins;
    UPROPERTY() TMap<FString,FString> Notes;
    UPROPERTY() TMap<FString,int32> Links;
    UPROPERTY() TMap<FName,int32> Fort;
    UPROPERTY() TMap<FName,int32> Vessel;
    UPROPERTY() TMap<FName,int32> Condition;
    UPROPERTY() TMap<FName,FVector> DropPositions;
    UPROPERTY() TMap<FName,FName> Dropped;
    bool Same(const FFieldRecords& B) const
    {
        return MarketBalance==B.MarketBalance && Recollections.OrderIndependentCompareEqual(B.Recollections) &&
            Responses.OrderIndependentCompareEqual(B.Responses) && Helming==B.Helming && PassagePose==B.PassagePose && PassageSpeed==B.PassageSpeed && Bleed==B.Bleed && Water==B.Water && Burn==B.Burn && Fracture==B.Fracture &&
            Quick.OrderIndependentCompareEqual(B.Quick) && Marks.OrderIndependentCompareEqual(B.Marks) &&
            Acquired.OrderIndependentCompareEqual(B.Acquired) && Reviewed==B.Reviewed &&
            PinOrder.OrderIndependentCompareEqual(B.PinOrder) && Dropped.OrderIndependentCompareEqual(B.Dropped) && DropPositions.OrderIndependentCompareEqual(B.DropPositions) &&
            Photos.OrderIndependentCompareEqual(B.Photos) && Archive==B.Archive && Analyzed==B.Analyzed && Pins==B.Pins &&
            Notes.OrderIndependentCompareEqual(B.Notes) && Links.OrderIndependentCompareEqual(B.Links) &&
            Fort.OrderIndependentCompareEqual(B.Fort) && Vessel.OrderIndependentCompareEqual(B.Vessel) &&
            Condition.OrderIndependentCompareEqual(B.Condition);
    }
    int32 Quality(FName Item) const { const int32* V=Condition.Find(Item); return V ? *V : 100; }
};
