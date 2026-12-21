# The Floating City • staged implementation

## Starting point

The Entry map builds the Saltwater Archive, White Rain, Fort Ardent and Port Kestrel at runtime. Rook identifies Glass Facility. The new sea route adds compact investigation stops at Glass, Graycap and Blackwater and a transfer onto the patrol vessel. Travel between stops currently uses a teleport. Reuse Ward, the movement and combat rules, guard perception, squad orders, interaction interface, pack, Slate document reader, HUD, controller, art sources and alternating save copies. The primitive characters, segmented terrain, temporary camera scenes and limited audio need authored content. The archive carbine belongs to Part 1.

## Build order and gates

1. Define the Blackwater handoff, mission dependencies, persistent city state and compatible save migration. Verify independent rules, rejection of impossible saves and preservation of earlier campaigns.
2. Connect Part 1 records to evidence links. Build the vessel board and cargo investigation using the existing interaction interface. Keep facts hidden until recovered.
3. Integrate vessel loadout, melee, dialogue and HUD. Gate firearms behind Cross and a hands-on lesson during First Shot.
4. Extend guard and companion behavior and civilian evacuation. Test alarms, separation and recovery.
5. Build the vessel and Naval and Cargo district first. Test a full Dead Calm loop including combat, investigation, a persistent district change and a reload in UE 5.5. Profile streaming before expanding.
6. Expand the remaining districts and connect mission events to visible route, facility and population changes.
7. Author cinematics, character scenes, sound, evacuation and the final departure.
8. Validate each route, saves, performance and the full two-part transition in Unreal.

## Milestone 1 implementation

The game instance owns a campaign trail. The mission table contains twelve chapters with stable event IDs. Independent evidence can arrive in either order. The district model derives shipping, production, coordination, flooding, alarms, evacuations and final collapse from accepted events. These are gameplay rules. Dead Calm now consumes the initial events for gate access, evidence, guard state, board links and the vessel indicator. [Aegis implementation and QA](AEGIS_STATUS.md) tracks the district and mission code beyond the quay.

### Handoff contract

- Existing evidence uses BT.Files, WR.Marker, FA.Relay, PK.Ledger and PK.Report. The sea route supplies GF.Research and BW.Orders as collected IDs and BW.Departed as a completed objective.
- At the vessel transition, call RecordCampaignEvent with Blackwater. The game instance rejects missing prerequisites. It also rejects repeat events and premature actions. The Kestrel launch appears on the pier after Rook decodes the ledger.
- Bind OnCampaignChanged to refresh views after a successful event, restore or campaign reset. CampaignPart, AegisMission, CampaignTitle and CampaignLead expose the current chapter. DistrictCondition returns an empty string for unknown districts. HasCampaignEvent distinguishes a completed departure from active mission 12.
- The first event sequence is Dock, then Manifest and BerthLog in either order, then Board. The board step records a lead for The Central Hub. The chapter selector uses a distinct Chapter.DeadCalm journal prefix and physical slots 2 and 3. It does not add historical evidence to the player’s campaign.
- Current Part 1 document inspection derives confirmed findings and open questions from retained evidence, including records whose physical items Ward lost. To check the result, compare the transit ledger before and after Rook decodes it.

### Saves and tests

The original version 4 implementation wrote separate Expedition_v4_ manual and checkpoint pairs. The current [version 5 reader](FIELD_STATUS.md) keeps versions 1–4 read-only. The newest valid timestamp wins within each slot. New Game clears the trail. A candidate save must replay its entire event sequence before it can change the live player. Keep event names stable and migrate the journal before changing prerequisites.

Run `python3 Tests/verify.py` and `python3 Tests/verify.py --sanitize` from Unreal. Campaign.cpp explores reachable objective combinations, compares converging district states, checks invalid sequences and replays a complete route after each step. DeadCalm.cpp checks both record orders, the campaign and chapter journals, and approximate walking clearance on a 25 cm grid using the same box layout as the game. It excludes camera, jumps, dynamic guards and Unreal physics. See [the route checklist](README.md) for controls and packaging. UE 5.5 compilation, old save files on disk, the document reader and the playable vertical slice still require engine validation.
