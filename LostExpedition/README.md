# The Lost Expedition | Unreal 5.5

See [campaign continuity and memory testing](CONTINUITY.md) for the prologue and all five parts.

Operation Black Tide opens with the Saltwater Archive raid. The C++ game mode uses the engine Entry map as a blank starting point and constructs a temporary compound at runtime. The player model, lighting and structures are placeholders. No authored level or animation assets are bundled.

See the [Part One review and test matrix](PART_ONE_REVIEW.md) for the stage summaries and checks still requiring UE 5.5. The root site folder serves a legacy Godot browser preview. It has no native Unreal launch path.

See [Core gameplay systems](CORE_SYSTEMS.md) for the latest changes, save compatibility and standalone test steps.

See the [unified specification](../Docs/Expedition_Canon.md) for narrative authority and the [field systems report](FIELD_STATUS.md) for version 5 saves, interfaces and limitations. The current source includes short Glass, Graycap and Blackwater sections followed by Dead Calm and [the connected Aegis campaign](AEGIS_STATUS.md). This route needs its first Unreal build and runtime playtest.

See [Field gameplay and interface integration](FIELD_INTEGRATION.md) for real-time menus, quick slots, condition, evidence, navigation, controls and outstanding engine tests.

## Playing Dead Calm on Mac

On a Mac with UE 5.5 and full Xcode selected, run `./PackageMac.command` from this folder. Set `UE_ROOT` to the engine folder if it is outside the default Epic location. The script builds the editor target, runs the existing asset importer and requests a Development game package under Builds. Keep the whole resulting Mac archive together when moving it to another Mac. This script has only passed shell syntax checks and the missing-dependency test here. No packaged app is included.

For a faster editor test, follow [the build steps](CORE_SYSTEMS.md) and select Standalone Game. On the title screen select **Start Dead Calm** with the mouse or press Down once from New Game, then Enter. **Resume chapter** selects the newest chapter save. Continue, F8 and F9 on the title screen use the full campaign. In a chapter session F5, F8 and F9 use the separate chapter saves.

1. Start on deck with the machete and two dressings. Use WASD and mouse, follow the gangway, face the amber control and press E. M opens the local plan.
2. Dodge with Alt. Left click cuts, right click guards and middle click locks on. Search the two sheds in either order. Use Tab → Documents to read the night manifest and berth log.
3. Follow the gangway back. The board is on the cabin facing the bow. Press E, compare the two records, then select a dispatch code with the mouse or arrows and Enter. Esc returns to the deck. When the cabin strip turns green, cross the quay to Central Hub.
4. Reload after opening the gate, taking each record and completing the link. Verify the guard, lamp, journal, items and map. Try falling overboard and check recovery. Continue across the district bridges. Use T to review open leads. P toggles the field camera after cargo review. Frame an evidence plate, zoom with the wheel and use left click to capture. T opens the archive. F asks Cross to hold or follow. Shift + F designates a nearby floor position. For First Shot, use right mouse to aim, left mouse to hit the red range plate and R to reload. X switches weapons. See [Aegis testing notes](AEGIS_STATUS.md) for limitations.

## Player interface

Use E or the first mouse thumb button to interact. The prompt reports the target's action and any missing requirements. Tab opens the pack. Use left and right for categories, up and down for items, then Enter to equip, apply or read. Mouse users can select a category, item and action directly. Scroll documents with the wheel or arrows. Esc returns to the same selection. M opens the local map. A filled marker indicates a visited location. A hollow marker represents acquired intelligence. T opens the tablet. B marks an open record as analyzed.

Open the Fort Ardent workshop locker and equip the headlamp from Tools. The gold panel in the main corridor switches the interior lighting independently. Green squares on the map record ground covered.

Arrow keys move menu focus. Enter activates the highlighted action. Esc returns to the calling panel. From pause, Q requests a return to title and offers save, discard or cancel if the campaign changed.

## Running the first engine test

Build LostExpeditionEditor in Development with UE 5.5 and the platform C++ toolchain. Open LostExpedition.uproject and use Standalone Game so the editor does not intercept Escape or function keys. Verify that the default Entry map starts on the title and that Enter starts the Black Tide briefing. Watch the team briefing, then check camera and input return to Ward on the pad. Repeat with Enter to skip. No damage should occur during the scene.

