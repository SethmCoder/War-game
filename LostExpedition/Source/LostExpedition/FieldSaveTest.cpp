#include "ExpeditionSaveGame.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CityRelief.h"
#include "Kismet/GameplayStatics.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FExpeditionFieldRoundTrip,
    "LostExpedition.Field.RecordRoundTrip",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FExpeditionFieldRoundTrip::RunTest(const FString& Parameters)
{
    (void)Parameters;
    auto* Original=NewObject<UExpeditionSaveGame>();
    Original->Inventory.Add("Field dressing",2);
    Original->EquippedWeapon="Machete";
    Original->Inventory.Add("Machete",1);
    Original->CompletedObjectives.Add("Searched.DC.Guard");
    Original->DiscoveredLocations.Add("Aviation");
    auto& R=Original->Records;
    R.MarketBalance=25;
    R.Recollections.Add("B2",3);
    R.Responses.Add("B2",2);
    R.Recollections.Add("F3",5);
    Original->CollectedPickups.Add("PK.Tools");
    Original->CompletedObjectives.Add("Job.Tools");
    Original->CompletedObjectives.Add("PK.Override");
    Original->CompletedObjectives.Add("City.PumpA");
    Original->Explored.Add(100);
    R.Water=32;
    R.Fracture=66;
    R.Burn=20;
    R.Bleed=.35f;
    R.Quick.Add(2,"Field dressing");
    R.Marks.Add("Sea3",FVector(502,15,22));
    R.File("Freight stamps",TEXT("Industrial"));
    R.File("Shift register",TEXT("Industrial"));
    R.Photos.FindOrAdd("Freight stamps").Pixels.Init(45,320*180*4);
    R.Reviewed=R.Analyzed=R.Pins=R.Archive;
    R.PinOrder.Add("Freight stamps",1);
    R.Links.Add(TEXT("Freight stamps|Shift register"),1);
    R.Notes.Add(TEXT("Freight stamps|Shift register"),TEXT("Compare dies"));
    R.Condition.Add("Carbine",72);
    R.Vessel.Add("Carbine",1);
    R.Fort.Add("Headlamp",1);
    TArray<uint8> Bytes;
    if (!TestTrue(TEXT("Serialize field progress"),UGameplayStatics::SaveGameToMemory(Original,Bytes))) return false;
    auto* Copy=Cast<UExpeditionSaveGame>(UGameplayStatics::LoadGameFromMemory(Bytes));
    if (!TestNotNull(TEXT("Deserialize field progress"),Copy)) return false;
    TestTrue(TEXT("All records match"),R.Same(Copy->Records));
    TestTrue(TEXT("No missing or duplicated stacks"),Original->Inventory.OrderIndependentCompareEqual(Copy->Inventory));
    TestTrue(TEXT("Discovery and search state"),Copy->CompletedObjectives==Original->CompletedObjectives &&
        Copy->DiscoveredLocations==Original->DiscoveredLocations && Copy->EquippedWeapon==Original->EquippedWeapon);
    TestTrue(TEXT("Side jobs and explored cells"),Copy->CollectedPickups==Original->CollectedPickups &&
        Copy->Explored==Original->Explored && Copy->Records.MarketBalance==25);
    Aegis::Trail Gallery;
    Gallery.Mission=10;
    Gallery.World.Flooded=true;
    for (const auto& Site:Aegis::Sites)
    {
        if (Site.Type!=Aegis::Pump) continue;
        const bool Discharge=std::string_view(Site.Event)=="City.PumpB";
        TestEqual(TEXT("Reload restores the correct gallery control"),
            Aegis::PumpAvailable(Gallery,Site,Copy->CompletedObjectives),Discharge);
    }
    auto& Legacy=Copy->Records;
    Legacy.File("Lift card",TEXT("North apron"));
    Legacy.Reviewed.Add("Lift card");
    Legacy.Analyzed.Add("Lift card");
    Legacy.Pins.Add("Lift card");
    Legacy.PinOrder.Add("Lift card",2);
    Legacy.Links.Add(TEXT("Lift card|Shift register"),0);
    Legacy.Notes.Add(TEXT("Freight stamps|Lift card"),TEXT("retired"));
    Legacy.RemoveRetiredCard();
    TestTrue(TEXT("Retired document removed without disturbing real evidence"),R.Same(Legacy));
    Copy->Records.Quick.Remove(2);
    TestFalse(TEXT("Unsaved change detected"),R.Same(Copy->Records));
    return true;
}
#endif
