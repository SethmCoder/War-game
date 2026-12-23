# Part 3 · The Hidden Complex

This is an Unreal 5.5 source implementation. It has no packaged build or editor acceptance result. It ends at withdrawal. The rail dispatch is evidence only.

## Playing and checking the branch

Build LostExpeditionEditor on a configured UE 5.5 machine, open LostExpedition.uproject and run Standalone Game. Load a save from the end of Aegis or finish its departure normally. Test both the main campaign and the separate Dead Calm saves. A completed Aegis save should play the departure once and advance. Compare Ward's loadout, injuries, casualties, archived photographs and evacuation record before and after. Check that skipping each camera sequence restores input, saturation and lighting.

Use E on the physical stations, M for surveyed rooms, T for the tablet and P then fire for a photograph. Comms opens local conversations after establishing the post. The log comparison pins both messages. No answer about the Signal's identity is recorded.

| Mission | Required action | Optional trail |
|---|---|---|
| Blind Sounding | Open the intake breaker | Rail pilot's tide card |
| A Dry Room | Set up Imani's post in Medical | Third shift roll |
| Empty Wagons | Read the southern waybill | Receiver receipt |
| Two Keys | Take Cross's watched pass or use the southern service valve | Glass audit beyond the lock |
| The Rain Gauge | Retrieve the charter and wire recording in either order | Union minutes |
| Behind the Steel | Break the seal and inspect the old receivers | Inspection reel |
| Open Circuit | Trace the cutoff in Pumps | Photograph the pickup in Old watch |
| Two First Shots | Copy both orders and synchronize the clocks | Signed exception |
| Backflow | Evade the flooded trench and choose the south archive pumps or north repeater | Drain diagram |
| The Last Carbon | Retrieve the lowered dispatch at the post and withdraw at the intake | Relay history before leaving |

Save before each fork. Reload after triggering the watch, after filing a photograph, during the flood and after both alternative resolutions. Check the board, photo crop, health, position, discovered rooms, doors, crew replies and wet archive. Check death recovery, the disabled alternative, the final title return and loading the completed checkpoint for archive review. Test camera clipping, visibility traces, collision around furnishings, light overlap and frame time on the target Mac.

## Content and limits

ComplexRules.h owns the room layout and progression. ComplexRecords.inl contributes 19 catalog entries. ComplexFacility.cpp builds the physical shell and field kit props. ComplexOperation.cpp runs the events and shots. The existing campaign event trail remains intact. CompletedObjectives stores HC flags, DiscoveredLocations stores rooms and field records hold earned evidence. The Coastal Survey Board, cooperative, chronology and crew dilemma are new story proposals. The old masonry and pickup have no confirmed maker.

The existing field kit supplies the named props. Walls, rails, cable runs, guides and flood surfaces use simple geometry. The lift carries documents only. The watch uses existing guard AI. The party changes stations without a walking transition. The maintenance crew is represented through radio text. The reel reconstructs a test with live lights and the memory uses a present-day close-up. The wire recording reuses the receiver effect. Dialogue is written, without a new voice cast.

Production needs cleared modular underground architecture, aged masonry and wet materials, a passenger lift and moving doors, industrial laboratory instruments, water and dust effects, character rigs and performances, filmed or animated inserts, voice sessions and mechanical ambience. Check scale, collision, skeleton retargeting, materials, texture budgets, LODs and licensing before import. No external assets were acquired.

Run python3 Tests/verify.py --sanitize from Unreal. Tests/Complex.cpp exercises both access methods, both crisis decisions, reversed document orders, optional records, invalid states and wall clearance. It reconstructs flags in memory. It cannot validate Unreal serialization, rendering, sound, AI movement or actual character collision. The grid omits separate furniture and the moving lift.

## Clock station acceptance

At Two First Shots, copy both orders in either sequence. Read the field-copy receipt timestamps. The side clocks in Command advance a minute per interaction and wrap after 04:14. Save after setting one clock and reload. Check the physical display and the prompt agree. Verify a wrong setting leaves the center console locked. At West 04:13 and East 04:12, compare the records. Checkpoint, reload and confirm the flood persists without resetting the clocks. Repeat with a pre-update save made after comparison. Inspect both wire transports in Signals and Screening and check the floor transitions at the rail trench.

## Pump gallery and surfaces

Check all 18 bays after material import. Each has a separate floor, perimeter lining and overhead finish. Inspect the twin sump motors against the south wall of Pumps. During the flood, listen for the mechanical knock in Conduit and Pumps. Resolve either branch and check that it stops after recovery and reload. The sound uses the existing Impact cue. The motors are static.
