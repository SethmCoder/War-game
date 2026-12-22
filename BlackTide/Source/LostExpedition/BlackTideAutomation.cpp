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
    Save->PlayerTransform=FTransform(Save->View,FVector(825,0,-1900));
    Save->CollectedPickups.Add("BT.Pass");
    Save->CompletedObjectives.Add("BT.Bypass");
    Save->CompletedObjectives.Add("BT.Base");
    Save->CompletedObjectives.Add("BT.Descent");
    Save->CompletedObjectives.Add("BT.Research");
    Save->CompletedObjectives.Add("BT.Dispatch");
    Save->CompletedObjectives.Add("BT.Vault");
    Save->CompletedObjectives.Add("BT.Wild.-16.0");
    Save->DiscoveredLocations.Add("F-4 Vault");
    Save->CompletedObjectives.Add("BT.Hold");
    Save->Inventory.Add("Field dressing",1);
    Save->Health=61;
    Save->Magazine=7;
    TArray<uint8> Bytes;
    if(!TestTrue(TEXT("Serialize"),UGameplayStatics::SaveGameToMemory(Save,Bytes)))return false;
    auto* Restored=Cast<UExpeditionSaveGame>(UGameplayStatics::LoadGameFromMemory(Bytes));
    if(!TestNotNull(TEXT("Restore"),Restored))return false;
    TestTrue(TEXT("Mission and squad"),Restored->CompletedObjectives==Save->CompletedObjectives &&
        Restored->DiscoveredLocations==Save->DiscoveredLocations && Restored->CollectedPickups==Save->CollectedPickups);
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
    TestNotNull(TEXT("drawer_cabinet"),LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/drawer_cabinet/SM_drawer_cabinet.SM_drawer_cabinet")));
    TestNotNull(TEXT("metal_stool_01"),LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/metal_stool_01/SM_metal_stool_01.SM_metal_stool_01")));
    TestNotNull(TEXT("metal_toolbox"),LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/metal_toolbox/SM_metal_toolbox.SM_metal_toolbox")));
    TestNotNull(TEXT("old_military_compressor"),LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/old_military_compressor/SM_old_military_compressor.SM_old_military_compressor")));
    TestNotNull(TEXT("power_box_01"),LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/power_box_01/SM_power_box_01.SM_power_box_01")));
    TestNotNull(TEXT("tool_cart"),LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/tool_cart/SM_tool_cart.SM_tool_cart")));
    TestNotNull(TEXT("wooden_crate_01"),LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/wooden_crate_01/SM_wooden_crate_01.SM_wooden_crate_01")));
    TestNotNull(TEXT("rock_moss_set_01_0"),LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/rock_moss_set_01_0/SM_rock_moss_set_01_0.SM_rock_moss_set_01_0")));
    TestNotNull(TEXT("rock_moss_set_01_1"),LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/rock_moss_set_01_1/SM_rock_moss_set_01_1.SM_rock_moss_set_01_1")));
    TestNotNull(TEXT("rock_moss_set_01_3"),LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/rock_moss_set_01_3/SM_rock_moss_set_01_3.SM_rock_moss_set_01_3")));
    TestNotNull(TEXT("rock_moss_set_01_4"),LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/rock_moss_set_01_4/SM_rock_moss_set_01_4.SM_rock_moss_set_01_4")));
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
    TestNotNull(TEXT("blue_metal_plate"),LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/Materials/M_blue_metal_plate.M_blue_metal_plate")));
    TestNotNull(TEXT("brown_mud_leaves_01"),LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/Materials/M_brown_mud_leaves_01.M_brown_mud_leaves_01")));
    TestNotNull(TEXT("concrete_block_wall"),LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/Materials/M_concrete_block_wall.M_concrete_block_wall")));
    TestNotNull(TEXT("concrete_debris"),LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/Materials/M_concrete_debris.M_concrete_debris")));
    TestNotNull(TEXT("concrete_pavement"),LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/Materials/M_concrete_pavement.M_concrete_pavement")));
    TestNotNull(TEXT("concrete_slab_wall"),LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/Materials/M_concrete_slab_wall.M_concrete_slab_wall")));
    TestNotNull(TEXT("damaged_concrete_floor"),LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/Materials/M_damaged_concrete_floor.M_damaged_concrete_floor")));
    TestNotNull(TEXT("gravel_floor"),LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/Materials/M_gravel_floor.M_gravel_floor")));
    TestNotNull(TEXT("painted_concrete"),LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/Materials/M_painted_concrete.M_painted_concrete")));
    TestNotNull(TEXT("rock_wall_03"),LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/Materials/M_rock_wall_03.M_rock_wall_03")));
    TestNotNull(TEXT("rubber_tiles"),LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/Materials/M_rubber_tiles.M_rubber_tiles")));
    TestNotNull(TEXT("rusted_shutter"),LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/Materials/M_rusted_shutter.M_rusted_shutter")));
    TestNotNull(TEXT("rusty_metal"),LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/Materials/M_rusty_metal.M_rusty_metal")));
    TestNotNull(TEXT("concrete_moss"),LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/Materials/M_concrete_moss.M_concrete_moss")));
    TestNotNull(TEXT("forest_floor"),LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/Materials/M_forest_floor.M_forest_floor")));
    TestNotNull(TEXT("muddy_tracks"),LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/Materials/M_muddy_tracks.M_muddy_tracks")));
    TestNotNull(TEXT("gravel_road"),LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/Materials/M_gravel_road.M_gravel_road")));
    TestNotNull(TEXT("hangar_concrete_floor"),LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/Materials/M_hangar_concrete_floor.M_hangar_concrete_floor")));
    TestNotNull(TEXT("metal_grate_rusty"),LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/Materials/M_metal_grate_rusty.M_metal_grate_rusty")));
    TestNotNull(TEXT("concrete_panels"),LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/Materials/M_concrete_panels.M_concrete_panels")));
    TestNotNull(TEXT("green_metal_rust"),LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/Materials/M_green_metal_rust.M_green_metal_rust")));
    TestNotNull(TEXT("concrete_floor_painted"),LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/Materials/M_concrete_floor_painted.M_concrete_floor_painted")));
    TestNotNull(TEXT("anti_slip_concrete"),LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/Materials/M_anti_slip_concrete.M_anti_slip_concrete")));
    TestNotNull(TEXT("metal_plate"),LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/Materials/M_metal_plate.M_metal_plate")));
    TestNotNull(TEXT("rusty_corrugated_iron"),LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Expedition/Shared/Scenery/Materials/M_rusty_corrugated_iron.M_rusty_corrugated_iron")));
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
