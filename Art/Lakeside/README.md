# Lakeside art sources

The standalone asset set includes the editable sources in `Art/Lakeside`, the Unreal assets in `Content/Art/Lakeside` and the export and import tools in `Tools/Lakeside`. In Unreal Engine 5.7, open **Content → Art → Lakeside** to browse the meshes, materials, skeletons and animation sequences. Keep that folder path intact when copying the set between checkouts.

The named gameplay checks below refer to the separate lakeside scene integration. The asset set alone does not add a playable scenario, change world generation or modify saves.

The editable .blend files here are generated from the neighbouring scripts. All geometry, paint, rigs, poses, clips and shader masks in this family are original to this project. The supplied two-panel concept informed colour, gesture, silhouette and composition. No pixels were projected or traced into the assets. No external meshes, texture libraries, stock rig, retargeter or motion library are needed.

## Comparing silhouettes

The reviewed baseline is preserved on `checkpoint/art-1.5`. Open a character mesh in Blender and expand **Object Data Properties → Shape Keys**. Start at the neutral basis. **Build**, **Shoulders**, **Torso**, **Face**, **Bearing** and **Cut** change the profile. The matching cord uses the first three controls and Bearing. Height comes from the component scale, which also scales the length of a planted step. **Blink**, **Glance**, **CurlL** and **CurlR** add expression over the common bone clips. The eye and hand poses are keyed by Grove during playback. Native Blender actions contain the skeletal motion.

The FBX pass exports shape keys with modifiers disabled, preserves the mesh's armature binding and removes the redundant mesh-only pose after matching its root against the full bind pose. Both initial import and reimport must enable morph targets. M_Paint must also compile with morph support. The Identity captures exercise both the largest profile changes and closure of the eyes.

## Rebuild or revert

The current editable files use Blender 5.3.1. On Windows the default executable is in `%LOCALAPPDATA%/Programs/Blender Foundation/blender-5.3.1-windows-x64`. Pass `-Blender 'C:/path/to/blender.exe'` for another install of the same version. The original 4.3.2 sources are preserved at `lakeside-assets` commit `a42bc4d`. Use a separate working directory when inspecting those files.

Close the editor. From the project root run `.\Tools\Lakeside\Assets.ps1 -Family all`. Pick one row below for a smaller pass. The command overwrites the corresponding .blend files, writes temporary FBX to Saved/Lake/FBX and imports to /Game/Art/Lakeside. It also regenerates the common M_Paint material. The command stops on Blender exceptions, import errors or a missing completion marker. See Saved/Lake/import.log.

| Family | Editable source and regenerated files | Checks |
| --- | --- | --- |
| pilot | export.py, forms.py, settlers.py → Gauge, Mara, MaraCord, Walk | Run twice for same-path reimport. Capture Pilot and check pole, boot contact, skin and pendant. Run people afterwards to restore all actions in Mara.blend. |
| people | settlers.py, portrait.py, tailor.py, identity.py and gestures.py → Mara, Linn, Finn, Birch, MaraWinter, FinnWinter, fitted cords and six actions | Fit, Winter and Swap show body variants. Film tests Indicate, Hesitate and Answer. |
| hare | hare.py → Hare, Listen, Crouch and Bound | Hare follows the ears, push, flight, landing and recovery. Both eye regions must stay on Face. |
| woodland | woodland.py and leaves.py → Woodland.blend, sixteen individual static meshes, M_Field, M_Blade and M_Water | Stills, Zoom, Study and Quarry test placement, coverage transitions and depletion. |

Keep hand changes in a separate file such as Art/Lakeside/Edits/MyOak.blend before regeneration. There are no separate manual overrides in this pass. For rollback, restore the chosen family's scripts and matching generated files from a known good snapshot, then rerun that family and its checks. Restore Tools/Lakeside/Import.py with the shared material assets when changing the material contract. For a skeleton change, restore both skeleton and all dependent meshes and clips together. Leave other project art and local changes in place.

The full build runs `Tools/Lakeside/Inspect.py` to reopen all nine files and verify their data and animation slots. `clearance.py` checks deformed hand and forearm surfaces against the opposite forearm and tunic front at every authored frame in the named poses. `bind.py` uses Blender's bundled NumPy to remove single-precision drift from the rest transforms and derive matching skin cluster matrices before serialisation. Its exporter hook is scoped to the current mesh export. The importer rejects reconstructed poses and expects ten valid ones for a full build.

## Exchange contract

- Blender 5.3.1, build 6dba84d904e6, GPL-2.0-or-later. Built-in FBX exporter, metric units at 0.01, centimetre coordinates, +X facing, +Z up. Meshes have local ground or boot pivots. The asymmetric gauge imports at Z 0–100 cm, +22 X and −14 Y. The woodland RNG is 731, all other modelling and poses are deterministic. The clearing uses 731 and named local streams in Grove.
- UE 5.7.4 CL 51494982 under the Unreal Engine licence. The editor commandlet selects the engine's FBX factory by disabling Interchange FBX for this process only. No global importer or editor plugin change is required. Geometry carries corner paint, surface UVs and authored normals. M_Paint reads pigment and filtered grain. M_Field adds filtered world coverage and contact. M_Blade sinks near grass and clustered sprays across overlapping ranges. M_Water uses depth fade, a layered noise slope, per-pixel translucent lighting and optional screen-space reflections. M_Paint reads three alpha regions for the original cloth, hair and skin palettes. These maps are evaluated procedurally. There are no texture files to find at runtime.
- Mara_Skeleton uses 17 deformation bones. Hare_Skeleton uses 12. Each has one Root. No leaf bones or controllers are exported. HandR is the grip attachment and Head is the gaze anchor. The cord follows the torso and neck through leader pose. Each mesh has one material slot. Export uses 30 samples per second without key reduction. Walk is one metre in one second. The exporter checks both support intervals against the ground and linear foot travel before saving. Runtime samples by displacement. Idle and Answer last 3 seconds, Indicate, Hesitate and Reach last 4. Listen lasts 2.8 seconds, Crouch 0.8 and Bound 0.5.
- FFmpeg 9.0.2 full build, GPL-3.0-or-later, encodes H.264 review files. Blender, the editor Python environment and FFmpeg are authoring or capture tools. The game loads cooked assets through existing /Game/Art packaging settings.

For a new gesture add an action to gestures.py, its import duration and name to Tools/Lakeside/Import.py, then choose the clip in Source/Genisis/Lakeside/Playback.inl. Answer demonstrates this on the reply turn. The Swap fixture chooses a spruce at the oak transform and uses the alternate adult meshes on the existing skeleton. Neither change needs a simulation action or a model call.
