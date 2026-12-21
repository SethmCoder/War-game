#include "ExpeditionSaveGame.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/StaticMesh.h"
#include "Sound/SoundWave.h"
#include "Materials/MaterialInterface.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBlackTideRoundTrip,"BlackTide.Mission.Checkpoint",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBlackTideRoundTrip::RunTest(const FString& Parameters)
{
    (void)Parameters;
    auto* Save=NewObject<UExpeditionSaveGame>();
    Save->View=FRotator(-8,40,0);
    Save->PlayerTransform=FTransform(Save->View,FVector(3070,100,100));
    Save->CollectedPickups.Add("BT.Pass");
    Save->CompletedObjectives.Add("BT.Bypass");
    Save->CompletedObjectives.Add("BT.Hold");
    Save->Inventory.Add("Field dressing",1);
    Save->Health=61;
    Save->Magazine=7;
    TArray<uint8> Bytes;
    if(!TestTrue(TEXT("Serialize"),UGameplayStatics::SaveGameToMemory(Save,Bytes)))return false;
    auto* Restored=Cast<UExpeditionSaveGame>(UGameplayStatics::LoadGameFromMemory(Bytes));
    if(!TestNotNull(TEXT("Restore"),Restored))return false;
    TestTrue(TEXT("Mission and squad"),Restored->CompletedObjectives==Save->CompletedObjectives &&
        Restored->CollectedPickups==Save->CollectedPickups);
    TestTrue(TEXT("Player"),Restored->PlayerTransform.Equals(Save->PlayerTransform) &&
        Restored->View.Equals(Save->View) && Restored->Health==61 && Restored->Magazine==7 &&
        Restored->Inventory.FindRef("Field dressing")==1);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBlackTideAssets,"BlackTide.Mission.ImportedAssets",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBlackTideAssets::RunTest(const FString& Parameters)
{
    (void)Parameters;
    TestNotNull(TEXT("ammo_box"),LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/ammo_box/SM_ammo_box.SM_ammo_box")));
    TestNotNull(TEXT("barrel_03"),LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/barrel_03/SM_barrel_03.SM_barrel_03")));
    TestNotNull(TEXT("concrete_road_barrier_02"),LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/concrete_road_barrier_02/SM_concrete_road_barrier_02.SM_concrete_road_barrier_02")));
    TestNotNull(TEXT("desk_lamp_arm_01"),LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/desk_lamp_arm_01/SM_desk_lamp_arm_01.SM_desk_lamp_arm_01")));
    TestNotNull(TEXT("fern_02_0"),LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/fern_02_0/SM_fern_02_0.SM_fern_02_0")));
    TestNotNull(TEXT("fern_02_2"),LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/fern_02_2/SM_fern_02_2.SM_fern_02_2")));
    TestNotNull(TEXT("hand_truck"),LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/hand_truck/SM_hand_truck.SM_hand_truck")));
    TestNotNull(TEXT("hanging_industrial_lamp"),LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/hanging_industrial_lamp/SM_hanging_industrial_lamp.SM_hanging_industrial_lamp")));
    TestNotNull(TEXT("industrial_wall_lamp"),LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/industrial_wall_lamp/SM_industrial_wall_lamp.SM_industrial_wall_lamp")));
    TestNotNull(TEXT("island_tree_01"),LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/island_tree_01/SM_island_tree_01.SM_island_tree_01")));
    TestNotNull(TEXT("island_tree_02"),LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/island_tree_02/SM_island_tree_02.SM_island_tree_02")));
    TestNotNull(TEXT("island_tree_03"),LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/island_tree_03/SM_island_tree_03.SM_island_tree_03")));
    TestNotNull(TEXT("medical_box"),LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/medical_box/SM_medical_box.SM_medical_box")));
    TestNotNull(TEXT("metal_jerrycan_green"),LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/metal_jerrycan_green/SM_metal_jerrycan_green.SM_metal_jerrycan_green")));
    TestNotNull(TEXT("metal_office_desk"),LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/metal_office_desk/SM_metal_office_desk.SM_metal_office_desk")));
    TestNotNull(TEXT("metal_tool_chest"),LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/metal_tool_chest/SM_metal_tool_chest.SM_metal_tool_chest")));
    TestNotNull(TEXT("portable_generator"),LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/portable_generator/SM_portable_generator.SM_portable_generator")));
    TestNotNull(TEXT("vintage_radio_transceiver"),LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/vintage_radio_transceiver/SM_vintage_radio_transceiver.SM_vintage_radio_transceiver")));
    TestNotNull(TEXT("wooden_military_crate"),LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/wooden_military_crate/SM_wooden_military_crate.SM_wooden_military_crate")));
    TestNotNull(TEXT("worn_metal_rack"),LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/worn_metal_rack/SM_worn_metal_rack.SM_worn_metal_rack")));
    TestNotNull(TEXT("cracked_concrete_wall"),LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/Materials/M_cracked_concrete_wall.M_cracked_concrete_wall")));
    TestNotNull(TEXT("asphalt_02"),LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/Materials/M_asphalt_02.M_asphalt_02")));
    TestNotNull(TEXT("corrugated_iron"),LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/Materials/M_corrugated_iron.M_corrugated_iron")));
    TestNotNull(TEXT("Canopy"),LoadObject<USoundWave>(nullptr,TEXT("/Game/Expedition/Shared/Audio/Canopy.Canopy")));
    TestNotNull(TEXT("Breakers"),LoadObject<USoundWave>(nullptr,TEXT("/Game/Expedition/Shared/Audio/Breakers.Breakers")));
    TestNotNull(TEXT("Carbine"),LoadObject<USoundWave>(nullptr,TEXT("/Game/Expedition/Shared/Audio/Carbine.Carbine")));
    TestNotNull(TEXT("Impact"),LoadObject<USoundWave>(nullptr,TEXT("/Game/Expedition/Shared/Audio/Impact.Impact")));
    TestNotNull(TEXT("Step"),LoadObject<USoundWave>(nullptr,TEXT("/Game/Expedition/Shared/Audio/Step.Step")));
    TestNotNull(TEXT("Receiver"),LoadObject<USoundWave>(nullptr,TEXT("/Game/Expedition/Shared/Audio/Receiver.Receiver")));
    return true;
}
#endif
