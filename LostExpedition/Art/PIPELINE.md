# Unreal physical asset workflow

[Inventory and production gaps](../ASSETS.md) · [Source manifest](Inventory.csv) · [Reviewed props](ReviewedProps.json)

## Source of truth

- Keep original source files, license notices, vendor hierarchy, rig files and dependency lists together. Keep new deliveries in a separate intake workspace until reviewed. No network access is needed for the current library.
- `Content/Expedition/Shared` holds reusable categories. Characters separate Models, Skeletons and Animations. Materials and Textures are shared. Audio separates Effects, Ambience and Recordings. Other category folders cover physical objects, vehicles, boats, terrain, architecture and effects.
- `Content/Expedition/Sections/S01` through `S05` hold location-specific packages. Add a location and category under the relevant section. Empty folders are retained in Git with .gitkeep. Unreal may hide empty directories. The S04 aircraft directory is reserved only.
- Use one owner per package. Reference existing shared content instead of copying it. Use SM_ for static meshes, SK_ for skeletal meshes, SKEL_ for skeletons, PHYS_ for physics assets, A_ for clips, ABP_ for animation blueprints, M_ and MI_ for materials, T_ for textures, SW_ for waves and NS_ for Niagara. Append subject, variant and channel where needed. Preserve the existing WAV and texture basenames for compatibility.
- The two existing CC0 licenses are pinned by hash. Inventory.csv records path, role, section, origin, size, hash and destination. Status **synth** is local temporary audio. **hold** is excluded from the active library. Do not change a hash just to make a check pass. A changed file requires renewed review.

## Run and verify

From the Unreal directory run the following commands.

```sh
python3 Art/asset_pipeline.py
python3 Tests/Assets.py
python3 Tests/verify.py
./PackageMac.command --check
```

The preflight uses Python 3.9 or later. The full suite also needs Pillow and clang++. Run `python3 Art/asset_pipeline.py --write-header` only after changes to reviewed paths or the prop register. Commit the generated Source/LostExpedition/ExpeditionAssets.h with the register. Rebuild C++ after changing it.

On a build Mac use `./PackageMac.command` after the engine check passes. It runs preflight, builds the editor target, executes the importer and checks for a fresh completion receipt before starting the cook. For an interactive review run Art/import_expedition.py from the editor's Python menu after building the editor target. The script requires the editor Python and editor scripting plugins already listed in the project.

1. Inspect six textures, two material graphs and ten SoundWaves. Check the output log for import failures, missing dependencies and shader errors. Confirm roughness is linear, color uses sRGB and the green normal channel is flipped once. Check both normal directions under moving light. Only Breakers, Canopy and Monsoon should loop.
2. Repeat the import. Existing assets are checked rather than overwritten. The previous flat /Game/Expedition paths remain usable when the new equivalent is absent. If both paths exist, inspect references before consolidating in the editor. If the original source path has moved, verify the digest and relink the source in the editor. Never move referenced .uasset files using Finder.
3. Old scratch voices inside the cooked root will fail preflight. Preserve them outside the cook root after checking references in the editor. Do not recook them without documented rights. The packaged runtime uses written transcripts when those sounds are absent.
4. The automatic path accepts only the reviewed source set and explicitly registered prop packages under /Game/Expedition. New vendor maps, plugin content, sidecars and other package types require a deliberate review and an extension to the allowlist. No automatic import of arbitrary model files is enabled.

## First static mesh review

The one enabled intake path is a **potential** replacement for the visual layers of the three Fort Ardent cots. Existing instanced bedding remains until approval. No cot is bundled. Use an original or appropriately licensed static model, facing along local X, with the pillow at negative X and a floor-centered pivot. In centimetres, the accepted envelope is 185–238 long, 74–112 wide and 45–78 high. The X/Y center and minimum Z must be within 2 cm of the specified pivot. The floor is at 4 cm. Each collision proxy remains 238 × 112 × 60 cm. Reject a visual mismatch even if it fits the envelope.

Inspect the model in a separate staging project in UE 5.5. Check scale, pivots, normals, tangents, UV seams, material slots, texture budget, LOD transitions and simple collision. Confirm an ordinary raster fallback on the target Mac. Keep visual instance collision disabled. Verify door clearance, bedside pickup reach, crouch and camera collision at each position. Use the editor's migration tools to retain dependencies. Keep the final map safe if the asset is absent.

After review, the following is the **entry shape** for ReviewedProps.json. Replace every description with the actual finding, include each transitive project dependency with its SHA-256 and set approved to true only after sign-off. Do not copy an incomplete entry into the register.

