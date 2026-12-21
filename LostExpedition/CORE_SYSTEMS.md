# The Lost Expedition • Game 1 core systems

**Status** — The offline rules passed both test runs. Unreal Engine 5.5 was unavailable. The C++ game module, Unreal Header Tool, rendering, input and disk saves still need an engine build and playtest. No game feature has been certified end to end in this pass.

## What changed

| Area | Existing foundation | Changes in this pass |
| --- | --- | --- |
| Interaction | Shared Blueprint and C++ prompts, range and line of sight, archive gate, pickups, conversations and objectives | Stationary cameras reuse the trace for up to 50 ms. An interaction refreshes the trace and rejects a changed or destroyed target. The Fort Ardent locker and light switch use the same interface. |
| Pack | Five categories, selection, weapon equipment, dressings, quantities and a scrollable UMG document reader | The locker grants one headlamp. Equipment can toggle it independently of weapons. The reader explains each document’s relevance and the pack marks critical items. |
| Navigation | Caller tracking, pause, save feedback and an unsaved progress dialog | Mouse clicks use the controller’s action handler. Back runs before Settings adjustments. Keyboard focus follows the title layout, and closing the reader uses the same Back route. |
| Combat HUD | Health, stamina, injury, objectives, interaction and cinematic suppression | Text fits available width. A weapon panel shows reload progress, ammo shortages, guard timing, attack direction, recovery and stamina cost. Guard perception distinguishes suspicion, detection and loss of sight. |
| Local map | Player, objectives, routes and landmark intelligence | Four-metre cells record travel. The fort plan reveals the wings. Archive and fort dressings use separate discovery keys. |
| Saves | Manual and checkpoint slots, alternating backups, Continue and collected IDs | Version 3 stores equipment and explored cells. The locker and light switch persist through objective flags. Unsaved progress checks include both new fields. |

## Compatibility and limitations

The reader accepts versions 1–3. For versions 1 and 2 it initializes gear and explored cells in memory and keeps inventory, documents, location names, mission IDs and pickup records. A subsequent successful save writes version 3. A legacy “Dressing” marker cannot identify a region, so uncollected dressings require rediscovery. A collected dressing stays collected. Invalid cell ranges and unowned equipped gear invalidate that save copy.

The map covers the existing campaign areas through Port Kestrel. The archive gate still opens automatically with its pass. NPCs and mission terminals still use their existing interaction points. The headlamp is the first wearable. Fort fixtures use placeholder geometry. A stationary prompt can lag a moving obstruction by up to one cache interval. Actual camera collision, focus, visibility and legibility need runtime review.

## Verification

From the Unreal directory, `python3 Tests/verify.py` and `python3 Tests/verify.py --sanitize` both passed. The latter enabled AddressSanitizer and UndefinedBehaviorSanitizer. The verifier checks art, audio, 34 input actions, five axes and source wiring. It compiles and executes 12 standalone C++17 suites.

- **Atlas, Interaction, Pack and Navigation** cover map math, unique discovery keys, range and obstruction decisions, locker ownership, catalog actions, document metadata and menu destinations.
- **Field, RaidCombat and Squad** cover perception, sight loss and reacquisition, eight direction labels, combat timing and squad rules.
- **BlackTide, Island and Kestrel** check campaign rules. **Preferences and Saves** check option values, accepted versions, migration defaults and backup selection. The tests simulate 500 alternating writes with a failed latest copy.
- Source assertions check routing and serialization assignments. They do not send physical clicks or read Unreal save files.

## Unreal 5.5 acceptance run

On a Mac with a compatible Xcode toolchain, run these commands from the directory containing LostExpedition.uproject. Adjust UE to the installed engine path.

```sh
UE="/Users/Shared/Epic Games/UE_5.5"
"$UE/Engine/Build/BatchFiles/Mac/Build.sh" LostExpeditionEditor Mac Development -Project="$PWD/LostExpedition.uproject" -WaitMutex
open LostExpedition.uproject
```

Run `Art/import_expedition.py` from the editor’s Python script menu for materials and sound. Select **Standalone Game** so editor shortcuts do not capture gameplay inputs. Use copies of older saves for migration tests.

1. From title, open Settings and click Back. Repeat with Esc and F1. From pause, repeat and verify the game stays paused. Navigate by arrows and Enter. Confirm that clicking does not fire a weapon.
2. Start Black Tide. Watch and skip the cinematic on separate runs. Check HUD suppression and input restoration. Aim at the locked door, pass, dressing and dossier. Test E and the first mouse thumb button within 2.5 m, behind cover, out of range and while switching targets.
3. Fire, reload, exhaust the magazine, take damage and break sight. Verify the weapon states and detection cues. Check 1280×720, 1920×1080 and 3440×1440 for overlaps.
4. Extract and reach Fort Ardent. Open the rear workshop locker twice. Equip the headlamp under Tab → Equipment and operate the gold corridor switch. Test the machete, dodge, block, parry and a dressing. Read the operations plan, scroll, return to the same row and restore the receiver.
5. Open M before and after exploring. Check route reveals, optional supplies and the port expansion. Test Imani, the clinic, the courier and the ledger objectives using the [campaign checklist](README.md).
6. Save with F5. Move and change gear, then test cancel, discard and save on return to title. Compare F9 manual load, F8 checkpoint and C Continue after restarting. Verify position, items, document text, health, ammo, lights, explored cells, objectives and absence of duplicate loot. Repeat with copies of v1 and v2 saves, then reload the resulting v3 save.

## File list

Paths are relative to Unreal/.

**Created**

- `CORE_SYSTEMS.md`
- `Source/LostExpedition/FortFixture.cpp`
- `Source/LostExpedition/FortFixture.h`

**Modified**

- `README.md`
- `Source/LostExpedition/BlackTide.cpp`
- `Source/LostExpedition/ExpeditionCharacter.cpp`
- `Source/LostExpedition/ExpeditionCharacter.h`
- `Source/LostExpedition/ExpeditionGameInstance.cpp`
- `Source/LostExpedition/ExpeditionGameInstance.h`
- `Source/LostExpedition/ExpeditionGameMode.h`
- `Source/LostExpedition/ExpeditionHUD.cpp`
- `Source/LostExpedition/ExpeditionPlayerController.cpp`
- `Source/LostExpedition/ExpeditionSaveGame.h`
- `Source/LostExpedition/FieldCatalog.h`
- `Source/LostExpedition/FieldReader.cpp`
- `Source/LostExpedition/FieldSense.h`
- `Source/LostExpedition/InteractionRules.h`
- `Source/LostExpedition/IslandEnvironment.cpp`
- `Source/LostExpedition/Kestrel.cpp`
- `Source/LostExpedition/LocalAtlas.h`
- `Source/LostExpedition/LocalMap.cpp`
- `Source/LostExpedition/PackActions.cpp`
- `Source/LostExpedition/PanelNavigation.cpp`
- `Source/LostExpedition/RaidCombat.h`
- `Source/LostExpedition/SaveRules.h`
- `Source/LostExpedition/WhiteRain.cpp`
- `Tests/Atlas.cpp`
- `Tests/Interaction.cpp`
- `Tests/Pack.cpp`
- `Tests/RaidCombat.cpp`
- `Tests/Saves.cpp`
- `Tests/verify.py`
