# The Lost Expedition | CC0 source intake

All models and surfaces in PolyHaven are from https://polyhaven.com under CC0 1.0. See https://polyhaven.com/license and https://creativecommons.org/publicdomain/zero/1.0/. Each folder includes a source link and SHA-256 checksums. The inventory lists source geometry, not Unreal performance estimates.

Extract alongside Unreal. Keep each glTF, binary buffer and relative texture directory together. Use a working copy of the project for editor review. In the Content Browser import one .gltf at a time into /Game/Intake/PolyHaven/<asset>. Do not import the manifest or JSON metadata. Start with the medical box, military crate and radio. Check the material assignments, normal orientation, pivots, bounds in cm, simple collision, mesh count and LODs. Check foliage opacity and two-sided shading. Inspect the compressor and modular pipe set for draw calls before repeating them. Avoid overwriting existing packages.

The Surfaces directory contains standalone materials. Use diffuse as sRGB, roughness, metal and occlusion as linear masks and nor_dx as a DirectX normal map. Do not apply the OpenGL green flip to these standalone normals. The glTF models carry their own maps.

Candidate uses include Fort Ardent stores and clinic, Aegis workshops, underground pipe galleries, desert runway and flight line, and coalition relief posts. No gameplay behavior, Unreal packages, cockpit rigs, character meshes or animations are included. Review each candidate before extending the approved importer. The previous project ZIP is unchanged.
