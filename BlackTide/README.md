# Operation Black Tide · Saltwater Archive

Captain Elias Ward leads an eight-person detail to investigate an intelligence installation. Establish what the facility is testing, recover the signed order and get your team back to the pad. This stand-alone source edition ends at extraction. The other campaigns are separate.

Follow START-HERE.txt to build. The map uses the engine Entry world. The game mode constructs the mission at runtime. Loading the empty map in the editor viewport alone will not display the mission.

## Field controls

- Enter starts the raid, skips a scene or returns from debrief. Esc pauses. F11 changes display mode.
- Move with WASD. Shift sprints, Ctrl crouches and Space jumps. Move the mouse to look and wheel to zoom.
- E interacts with the object in view. Right mouse aims, left mouse fires and R reloads.
- G orders the team to hold or regroup. Rest out of danger near Reyes for one treatment.
- Tab opens your pack. H uses a dressing there. M opens the plan. J opens Ward’s memory notes.
- F5 saves manually, F9 restores the manual slot and F8 restores the checkpoint. The mission uses separate BlackTide_Standalone slots.

## Acceptance checks

Run python3 Tests/verify.py with clang++ on macOS or Linux. This checks independent mission logic, squad behavior, firing, binary asset structure, checksums and input declarations.

In Unreal, run BlackTide.Mission.Checkpoint and BlackTide.Mission.ImportedAssets in Automation. Test a clean import and repeat import. Verify the room lighting, tree canopies, texture channels, glass and foliage transparency, cover collision, audio levels, weapon alignment and squad path clearance. Use the gate reader with and without the pass. Try bypassing signals before the gate, and on a second run leave the sweep enabled. Confirm the trial records are required, the withdrawal injury happens once and extraction ends in a debrief. Restore both save slots during the raid and verify that collected items stay collected.

The playable code was isolated from the early Black Tide revision and updated with current mission and squad logic. Characters still use procedural bodies and kit. Journal entries are text, scenes are scripted and dialogue is subtitled. Recorded performances, final rigs, performance measurements and engine acceptance are pending. See Art/CREDITS.md for sources.
