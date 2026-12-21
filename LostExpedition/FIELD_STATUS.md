# Field systems • implementation and verification

Read [the production specification](../Docs/Expedition_Canon.md) for the intended story. This report describes the Unreal 5.5 source at the time of integration. No Unreal binary or end-to-end gameplay result is available.

## Controls and scope

| Access | Implemented source behavior | Still to verify or produce |
|---|---|---|
| Tab, arrows, Enter or mouse | Seven pack groups. Stack quantity, load, condition, equipment, medical use and provisions. X switches an available weapon or stows it. R reloads. H treats injury in the pack. G drops a dressing, rations or a stowed headlamp onto clear ground. E retrieves. | Test pickup placement, camera and full-pack messages. Custom icons, free rearrangement and attachments are absent. The carbine uses a shared reserve. There are no individually numbered magazines. |
| T, then Missions or Map. M also opens the map. | Slate tablet reads campaign events and discovered locations. Active intent, completed events and selected opportunities share existing world flags. No automatic objective position or distance. Esc closes the tablet. | Confirm focus after search, reading and switching tabs. Test controller navigation. Some story interactions remain ordered. Full alternative routes need authored spaces. |
| E at a physical record, or Tab → Evidence | Linked paper and electronic records use the existing reader. Up/down scroll, left/right turn sheets, Z cycles text size, Y rotates 180 degrees, B marks analyzed. Esc returns to the caller. | Pages use reflowed text, color and basic diagrams. No photographic facsimiles, free rotation, manual camera tool or authored photographs. |
| T → Archive or Comms | Search titles, keys, sources and bodies. Cycle eight categories or all records. Archive copies are independent of carried originals. An over-capacity evidence pickup retains a digital copy. The Open Water capture has an original synthetic sound in Art/Pattern.wav. Run the editor importer to hear it. | Spoken records are transcripts. Playback, audio mixing and loaded media need engine validation. |
| T → Board | Pin examined records, select two pins, choose Unknown, Suspected or Confirmed, save a short note, revisit or delete a link. Pin pairs are order independent. Manual labels never award story progress. | Connections are a text diagram and list. No free-position canvas. Only the vessel comparison currently validates a player deduction against a mission. |
| E at the gold desk beside the Fort Ardent workshop locker, or E at the vessel board → Intelligence and storage | Each physical site opens a local Storage tab. Transfer single items, move reserve ammunition and service weapons. Equipped gear and mission objects are protected. Ward retains his machete for departure. The tablet opened with T has no remote transfer permission. | One desk per site consolidates the functions. Dedicated cabinets, transfer manifests, and a fort return voyage are unbuilt. A stored item stays at its site. |
| F5 manual, F8 checkpoint, F9 manual load | v5 adds archived IDs, examined state, pin pairs, annotations, condition, world drops and two stores. Campaign and direct chapter retain separate slot pairs. The reader derives old archive copies from earned records and journal entries. It grants no previous analysis or theories. | Requires actual files and Unreal serialization tests. Older saves already past a location retain their progress. No automatic replay of new Graycap or Blackwater scenes. |

## Reuse and narrative integration

The project still uses the same character, controller, HUD, interaction interface, combat, mission trail, pickup identities, rotating save pairs, Slate reader and runtime-built environments. Original manuscripts remain unchanged. Player-facing strings use Ward and Rook. Historical animation type names and the old mission-six journal key remain internal for compatibility.

Ward can carry intelligence through White Rain while losing physical gear. The updated sea route includes Graycap, a regional command exchange, a partial chart and a patterned transmission. Saran’s confrontation is represented by a short transcript and a command state change. The guard system adds coarse sound localization, visible casualty checks and nearby reports for archive posts. The new response is local to those posts. It does not simulate every district’s staffing, missing-person checks, infrastructure alarms or reinforcements.

The runtime still opens on the earlier raid. Fort Ardent is the present-day starting point. The framing scene, expanded briefing, all six memory sequences, alternative district solutions, authored characters, broader island simulation and full civilian response remain production work. See the [Aegis implementation report](AEGIS_STATUS.md) for the later district, interaction and mission work. The sea transitions use short bounded regions and teleports.

## Verification

From Unreal, run `python3 Tests/verify.py` and `python3 Tests/verify.py --sanitize`. The scripts check art, audio, input mappings, source integration and 15 engine-independent C++ suites. They cover capacity, classifications, link eligibility, transfer restrictions, archive source mapping, guard detection, campaign replay, migration version rules and approximate deck clearance. The source checks do not exercise Slate, Unreal Header Tool, actual save serialization or controller focus.

### Required UE 5.5 acceptance pass

1. Follow [the project build instructions](README.md). Use Standalone Game. Keep copies of older saves. Verify title and pause navigation before and after visiting the tablet.
2. Recover the dossier, examine it without B, reopen it, press B and check the board. Confirm White Rain removes the physical pack and retains archived intelligence. Ensure no unearned records appear.
3. At the fort equip, stow and drop the lamp. Save and reload. Retrieve once, store it, and compare inventory, weapon condition and capacity before and after retrieval. Attempt an over-capacity transfer and confirm the source remains intact.
4. Compare two analyzed records, save a suspected connection and edit it in reverse selection order. Reload. Verify one connection with the revised note and no undeserved objective change.
5. Follow the campaign through the ledger, Glass, Graycap, Blackwater and Open Water. Check the chart, receiver capture and distinct vessel store. Compare against direct chapter entry, which must not fabricate Part 1 findings.
6. Test both Dead Calm record orders. Reject an unsupported dispatch and verify the board remains usable. Confirm the correct comparison persists through save, restart and resume. Verify an invalid newest copy falls back without altering the older file.
