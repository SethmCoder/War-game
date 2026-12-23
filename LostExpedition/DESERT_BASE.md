# Part 4 · Desert Base

Source implementation for Unreal Engine 5.5. No engine build or interactive flight test has been performed here. The final briefing ends the section. There is no subsequent operation or playable location.

## Windows acceptance pass

Build LostExpeditionEditor in Development Editor for Win64. Run Art/import_expedition.py from the editor, including the new Propeller sound. Start Standalone Game. Use a backup of an existing completed Part 3 save or finish The Last Carbon normally. Confirm both crew and archive choices change the opening line. Verify inventory, crew, archived evidence, links and prior mission history in both full and chapter saves. Check that starting or loading any earlier campaign never spawns the trainer.

Use E at each station. Check the bearing and distance on the left, M for the local survey and T for earned files. The flight step appears only after clearance. The instructor briefs by text and radio. The location, instructor Lia Sen, Kestrel Nine designation and North Narrows briefing are proposed story additions.

| Stage | Progress check | Optional evidence |
|---|---|---|
| Salt Road | Inspect the ridge post | Track marks |
| Second Watch | Use the relief roster to open the barrier | Watch relief |
| Standing Patrol | Read the air bridge schedule | Alert board |
| Spare Channel | Identify the independent recorder in the hangar log | Repair bill |
| Carbon Copy | Trace the military correction chain | Source stamp |
| Blind Vector | Examine the shielded trial and replay the pattern | Screen test |
| Ground School | Obtain Sen's clearance | Sen log |
| First Solo | Sample fuel, inspect the wing and complete a short landing | Brake slip |
| East Strip | Accept the emergency call and cross the relay eastbound | Ridge chart |
| Return Load | Collect the observer near the mast and fly west | Observer note |
| Closing Distance | Compare the two warning tapes at operations | Launch veto |
| North Narrows | Collect the brief and watch the transition | Liaison list |

## Flight controls and test route

- E at the yellow step boards. B powers the battery. G starts or stops the motor at rest. C toggles cockpit and chase views.
- W and S change power. Hold W through the first 45 m of limited taxi. A and D steer and bank. Up raises the nose, Down lowers it. Release to level. Keep on the runway heading.
- Raise the nose above 30 m/s. Level near 35 m altitude. Cross the beacon between 20 and 160 m high and within 85 m of center. The training beacon is 600 m along the runway. Both rescue legs use the relay 2,050 m from departure.
- For a first attempt hold roughly 80 percent power in cruise. About 300 m before the landing threshold, ease down to 47 percent power. Level pitch and settle at roughly 26 m/s. Touch down beyond the threshold within 19 m of center, under 10 degrees bank and no faster than 5 m/s descent. Hold Space to brake and use G at rest to finish.
- Backspace aborts. Verify that cancelling at rest never grants a landing. A moving abort or failed approach grounds the plane. Check the rig before reboarding. Test repair at both strips.
- Landing returns the crew and aircraft to a parking position. Checkpoints occur before boarding and after shutdown. Midair saving is disabled. Test Esc, reloading and switching campaigns while airborne. Verify that a failed rescue return preserves the observer and previous evidence.

## Production gaps

The runway, terminal buildings and aircraft use runtime geometry and existing field kit props. Flight uses a simplified kinematic model and strip boundaries. It has no full aerodynamic simulation or swept airframe collision. Training and rescue follow a straight corridor. The tower and hardened bays are simplified. Staff use existing stand-ins and short scripted movements. Crew travel, passenger boarding and parking are staged. The intro and closing use camera moves and captions. Audio includes a generated motor loop and existing receiver effects.

- Aircraft needed from a cleared Fab pack or original modeling work include a two-seat observation trainer with separate propeller, fixed gear, canopy, control surfaces, collision and LODs. Fighter, transport and helicopter models remain missing and unavailable to players.
- Cockpit needs a detailed seat and harness, functional instrument faces, switches, pedal and control linkages, glass and emissive materials.
- Animation and effects needs include crew signaling, inspection, entry, casualty loading, ground handling, wheel rotation, prop wash, exhaust, tire contact, dust, weather and damage. Voice performances and source-specific recordings remain pending.
- Environment needs detailed desert terrain, sand and rock materials, hardened shelters, service interiors, vehicles and airfield lighting. Review dependencies, licenses, scale, materials, LODs, collision, performance and visibility in UE before approving replacements. No marketplace downloads or purchases were made.

Run python3 Tests/verify.py --sanitize in Unreal on a host with clang++, Python and Pillow. Tests/Desert.cpp exercises the independent rules, simulated inputs and flag reconstruction. Editor serialization, actual bindings, cinematic framing, engine audio, runtime collisions and packaged performance require the engine acceptance pass above.

## Standalone route and art checks

In the standalone project choose Start Part 4 instead of loading Part 3. This route assumes the service bypass and crew rescue. Check the isolated saves and return to title after North Narrows. In Full, verify the transition into the joint operation instead.
Inspect runway threshold keys, shoulders and the two different ramp surfaces. Check the cockpit camera against the seat, canopy slide and independent propeller rotation. The aircraft uses procedural primitive shapes. Test collision while boarding and frame times over the valley on target hardware.
