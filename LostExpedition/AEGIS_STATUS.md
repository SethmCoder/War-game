# The Floating City | Aegis campaign and test report

**Status — incomplete.** The existing Unreal 5.5 C++ project now connects the cargo investigation to the last departure in source. The Unreal game has not been compiled, launched or played here. There is no packaged application. Every mission below requires an in-engine completion test.

## Mission checks

“Rules passed” means the standalone C++ test compiled with Clang and traversed the event dependencies in both site orders, with journal replay after every step. The scene and interaction code is outside that executable. The final column identifies the in-engine checks still outstanding.

| Mission | Implemented in source | UE compiled | Offline tests | Fully verified | Required playtest |
|---|---|---|---|---|---|
| 1 · Dead Calm | Arrival camera, chart interpretation, dock gate, manifest and berth comparison | No | Cargo route and journal checks passed | No | Try both Blackwater and chapter starts, skip and watch arrival |
| 2 · The Central Hub | Dispatch and transit records, desk or conductor comparison | No | Rules passed | No | Complete Dead Calm, cross the quay and try both desks |
| 3 · False Security | Imani, housing roll, clinic guides or refuge | No | Rules passed | No | Verify trust survives reload and changes escort behavior |
| 4 · Production Line | Rook, shift comparison, council walkout or batch suspension | No | Rules and patrol changes passed | No | Inspect the workforce before and after both outcomes |
| 5 · First Shot | Cross, sentry fire, emergency carbine, aimed controller hit, reload and orders | No | Rules passed with simulated hit and reload | No | Miss, empty a magazine, replenish, hit, reload and save between steps |
| 6 · Restricted Research | Two records, voice log, camera subject, Nadir recollection and two shutdowns | No | Rules and catalog passed | No | Review the capture after restart and skip the memory |
| 7 · The Security Net | Saran broadcast, separation, service or public route, loss of dispatch coordination | No | Rules and watch changes passed | No | Check local detection and separation across reloads |
| 8 · Flightline | Flight and service records, alert-dependent guard, crew or queue intervention | No | Rules and watch changes passed | No | Approach via housing and military decks with different alert histories |
| 9 · Below the Waterline | Lower deck, service history, second memory, handover or surge hazard | No | Rules and hazard bounds passed | No | Test clearance, surface damage and exit by both crossings |
| 10 · Strategic Defense | Separate authority checks, remote or local stand-down, defense release | No | Rules and guard stand-down passed | No | Confirm order restrictions and persistence |
| 11 · The City Turns | Regroup, two groups of four, guides or proximity escort, count confirmation | No | Rules and eight escort paths passed | No | Leave and return, reload part way and reverse the group order |
| 12 · The Last Departure | Transfer record, two port choices, deck roll call, moving vessel and staged collapse | No | Rules and departure prerequisites passed | No | Check the crew, skip and replay the ending, inspect title return |

## What changed

- The existing campaign journal, Dead Calm board, save slots, equipment, interaction trace, tablet, guard perception and camera controller remain in use. The deck layout now has nine districts and eleven connections with parallel public and screened lanes. The local map reveals districts by proximity.
- CityPlan and CityLayout define physical sites and geometry. CitySite and CityOperations connect prompts to progression. CityPopulation and CityBehavior handle district activity, pursuit, local panic and escort movement. CityDirection handles introductions, transitions, memories and departure. CityCamera stores three optional field photographs in the existing records structure.
- Existing v5 records gained an optional photo map. Older records default to no photographs. The loader checks size and archive membership. Prior v5 data, disk fallback and screenshot serialization need real saved-file tests.
- The archive adds 13 documents, five transcribed recordings and three photo subjects. The reader displays matching marks on selected records. P captures a central crop at 320 × 180. T opens the archive and communications. B marks an open record for the existing evidence board. Photos are optional.
- F toggles Cross between hold and follow. Shift + F requests a short move over visible ground. Cross separates during the alert. At the clinic, earlier trust permits guided movement. Otherwise remain within about 12 metres of the group. The final manifest checks that the three allies are on deck.

## Verification and limits

Run `python3 Tests/verify.py` and `python3 Tests/verify.py --sanitize` in Unreal. The suite checks the input and asset contracts and builds 21 standalone C++ executables. Both passes succeeded, including AddressSanitizer and UndefinedBehaviorSanitizer. Tests/City.cpp samples the emitted solid boxes on a 40 cm grid, with a 44 cm clearance allowance around obstacles. It finds an approach within 175 cm of all 51 sites and reaches each lane midpoint. It checks alternate objective orders without requiring optional photos. Tests/Campaign.cpp covers the campaign handoff and invalid event histories. No test here simulates Unreal movement, line traces, animation, audio playback, UHT, Slate, GPU capture or disk saves.