1. Use WASD and mouse look. Wheel adjusts distance, Space jumps, Ctrl crouches, Shift sprints. Verify stamina recovers and the arm retracts near a wall.
2. Check the equipment chest beside the pad with E. Study the north perimeter terminal, then use E at the south checkpoint to collect the pass. Verify that the credential alone leaves the door shut.
3. Use the shipping containers to cross the sweep. Repeat with the south signals uplink disabled. Check persistence with F8. Use E at the door. Explore the barracks and operations wing, then compare the south lab power logs.
4. F5 saves manually. Take the dossier, read it with Tab and test F9. Verify the dossier reappears, then F8 restores the automatic checkpoint with the dossier collected. Head west through the door. Test the blast with and without skipping. Check the health change occurs once even after F8. Reach the pad and verify the extraction camera, subtitles, skip and existing handoff.
5. Escape pauses or closes panels. Q from pause requests a return to title. Test cancel and save before returning. Enter resets the raid. Check that all pickups and the closed door return. Q from title exits. F11 toggles windowed and borderless modes.

## Combat and scene checks

- Right mouse narrows the view. Left mouse fires one round per press. Try shooting while the shoulder is behind cover. The tracer should stop at the obstacle. R reloads from reserve after 1.45 seconds.
- Approach each post crouched, then sprint nearby. The guard should turn to investigate. Watch for IN SIGHTS and get behind cargo before the shot. Check that a clear shot costs 18 HP. Two body hits or one helmet hit should drop the guard.
- Save after defeating a guard and firing several rounds. Reload and check ammunition and defeated posts. Surviving guards start fresh patrols on load. Check that New Operation restores all three posts and 12 + 24 rounds, with 12 additional reserve rounds at the kit chest.
- Watch or skip the dossier and extraction scenes. Check the HUD returns, the objective advances once and restoring the checkpoint does not replay the scene. Radio lines are subtitles only. Body motion is procedural on primitive geometry.

Manual and checkpoint slots are independent. Each slot alternates between two copies. Continue (C) compares timestamps and loads the newest readable copy. Untimed version 1 saves are older than timestamped saves. A tie favors the manual slot. Use F8 or F9 for an explicit slot. Version 2 added camera orientation and zoom. Version 3 also stores explored cells and equipped gear. Older saves start with no equipped light and an empty exploration grid. A crouched save restores standing. Squad orders persist but the formation regroups around Ward when a save loads. Loading resets scanner timing and exposure. Extraction transfers control to the survey landing. Previously extracted saves enter the landing once.

## White Rain and Fort Ardent

1. Follow the [Namarra acceptance route](NAMARRA.md) through selection, preparation, departure, reconnaissance and ambush. Repeat with Enter to skip. Ward should reach Fort Ardent disarmed with 75 health. Check the restored state with F8.
2. Use M to locate objectives. Recover the machete in the workshop, provisions in stores, the operations map and the fuse. Attempt the receiver before and after obtaining the map and fuse. Check that the receiver consumes the fuse once and the restored light persists on load.
3. Head east to the relay. Sneak around the sentry or fight. Use I, J, L and K for down, left, right and up. U, O, N and comma cut along the diagonals. M stays reserved for the map. Right mouse guards, with the first 210 milliseconds counting as a parry. Test a rear attack and low stamina.
4. Disable the relay, follow the staging route, investigate the dossier and return to the central corridor. Checkpoint and restore the station state, optional tag, map and radio transcript. The radio identifies Port Kestrel. Returning with supplies and the blade opens the east gate.

## Port Kestrel and the ledger

