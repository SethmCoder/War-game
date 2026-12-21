# The Lost Expedition | Physical asset inventory and integration report

**Source audit complete. Unreal import and playtest pending.** The workspace contains six 1K texture maps and fifteen WAV files. The [field kit](Art/Props/Models.csv) adds 54 original temporary OBJ models and a shared material palette for Parts One and Two. There are no authored skeletons, animation clips, Niagara systems, Unreal maps or Unreal asset packages. The existing game constructs temporary geometry on the engine Entry map. No additional assets were downloaded, bought or licensed.

[File inventory with format, source, SHA-256 and package destination](Art/Inventory.csv) · [Intake and editor checks](Art/PIPELINE.md) · [Campaign reference](../Docs/Expedition_Canon.md)

## What can be used now

| Source | Review | Integration state |
|---|---|---|
| Concrete | Three 1024 × 1024 JPEGs. RGB base color, grayscale roughness, RGB OpenGL normal. [Local CC0 notice](Art/concrete/LICENSE.md) | Source bindings cover the archive, Fort Ardent, the port street and now the clinic and adjacent plaster storefront walls. |
| Forest Floor | Three 1024 × 1024 RGB JPEGs. Base color, roughness, OpenGL normal. [Local CC0 notice](Art/forest_floor/LICENSE.md) | Ground at the survey landing and Fort Ardent. The importer makes the color map sRGB, keeps data maps linear and flips normal green once. |
| Ambience | Canopy, Breakers and Monsoon. Original synthesized 12-second loops. | Existing location and weather mix. Temporary audio, not location recordings. |
| Action and radio | Carbine, Blade, Step, LeafStep, Impact, Receiver and Pattern. Locally synthesized. | Gameplay cues and receiver playback. Temporary sound design. |
| Dialogue on hold | Vale, Officer, Machinist, Colonel and LabNote. Temporary speech renders from voices.py. Distribution rights unconfirmed. | Excluded from import and runtime lookup. Their written evidence remains. Obtain cleared performances before release. |

All audio is 24 kHz mono 16-bit PCM. The six JPEGs occupy 4,320,373 bytes. Ten active WAVs occupy 2,248,280 bytes. Five held WAVs occupy 1,094,348 bytes. File size does not measure runtime GPU or audio memory. The legacy Godot maps have the same hashes. The five existing source ZIPs contain no additional unique media or meshes. The website image, build icons, generated engine caches, Unity scene and exported Godot game are outside the Unreal asset library.

**Successfully connected in source** — the inventory drives ten sound paths and two material paths. The loader supports prior flat package locations. The Kestrel wall module retains the existing openings, collision, roof trim and interactive doors. Repeated panel sizes share material instances. The cot adapter supports three instanced visuals while retaining the existing gameplay collision boxes. Its approval register is empty. **Zero new meshes or compiled materials have been verified in Unreal.**

## Inventory and manual acquisition list

Everything described as temporary below is existing source-generated geometry or behavior. Acquire a matching licensed asset or commission original work for each gap. The example formats are intake candidates and still need review.

