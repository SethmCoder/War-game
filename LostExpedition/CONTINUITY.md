# Ward's recollections • Windows acceptance pass

This is development source. Start with a copy of existing saves. Build LostExpeditionEditor for Development Editor Win64, import Art/import_expedition.py and play Standalone Game. Check the section labels on the tablet and in new save metadata. Existing physical slot names remain unchanged.

## Expected sequence

| Section | Cues |
|---|---|
| Opening Prologue | A1 kit, A3 perimeter feed, A2 blast |
| Part 1 | B1 selection, B3 chart, B4 tally, B2 family photograph in binder, B5 log, B6 Glass, B7 orders |
| Part 2 | C3 manifest, C4 trials, C1 analysis, C2 defense log |
| Part 3 | D3 spool, D1 containment, D4 western orders, D2 comparison |
| Part 4 | E3 roster, E1 harness, E2 tapes |
| Part 5 | F3 trace, F1 charter, F2 pump gallery, F4 originals |

The timeline lists 25 entries in narrative order. Playable reconstructions are A1, B2, B4, C4, D1, D4 and F3. Move with WASD to the right edge of the table, press Enter to inspect, then move to the left station and confirm. Left and Right choose a focus on the second beat. B2 has additional dialogue at five and ten seconds per beat. Listen before advancing. A2 and B1 also credit the original scenes when watched through. Eight short recalls advance after 3.4 seconds per beat and ten cinematic entries after six. Enter advances a beat.

Use T and Memory Archive. Check that unstarted entries stay hidden, unfinished entries hide the conclusion and completed entries replay without changing choices. Interrupt after the first interaction and restore the checkpoint. The second station should still be required. Verify position, inventory, health and F2 access to the core. Saved IDs remain stable. Earlier sections are not auto-unlocked on a direct start.

## Mission acceptance in UE 5.5

Run LostExpedition.Field.RecordRoundTrip in Automation. Start a new game. Observe before checking the kit. On landing try the relay first and file a report only after all three observations. Check the office map before and after surveying a room and reading the chart. Verify that the underground map has no live position.

At Kestrel obtain the ledger before meeting Imani. Compare the courier credential, service lock, safehouse and defeated watch routes on separate saves. Return both optional items at the market counters via Side Quests. Expect $35 and $45 once each. Reload, buy supplies and check the remaining balance, pack capacity, service condition and delivered flags. Neither job should unlock a campaign stage.

## Limits and acquisition

The fourteen-member Namarra registry still drives the binder and original landing cast. Ward has a separate service profile. Black Tide has seven allies plus Ward and includes Arlen. The registries are not yet a single visual and voice database. No final binder portraits are included. Responses persist, but there is no general relationship simulation. Playable scenes are constrained first-person reconstructions. Cinematic angles and temporary staging reuse the field kit. They lack final performance capture, bespoke locations, full past-event traversal and recorded dialogue. Family dialogue and the breakfast setting are proposals. No family names or ages have been assigned.

Fab search terms for manual review include “modular residential kitchen interior”, “military operations room props”, “field radio PBR”, “UE5 military fatigues skeletal mesh” and “seated conversation animation”. Commission consistent family and personnel likenesses, dossier photography, voice performances and age-appropriate character rigs. Before import verify rights, UE 5.5 compatibility, scale, skeleton, animation retargeting, materials, texture memory, LODs, collision and dependencies. No new outside assets were acquired.

Tests/History.cpp checks metadata, activation boundaries, evidence references, roster counts and beat transitions. The standalone suite cannot test Unreal reflection, disk serialization, input, staging or in-editor presentation.