`./PackageMac.command --check` stopped before building. UnrealEditor, Build.sh, RunUAT.sh and full Xcode were unavailable. On a build Mac with full Xcode and UE 5.5, set UE_ROOT if needed. Run the check and then `./PackageMac.command` to build, import and package. Alternatively build LostExpeditionEditor, open LostExpedition.uproject, run Art/import_expedition.py in the editor and select Standalone Game. Use **Start Dead Calm** for isolated saves. Repeat from Blackwater in the full campaign and confirm that **Resume chapter** and **Continue** stay separate. During each mission check F5, F8, F9, death, overboard recovery and a cold restart. Test with subtitles both ways. Profile the busiest districts on target hardware.

## Known gaps and risks

- No mission is verified completable in Unreal. No known remaining dependency dead end was found offline. Runtime blockers may remain. There are no measured frame times or memory results.
- Runtime primitive meshes, signage, raised walkways and a simple water surface form a compact blockout. Production districts, interiors, underwater traversal, realistic damage, streaming, final materials and authored props remain unfinished.
- Ward has gear details, a wounded gait and reach and reload motion. NPC arm swing and speaking gestures are procedural. Production skeletal characters, facial acting, lip sync, climbing, vaulting, swimming and bespoke scene animation are missing.
- Patrols and escorts use local movement rules. Characters can clip geometry, Cross can catch up by repositioning, and crews regroup by placement. Crowd routines, combat support, rescue alternatives and physical evacuation to the vessel remain limited. A reload restarts a moving group at its district lane. Exact crowd positions, brief panic and Cross commands are transient.
- Most objectives use contextual fixtures. Routes share several mandatory records. Some choices differ only in the saved approach and dialogue. There is no full social simulation or structural destruction. The ending animates geometry batches. Check for floating props, camera clipping and lighting discontinuities.
- Memories are brief, passive recollections using current locations. Saran appears by transmission. Five synthetic macOS scratch reads are for local review only. Replace them with cleared performances before distribution. Other dialogue and memories lack final voice work. The graphic stamps and camera archive need finished artwork and historical photographs. Viewport readback can stall or include the HUD.


## Aegis expansion and engine checks

- Test the chapter start separately from the Blackwater continuation. Only the continuation inherits Ward's pack, health, campaign records and decisions. Both paths use the same skippable arrival scene. Check the chart, receiver, cargo quay and crew visibility on the deck before and after skipping.
- The five deck elevations span the upper apron, public hub, industrial and military decks, lower service connections and the recessed utility gallery. The gallery is a dry space below the modeled sea surface. The surrounding ocean is cut away. No fluid or submarine simulation is implemented. The distant towers and pontoons are visual geometry only.
- Meet Lien, Sal, Oren, Ada, Nia, Jin, Tess and Eli during their active chapters. Each conversation files one record with its source district. Reload before and after each meeting. Verify that the tablet lists only acquired records. The names and biographies are new working choices. Civilians still share procedural bodies.
- For First Shot, try crossing the military passage in cover, then expose Ward for more than 1.6 seconds after issue. The sentry must lose sight behind geometry. Verify the orange controller can be hit with an aimed carbine round and the range scenery never advances the mission. Test reload, empty reserve, restocking and Cross's subsequent orders.
- Compare a worker-backed evacuation with an alert, no dispatch assistance and a flooded lower gallery. Verify the shelter lights, main shutter, bypass, patrol, patient speeds, escort distances and delayed arrivals. Check the shelter or overflow report and the family token. Both groups must reach cover before cast-off. The pilot's advice changes the vessel's course. Damage severity and relief decisions influence the final camera sequence. No later operation is built here.
- Tests/CityRelief.cpp covers 512 flag combinations, witness windows, deck heights and both replay orders. Tests/City.cpp checks a sampled walking grid and escort paths. These checks do not run UE collision, input, rendering, audio, save serialization or camera playback. Legacy saves made on a changed deck elevation need an in-editor placement check.

## Art and production needs

No third-party imports were made for this change. Suggested Fab search terms for future licensed intake follow.

| Missing production assets | Search terms |
|---|---|
| Habitable towers, civic interiors, skybridges | modular brutalist high rise apartments government interiors skybridge |
| Pontoons, cargo cranes and working harbor | offshore platform modular shipyard gantry crane cargo terminal |
| Factories, conveyors and power systems | industrial production line conveyor generator pipes modular |
| Laboratories, lower galleries and access tunnels | modular research lab underwater base service corridor |
| Hangars and ground equipment | military hangar apron ground support equipment |
| Garrison, sentry, protective equipment and transport | military checkpoint armored transport remote turret modular |
| Patrol vessel and marine props | patrol boat wheelhouse maritime equipment |
| Identifiable cast and civilian wardrobes | UE5 rigged civilians industrial workers medics security uniforms |
| Motion and performance | evacuation crowd injured carry work interaction firearm animation |
| Industrial hazards and environmental effects | Niagara steam sparks flood smoke fire debris |

Commission original likenesses, wardrobe variants, voice performances, industrial ambience, document graphics and facial animation. Before import review the license, UE 5.5 support, skeleton, collision, texture budget, LODs, Nanite support and dependencies. Profile on the target Mac. Flightline remains on foot.