1. Walk east past the relay and talk to Imani with E. Check that M shows the pier shipment and courier. Try both orders on separate playthroughs. Taking the shipment and finding the courier before delivering it should also work.
2. Delivering to the clinic first gives three dressings. Courier first gives one dressing at delivery and increases the yard guard's attack windup from 0.85 to 1.45 seconds. The sign at the clinic should light up after delivery. The safe room opens after both jobs.
3. Read the note, free Rook in the processing yard, then return to the receiver at Fort Ardent. Rook relocates on rescue. Test the route with stealth and with the machete.
4. Copy the transit ledger in the depot. Bring it back to Rook. Reload after each interaction to check door states, resident locations, inventory and targets. Return to the pier for the Kestrel launch. Recover the register at Glass Facility, follow the transfer through Graycap to Blackwater, copy the naval orders and take the patrol vessel. The full campaign carries existing gear and evidence forward.

## Squad, controls and preferences

- Black Tide uses Ward and three moving allies with four supporting soldiers at fixed positions. F toggles hold and follow. Allies follow the central lane and only fire after a sentry fires, subject to sight and friendly clearance. A sentry firing at Ward can redirect to a closer visible teammate within its firing arc. Two intercepted bursts incapacitate that teammate. Check F5 and F9 after each hit. At 40 HP or less, stay still near the lead medic for two safe seconds to receive one dressing per raid.
- Left Alt dodges along movement input or backward when stationary. A dodge costs 24 stamina and uses a swept move. It gives no invulnerability. Middle mouse toggles a visible melee target. Test obstruction, defeat and range to release the lock.
- Try the mouse targets on the title, pause, inventory and settings screens. F1 opens settings from title or pause. Use arrow keys or the angle buttons. Verify preferences survive a restart. Esc returns to the calling menu.
- The menu provides mouse sensitivity, inverted vertical look, camera smoothing, effect volume, cinematic subtitles, vertical sync, a frame limit, graphics presets and windowed or borderless display. Key rebinding and independent resolution controls are pending.

## Art and sound preparation

See [Physical asset inventory and gaps](ASSETS.md), [source manifest](Art/Inventory.csv) and [intake workflow](Art/PIPELINE.md). Use `python3 Art/asset_pipeline.py` before running the editor importer. The active plan includes ten synthesized SoundWaves, six texture maps and two materials. Five temporary voice reads are held out of the cook. The runtime retains the existing flat color and written evidence fallbacks.

The [Concrete](https://polyhaven.com/a/concrete) and [Forest Floor](https://polyhaven.com/a/forest_floor) CC0 sets include 1K base color, roughness and OpenGL normals. Import converts the normal convention by flipping green. Art/sound_design.py synthesizes the short effects. Art/ambience.py creates three original 12-second loops. Verify looping on Canopy, Breakers and Monsoon. Existing assets are checked without automatic edits. Verify the mix changes near the waterfront, inside the fort and during White Rain. Character geometry, foliage, water and scene choreography are placeholders. The areas occupy separate bounded spaces in the Entry map. There is no continuous archipelago yet.

## Field realism checks

The game module uses Unreal's bundled Procedural Mesh Component plugin. Palm crowns use locally generated fronds in eight sectors per area. Trunks are instanced cylinders with collision. The original art import script also imports LeafStep.wav. Run it again after upgrading an earlier content folder.

- Walk from the corridor onto jungle soil. Check changes in sound, boot height and crouch clearance. The body uses articulated primitives. Test on uneven ground before replacing them with a skeletal rig.
- Move behind a sentry, then sprint past cover. Listen for footsteps and watch the short amber awareness bar. Noise prompts investigation. Losing sight must interrupt firing. Compare standing and crouched approaches from the same distance.
- Inspect the shade under the crowns and check that the White Rain camera clears the trunks. Compare frame time inside Fort Ardent and looking down the trail. Check memory on a 16 GB Mac before raising foliage density.
- Confirm that the guard at the relay faces Ward while winding up a strike and searches his last known position after losing sight.

## Verification

From Unreal/ run `python3 Tests/verify.py` with Pillow and clang++ available. It validates the source assets and runs all seventeen C++17 rule suites. Add `--sanitize` for AddressSanitizer and UndefinedBehaviorSanitizer. Engine compilation, material import, collision, rendering, input, checkpoint serialization and the above playthrough still require Unreal. Remaining work includes the playable expedition briefing, full squad tactics, authored characters and animation, a functioning town economy and later campaign regions.