```json
{
  "/Game/Expedition/Sections/S01/FortArdent/Furniture/SM_FieldCot": {
    "engine": "5.5",
    "approved": false,
    "reviewer": "",
    "license": "",
    "scale": "",
    "materials": "",
    "textures": "",
    "collision": "",
    "lods": "",
    "nanite": "",
    "dependencies": "",
    "performance": "",
    "packages": {}
  }
}
```

Package keys omit the file extension and object suffix. Compute hashes with `shasum -a 256` on the reviewed .uasset files. Only the approved cot and declared dependencies are added to the static prop allowlist. The editor checks mesh class, material assignment and reported non-engine references. At runtime the code checks bounds again, uses an instanced group and preserves the original collision. If an approved replacement cannot load, the temporary bed remains and the log reports it. The review text documents a human inspection, not an automated assessment of artistic quality or licensing.

## Other acceptance gates

| Gate | Required evidence before integration |
|---|---|
| Ownership | Asset name, author, original files, purchase or grant evidence, project and distribution rights, credit obligations and restrictions on redistribution of source. Keep private receipts outside the repository. |
| Engine and dependencies | Import or migration log in UE 5.5. Include parent materials, textures, meshes, skeletons, physics assets, animation blueprints, sounds and necessary plugins. Inspect references and cook without missing imports. |
| Environment | 1 Unreal unit per centimetre, matching grid and pivots, consistent texel scale, door swing and ramps, walkable collision, player and guard path checks, sight and prompt traces, light and audio coverage. Preserve the current actor's interaction interface and persistent ID. |
| Character | Match the approved identity and costume. Verify reference pose, root motion policy, bone mapping, skin weights, cloth, weapon sockets, collision capsule, physics asset, facial curves, animation blending and lower LODs. Test equipped, injured and cinematic states. No generic replacement rig is approved. |
| Vehicles and boats | Verify wheels or hull, joints, center of mass, seats, interaction points, collision and damage zones. Require movement, input handoff, audio, HUD, save and recovery tests before enabling use. The existing scripted departure is not proof of a drivable vessel. |
| Performance | Record target hardware, LOD triangles, material slots, texture memory, pooled allocations, draw calls and frame times. Inspect foliage overdraw and shadow cost. Test ordinary LODs before considering Nanite. Verify streaming boundaries before changing the Entry map architecture. |

No production readiness claim follows from file presence or an offline pass. Keep an asset out of gameplay when the role, rights or dependencies are uncertain.


## Parts One and Two field kit

[Model inventory and hashes](Props/Models.csv) · [Authoring code](field_kit.py) · [Unreal runtime](../Source/LostExpedition/FieldKit.cpp)

The 54 models are original temporary hard-surface and environmental studies generated for this project. They share Field.mtl. No marketplace files, account entitlements or external geometry were used. The prior 21 media files remain in Inventory.csv. Never count generated C++ arrays or the shared palette as additional models.

- Black Tide uses the archive gate, parked logistics truck, sealed freight, fuel bank, pass, dossier and medical case.
- White Rain and Fort Ardent use the survey beacon, evidence, receiver, relay, desk, breaker, locker, stores, temporary beds, mast, rock formations and understory. Reviewed cot imports retain priority.
- Kestrel uses bollards, shutters, freight, stalls, ledger, note and medical shipping props.
- Sea stops use helm, briefing, records and terminal models. These represent existing interactions only. A helm does not add vessel physics.
- Aegis uses district markers, records, communications, controls, the range target, microscope, isolation valve and helm. Keep contacts, evacuees and photographed evidence on their dedicated paths.
- Ward uses the existing weapon transform for the carbine and machete. Guard weapons still need their own pose and equipment pass.

### Authoring

From Unreal run `python3 Art/field_kit.py --write` after editing the master shapes. Review the OBJ, MTL, CSV and FieldKitData.inl diff together. Use `python3 Art/field_kit.py` to check parity. The centimeter, Z-up OBJs and the compiled vertex arrays are two exports of the same masters. A C++ rebuild makes the arrays available to ProceduralMeshComponent. No OBJ import or duplicate cook packages are needed. The regular texture and audio importer remains separate.

### Editor acceptance still required

Check front faces, palette, attachment visibility, held weapon alignment, door clearance, floor contact, drops, pickups, saved states and district shutdown. The meshes have flat colors and no UV textures, skeletal rigs, authored LODs or Nanite data. Collision stays on the existing parent proxies, which can be larger than the visible equipment. Profile CPU construction, section draw calls and memory on the target Mac. Before final art approval replace repeated runtime geometry with profiled instanced meshes where appropriate, add wear materials, verify collision and review all camera distances.