| Category | Current representation | Required assets and purpose |
|---|---|---|
| Character models | Temporary primitive Ward and shared guard/civilian bodies | Approved Ward head and body with raid, survey and survivor outfits. Distinct Arlen, Nadir, Voss, Imani, Rook, Saran and Cross likenesses. Modular expedition, guard, crew and civilian sets. No generic head substitutions. |
| Skeletons | Component hierarchy and movement capsule only | UE 5.5 skeletal mesh, reference pose, skeleton, physics asset, root, twist bones, hand and equipment sockets. Facial rig or morph targets where available. |
| Animations | Procedural limbs, poses, camera blocking and gestures | Authored locomotion, turn, crouch, jump, landing, injury, aim, reload, weapon transitions, directional attacks, defense, treatment, inspection, dialogue and evacuation clips. Blend spaces, montages and facial tracks matched to the cast. |
| Weapons | Temporary player carbine and machete meshes, proxy guard weapons, traces and combat rules | Carbine with magazine, sights, bolt and muzzle sockets. Machete, distinct sword shapes and scabbards with documented grip and blade endpoints. |
| Equipment | Field kit pickup props, primitive packs, lamp and tablet UI | Field pack, harness, helmet, lamp, camera, tablet, dressing, rations, radios, tool roll and mission-specific evidence props. |
| Buildings | Generated archive, fort, town and platform structures | Tropical concrete bay kit, damaged wall variants, door and window frames, roofs, stairs, railings and steel deck modules. Separate moving doors and clear interior access. |
| Environment models | Block coast, retaining walls and cargo silhouettes | Basalt cliffs, boulders, breakwaters, shoreline debris, dock piles, containers, pipes and signs. |
| Terrain | Flat slabs and bounded regions | Authored heightfields, coast and river splines, erosion masks, landscape layers and water surfaces. Coordinate units and coastline heights with existing routes. |
| Vegetation | Instanced primitive trunks and procedural fronds | Palm and broadleaf variants, fern clusters, vines, ground cover and wind masks with simple trunks and low-cost distant silhouettes. |
| Vehicles | No production road vehicles or driving implementation | Only acquire once a mission requires a vehicle. Obtain body, chassis, wheels, suspension, collision, damage variants, cockpit, engine and impact sounds as a coordinated set. |
| Aircraft | None. The Aviation stand is empty. | Deferred to Section 4, with reuse in Section 5. No selection, purchase, rig, controls or flight development in this pass. |
| Boats | Temporary patrol vessel geometry, gangway and scripted departure | Patrol vessel, cabin with accessible deck and controls, tender, mooring and hull collision, wake, motor and water audio. Independent navigation and damage remain future work. |
| Interior objects | Simplified mission fixtures and pickups | Separate operable locker, breaker, evidence folders, terminal, switches, med cabinet and receiver with known pivot and use point. |
| Furniture | Temporary cots, racks, market counters and work tables | First review target is a 1:1 field cot with bedding. Then storage shelving, medical beds, desks, chairs and tool benches. |
| Machinery | Block industrial lines, antennas, radio racks and hangar controls | Conveyor segments, generators, pumps, test instruments, utility manifolds, cranes and radar assemblies with movable elements and state variants. |
| Materials and textures | Two CC0 sets, flat engine colors | Weathered painted steel, wet concrete variants, oxidized metal, wood, fabric, glass, rubber, sand, vegetation, skin, water, leak marks and stencil decals. |
| Audio | Ten temporary synthesized cues and five held voice reads | Cleared cast dialogue, footsteps by substrate, interior room tone, tropical wildlife, machinery, equipment foley, marine engines and dynamic mix assets. |
| Visual effects | Procedural rain, flash lights, fog, tracer meshes and camera effects | Scalable spray, rain impacts, muzzle flash, sparks, dust, smoke, wake and structure-failure effects with bounds and low-end variants. |

## Campaign priorities

1. **Section 1 · Archipelago.** Start with Ward, locomotion and grip alignment, the Fort Ardent cot and room kit, jungle layers and a complete Kestrel clinic. Follow with the archive, survey team, Glass, Graycap, Blackwater harbor and vessel. Validate the routes before decorating.
2. **Section 2 · Aegis.** Reuse Ward, Imani, Rook and Saran. Add Cross, differentiated civilians and work crews. Prioritize safe deck crossings, clinic beds and rescue paths, industrial and research equipment, lower-gallery flooding, defense controls and departure effects. Flightline remains an on-foot investigation.
3. **Section 3.** The approved reference ends with an incomplete inland transfer clue. Underground service corridors, rock, cable trays, lighting and utility props are provisional candidates only. Defer location-specific acquisitions pending a confirmed section brief.
4. **Section 4.** Reserve the first aircraft asset requirements for the eventual section brief. Aircraft type, crew, environment and control requirements remain undecided.
5. **Section 5.** Reuse approved shared assets, including future Section 4 aircraft if appropriate. No unique vehicle, region or character list was supplied. Do not purchase a second set on speculation.

## Remaining validation

The offline checks cover source hashes, JPEG decoding, audio levels and format, import destinations, quarantine rules, missing license evidence, duplicate paths and changed dependencies. The Mac build check could not find Unreal Editor 5.5, Build.sh, RunUAT.sh or full Xcode. Import, shader compilation, actual package dependencies, mesh inspection, skeletal retargeting, collision, navigation, lighting, streaming, audio playback and performance remain unverified.

The 16 GB target shares memory between CPU and graphics. Keep the two 1K sets, profile a single furnished room first, then test the grove and busiest dock. Record frame time, peak memory, visible primitives and texture pool warnings before increasing density. The current always-cook folder, synchronous loads, individual block actors and movable lights will need profiling as content grows. No claims of Nanite support, automatic LOD generation, World Partition streaming or measured performance are made.
