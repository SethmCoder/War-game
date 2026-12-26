# Part 5 · The Joint Operation

Development source only. This is a separate final chapter following The Expedition. The chapter uses the existing sea-region lifecycle and the two runways at the end of Part 4. The full campaign requires North Narrows. The isolated Part 5 release starts from a reconstructed completed training record, using the service bypass and rescue branch. It never reads or writes campaign saves.

On the eastern strip inspect the clinic and covered quay. Drive the evacuation truck to the amber bay, brake to a stop and check it stays parked after reload. Check the ferry leaves once after securing the pier. Reload and confirm it stays downstream. Open the pump gallery, complete The Final Recollection and test both final switches on separate runs.

## Windows test pass

Build LostExpeditionEditor for Development Editor Win64 with UE 5.5. Run Art/import_expedition.py in the editor. Play Standalone Game with a copy of the completed Desert Base save, or finish North Narrows. Compare previous inventory, documents, choices and flight history. Check both full campaign and chapter save slots. Use E at posts, M to locate available objectives and T to inspect records.

| Mission | Play and verify |
|---|---|
| Common Ground | Meet Voss at liaison after the coalition camera sequence. |
| Two Skies | Collect Captain Tern's original escort plot. |
| Fourteen Seconds | Compare both clocks at the tower and record the human launch waiver. |
| Blind Survey | Board Nine using the existing qualification. Fly the east rescue route from DESERT_BASE.md. Test a failed approach, inspection, retry, shutdown and checkpoint. |
| Ghost Traffic | Read the independent trace east of the runway. Check its link to Blind Survey. |
| Copper Line | Disconnect automatic dispatch. Test W and A/D at the clinic truck and Space to stop between the amber rails. Backspace cancels. Optional until the pier is secured. |
| The First Watch | Recover the harbor charter and compare it with Nadir's field evidence. |
| The Long Quay | Recover Tern's counterseal or defeat the armed watch. Securing the quay closes the clinic opportunity. |
| Return Channel | Manually open the pump gallery and verify its barrier. |
| Two Witnesses | Inspect the terminal. Compare the response with and without the Part 3 rescue. |
| The Last Vote | Save before choosing. The breaker severs command access while retaining isolated forecasts. Cold Iron floods the machinery and ends ferry movement. Verify exclusivity after loading. |
| Roll Call | Deliver the record beyond the second barrier. Verify the forty-second epilogue, skip behavior, title return and completed save. |

The proposed First Watch history, Tern, the coalition agreement, Voss's resignation and both resolutions are new narrative choices. Cross gives evidence, Imani accounts for evacuees, Rook verifies the physical outcome and Ward records the expedition losses. Nadir remains missing and Arlen appears only through testimony and earlier evidence.

## Limits

The airfield and eastern landing use existing geometry. The port, relief camp and tide exchange use temporary structures and field kit props. Ferry movement is scripted. Truck steering is constrained to a lane. Escort movement and one watch encounter do not simulate a combined-arms battle. Coalition trust is represented by mission gates and dialogue. The terminal confrontation uses evidence prerequisites, captions and two physical switches. It does not implement conversational AI. Camera sequences use the existing C++ director. There are no new authored Sequencer tracks, voice performances, photographs or unique recording assets. The receiver replay uses the existing pattern.

Acquire cleared harbor, clinic, fortified power plant, cooling and server kits, distinct character rigs and uniforms, tactical and armored vehicles, engineering vehicles, cutters and ferry models. Author boarding, rescue, coordinated combat, destruction, smoke, sparks and facial animation. Verify collision, material dependencies, LOD, navigation, streaming and performance in the editor. No paid assets were acquired.

Tests/Joint.cpp checks catalog references, flag reconstruction, flight lockout, repair, eight ending combinations, mutually exclusive choices and a simulated truck run. Tests/Desert.cpp checks the shared flight model. Unreal serialization, input, visual quality, collision, interactive combat and full playthrough still require testing.
