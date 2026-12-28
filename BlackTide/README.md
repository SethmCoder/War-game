# Operation Black Tide · Saltwater Archive

Captain Elias Ward leads an eight-person detail to investigate an intelligence installation. Establish what the facility is testing, recover the signed order and get your team back to the pad. This stand-alone source edition ends at extraction. The other campaigns are separate.

Follow START-HERE.txt to build. The map uses the engine Entry world. The game mode constructs the mission at runtime. Loading the empty map in the editor viewport alone will not display the mission.

## Environment textures

High and Low use the same 28 surfaces and 115 maps. Both support the optional 8K source download described in START-HERE.txt. The master size is a transfer estimate for unimported PNGs. Unreal package size and video memory usage are unmeasured.

In Unreal, compare foliage clearings with shaded ground, inspect the track and cell edges for seams, and check the new rubber flooring, shutter, retaining wall and vault finishes. Verify normal direction under moving lights. Review streaming pool usage and shader compilation on the target PC before choosing a profile.

## Two missions

Start a new operation for the forest insertion. Earlier standalone saves retain their original positions and objectives. Back up old slots first if needed, as starting a new operation writes the checkpoint slot.

1. **Find Saltwater.** The truck leaves the squad in a clearing 1.35 km west of the compound. Follow the track or explore the five-mile radius. M shows the road and nearby supply sites. Deer flee and boars can charge. One carbine hit stops either. Enter the west opening to end the search.
2. **Recover the critical documents.** Check the perimeter feed, retrieve the pass, use the reader and inspect the trial console. Defeat four surface guards. Use E on the east lift panel. Clear three guards on F-4 and read the dispatch log. Match the arrivals against the surface lab register to solve the vault keypad and take the dossier. Return via the west lift and withdraw to the marked compound pad. Refill at the F-4 lobby or the compound pad.

The forest loads a moving five-by-five grid of 64 m sections. The terrain is procedural. Individual discoveries and defeated animals persist, while animal movement resets when a section unloads. The truck departure is scripted. The lift transfers the squad between two physical floors with a timed floor display. There are no intermediate stops. Wildlife uses temporary procedural shapes. Squad members use formation offsets and can clip scenery.

## Vault access

J shows recovered records during the investigation. Both records appear at the keypad. Use the number row, numeric keypad or mouse. Backspace removes a digit, Enter submits, and Esc exits. The clues and unlocked door persist through saves. Partial entries reset on exit. An incorrect code clears the digits without locking the player out.

## Field controls

- Enter starts the raid, skips a scene or returns from debrief. Esc pauses. F11 changes display mode.
- Move with WASD. Shift sprints, Ctrl crouches and Space jumps. Move the mouse to look and wheel to zoom.
- E interacts with the object in view. Right mouse aims, left mouse fires and R reloads.
- G orders the team to hold or regroup. Rest out of danger near Reyes for one treatment.
- Tab opens your pack. H uses a dressing there. M opens the plan. J opens Ward’s memory notes.
- F5 saves manually, F9 restores the manual slot and F8 restores the checkpoint. The mission uses separate BlackTide_Standalone slots.

## Acceptance checks

Run python3 Tests/verify.py with clang++ on macOS or Linux. This checks independent mission logic, squad behavior, firing, binary asset structure, checksums and input declarations.

In Unreal, test the insertion shot and skip, trail and off-trail traversal, wildlife hits, cache persistence, all cardinal edges, and repeated changes of direction at tile seams. Profile tile generation and foliage cost. Check the approach checkpoint, both lift directions, locked vault, F-4 save restoration, and debrief. Confirm that no scanner damage passes through the floor.

In Unreal, run BlackTide.Mission.Checkpoint and BlackTide.Mission.ImportedAssets in Automation. Test a clean import and repeat import. Verify the room lighting, tree canopies, texture channels, glass and foliage transparency, cover collision, audio levels, weapon alignment and squad path clearance. Use the gate reader with and without the pass. Try bypassing signals before the gate, and on a second run leave the sweep enabled. Confirm the trial records are required, the withdrawal injury happens once and extraction ends in a debrief. Restore both save slots during the raid and verify that collected items stay collected.

The playable code was isolated from the early Black Tide revision and updated with current mission and squad logic. Characters still use procedural bodies and kit. Journal entries are text, scenes are scripted and dialogue is subtitled. Recorded performances, final rigs, performance measurements and engine acceptance are pending. See Art/CREDITS.md for sources.

## F-4 defense in depth

The detail now encounters 18 enemy posts across the surface and F-4. Clear each sector. Use E at the relay terminals in ascending frequency. Use the dispatch log, then toggle the three pressure feeds until the manifold reads seven bar. Sort the cargo seals by arrival time at the existing keypad. Fight through the offset stack doors, recover the signed order and return to the landing pad. Resupply at either locker. Test reloads at each door and both sides of the keypad, including an older open-vault save. UE 5.5 runtime validation is pending.
