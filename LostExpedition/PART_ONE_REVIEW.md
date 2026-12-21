# Part One review and test matrix

The active native project is LostExpedition.uproject, using Unreal Engine 5.5. Work is confined to the existing Part One campaign. The earlier Unity and Godot implementations remain historical references.

## What was already present

The game had a visibility trace and a native interaction event, item quantities keyed by FName, eight directional cuts, carbine and stamina rules, a Canvas HUD, keyboard shortcuts, settings, optional widget classes and two rotating save slots. These remain in use. The original Settings handler already checked its caller in most paths. The reported mouse bug could not be reproduced without the engine. Back now has one explicit destination rule for both input paths.

## Implementation stages

Files below are relative to Source/LostExpedition unless otherwise noted. Each test listed in this table ran offline. The last column lists unverified behavior.

| Stage | Files and changes | Checks run | Requires Unreal |
|---|---|---|---|
| 1. Interaction | ExpeditionInteractable, InteractionRules, ExpeditionPickup, ArchiveDoor, ExpeditionCharacter, ExpeditionHUD, BlackTide, Config/DefaultInput.ini. Replaced the HUD pickup cast with a contextual interface, added the locked door and shared the trace within each frame. | Interaction, input mapping and source checks | Crosshair stability, mouse button, line of sight and actual traces |
| 2. Feedback | ExpeditionPickup, ExpeditionGameMode, BlackTide. Added denial reasons, temporary notices and a checkpoint for the optional Black Tide dressing. Kept the original mission checkpoints and unique IDs. | Interaction, Island, Kestrel, Saves | Collection and actor visibility after disk reload |
| 3. Inventory | FieldCatalog, PackActions, FieldReader, ExpeditionPlayerController, ExpeditionHUD, PlayerOptions, LostExpedition.Build.cs. Added categorized selection and a native UMG reader with a Slate scroll box. The expanded dossier is new in-game prose based on existing story notes. Existing inventory keys and save version remain unchanged. | Pack and source checks | Document layout, focus, wheel, use and equip |
| 4. Navigation | PanelRules, PanelNavigation, ExpeditionPlayerController, ExpeditionGameInstance, PlayerOptions, ExpeditionHUD. Added caller-aware Back, focused actions, disabled pawn input in panels and compare against the most recent successful save or load before exiting. | Navigation, Saves | Click dispatch, actual pause, save failure and restart |
| 5. HUD and combat | ExpeditionHUD, CombatMovement, ExpeditionCharacter. Centered panel and hitbox coordinates, labeled depletion bars, retained hit and lock cues, added dodge, aiming, blade phase and ammo feedback. | RaidCombat, Atlas layout arithmetic, source checks | Actual font bounds, animation timing and aspect ratios |
| 6. Map | LocalAtlas, LocalMap, ExpeditionHUD, ExpeditionGameMode, BlackTide. Local coordinates, routes and optional markers use campaign flags and visits sampled four times per second. Visits use the existing discovery array. | Atlas, Island, Kestrel | Marker alignment and persistence after saving |
| 7. Preferences | PreferenceRules, PlayerOptions, ExpeditionPlayerController. Kept all nine preferences. Clamped damaged values, quantized sliders, handled non-preset FPS and confirmed display changes. | Preferences and config source checks | Restart and platform display support |
| 8. Animation | ExpeditionAnimInstance, ExpeditionCharacter, ArchiveGuard, CombatMovement. Added game-thread pose data, including landing and successful parry pulses. Kept the procedural body. | Field, RaidCombat and source checks | Skeletal asset, animation graph, retargeting and playback |
| 9. Entrypoints | Root README, Unreal README, site/index.html and site/styles.css. Identified the native project and labeled the original browser wrapper. | Parsed iframe label, checked link destination and existing web export | Browser rendering and deployment |
| 10. Regression | Tests/verify.py plus Atlas, Interaction, Navigation, Pack and Preferences. Retained BlackTide, Field, Island, Kestrel, RaidCombat, Saves and Squad. | All 12 compiled and ran with clang++ in normal and sanitizer runs. Checked 34 action names, five axes, nine WAVs and six JPEGs. | UHT, module compilation, packaging and playtesting |

## Verification boundary

The offline commands were `python3 Tests/verify.py` and `python3 Tests/verify.py --sanitize` from Unreal/. Sanitizers apply only to the standalone C++ test binaries. Textual integration assertions check source wiring. No UE editor or Mac build script was found in the available installation paths. No Unreal build, native save round trip or rendered playthrough was performed.

## Native acceptance pass

1. Build LostExpeditionEditor in Development. Run standalone at 1280×720, 1920×1080, 2560×1440 and 3440×1440. Check text, crosshair, projected lock marker and click positions. Check cinematic HUD suppression and skip.
2. Test Settings from title and pause with mouse Back, F1 and Esc. Change all nine options and restart. Test key focus and hover, including a held mouse press. Verify menu clicks do not fire a weapon or advance combat.
3. Aim at the archive door before acquiring the pass. Walk beyond 2.5 m, look away and move behind cover. Check the dressing, dossier, locked receiver, relay and Imani. Try E and the mouse thumb button in both allowed and denied states. Repeat after manual and checkpoint loads.
4. Check empty categories, keyboard and mouse selection, the last dressing, healing at full health, both supported weapons, ammo and readable documents. Scroll the dossier, exit and reopen the same selection. Test direct Tab and M versus opening through pause.
5. Check the map before and after the operations plan, radio, optional tag, courier choice and safe room. Save, restart and verify discoveries. Verify the courier and clinic paths converge. Check that the final report hides the objective marker.
6. Test cancel, discard, successful save-and-return, an unwritable slot and missing or corrupt saves using disposable test data. Verify failures leave the session intact. Check version 1 and 2 saves from prior builds.
7. For animation integration, parent an Animation Blueprint to UExpeditionAnimInstance and read Pose in the graph. CutDirection is -1 when idle, otherwise the index in RaidCombat::Cuts. Use a compatible skeletal mesh on the inherited character mesh component. Check locomotion, jump, fall, landing, reload, shot, guard, parry, dodge and injury transitions before hiding any procedural parts.

Independent resolution selection, remapping, finished skeletal animations and later campaign content are outside the implemented changes.
