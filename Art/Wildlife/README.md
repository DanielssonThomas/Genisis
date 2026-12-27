# Wildlife production

**Milestone 3.2 is approved and frozen.** Preserve the bear, boar and deer designs, materials, geometry, skeletons, weights and all animation takes. Do not regenerate, reimport or polish them. The production procedure below is historical reference for separately authorized work.

## Verify and recover

Run `./Tools/Lakeside/Baseline.ps1` from the project root for both pins, or add `-Family wildlife` to check only the 70 files from commit `a1624f7aeeef1badb784f8d959994abb0dd14084` (tag `art/m3.2-wildlife`). The fixed Git tree supplies the inventory even if a local file disappears. Binary comparisons use raw bytes. Python and the wildlife playback source allow Git checkout line endings.

| Protected responsibility | Count | Paths |
| --- | ---: | --- |
| Editable scenes and recipes | 8 | Three .blend scenes, three species scripts, anatomy.py and movement.py here |
| Unreal meshes, skeletons and animation sequences | 59 | Content/Art/Wildlife/{Bear,Boar,Deer} with 18, 18 and 17 clips respectively |
| Production and playback | 3 | Tools/Wildlife/Bake.py, Tools/Wildlife/Import.py and Source/Genisis/Motion/Wildlife.inl |

The existing 35-file M1 check also covers the shared forms.py writer and M_Paint material. The full checkpoint preserves shared sampling, blending and integration code. Their general-purpose files remain outside the wildlife byte check. This gate detects changes to pinned paths. It does not evaluate new files or certify future engine behavior.

For recovery use `git worktree add --detach ../Genisis-Wildlife-Recovery a1624f7aeeef1badb784f8d959994abb0dd14084` from a clone with full history. Inspect the separate checkout before copying any file. The wildlife check is read-only. The older M1 restore switch does not restore wildlife. Keep changes outside accepted assets intact and verify both pins again from the current checkout.

Open [Bear.blend](Bear.blend), [Boar.blend](Boar.blend) or [Deer.blend](Deer.blend) in Blender 5.3.1. Each scene is independent. Select Armature and open the Action Editor. Use the Movement, Expression and Body bone collections to isolate controls. Select the coat to edit its rest mesh, weight groups and Paint corner colors. Use material preview or Solid with Color set to Attribute. Original Lakeside and Motion scenes are read only.

All three models and actions were authored locally for this milestone. They use centimetres, +X forward, +Z up and 30 frames per second. No external textures, imported rigs, model downloads, output from an image generator or random geometry. The surface uses the existing M_Paint shader in Unreal. Source geometry has one slot, Surface UVs and matte vertex pigment.

## Historical production procedure

Keep a Git checkpoint before an edit. Manual changes belong in the species scene. Save actions with fake users, preserve names and key frames 1 through N+1 for N intervals. The timeline opens on Idle. For export from the saved scene run this from the checkout root with the editor closed.

```powershell
$engine='C:/Program Files/Epic Games/UE_5.7/Engine'
$blender="$env:LOCALAPPDATA/Programs/Blender Foundation/blender-5.3.1-windows-x64/blender.exe"
$species='Deer'
& $blender -b --factory-startup --python-exit-code 1 --python Tools/Wildlife/Bake.py -- $species edit
if($LASTEXITCODE){throw 'Export failed'}
& $blender -b --factory-startup --python-exit-code 1 --python Tools/Wildlife/Audit.py -- --orbit $species
if($LASTEXITCODE){throw 'Pose audit failed'}
foreach($mode in 'Import','ReadBack'){
    & "$engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$pwd/Genisis.uproject" -run=pythonscript "-script=$pwd/Tools/Wildlife/Import.py" '-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=False' -unattended -NoSound -NoSplash -NoLiveCoding -NullRHI "-$species" "-$mode" "-abslog=$pwd/Saved/Wildlife/$species-$mode.log"
    if($LASTEXITCODE -or !(Select-String -Quiet "WILD ready $species" "Saved/Wildlife/$species-$mode.log")){throw "$mode failed"}
}
./Tools/Lakeside/Baseline.ps1
```

For procedural changes use `block` in place of `edit` to inspect the four unposed views in Saved/Wildlife. Omit the mode to **replace that species scene** from the recipe before exporting. This discards manual corrections to that scene. Keep a separate copy or branch. Never run Art/Lakeside/export.py to make these animals.

[Anatomy](anatomy.py) reuses the original ring, pigment and FBX-compatible skin writer in Lakeside/forms.py. [Bear](bear.py), [boar](boar.py) and [doe](deer.py) own the section profiles, joint positions, detail, stance and reach. The bear has a high shoulder saddle, broad plantigrade feet and separate toes. The boar has shorter legs, bristle locks, rooting plate, tusks and split hooves. The doe carries a pale throat and flag tail on an elongated neck and high haunches. Overlapping skinned patches allow independent limbs without stretching the abdomen. Keep ear groups separate and facial marks rigid to Head.

Root is fixed. Spine translates. Chest and Pelvis carry the fore and hind chains, respectively. Neck and Head have separate axes. Each leg runs from Thigh through Shin to Foot, with different bind lengths and bend directions per species. Two-link solutions are baked by [movement.py](movement.py) so no external solver is needed in the scene. The study jump raises Spine. Production travel is in-place with displacement controlled by Grove.

## Animation bindings

| Context | Authored clips | Trigger |
| --- | --- | --- |
| At rest | Idle, Scent, Alert, Rest | Waiting with individual offsets, stopped flight or rush, fatigue |
| Travel | Walk, Stalk, Escape, Rush | Moving normally or seeking water, foraging, fleeing, charging. Deer have no Rush. |
| Food and water | Eat, Drink | Grazing, berries or drinking |
| Encounter | Threat, Defend | Opponent engaged, or attacking. A bear swipes. The boar toss and doe kick can be previewed even when simulation rules do not request them. |
| Directed only | Start, Stop, Run, Turn, Rise, Leap | Extra clips in studies 12–14. Ordinary starts, turns and recovery use the existing heading and blended pose system. |

There is no wildlife health, injury animation state or death timer in the simulation. Away animals are hidden. Commands, feeding outcomes, yields and threat outcomes remain simulation decisions. The new species is appended as ID 3 and uses existing serialized Beast fields. Older worlds retain their recorded rosters. A pre-3.2 engine cannot load a roster containing ID 3.

[Bake](../../Tools/Wildlife/Bake.py) reopens the scene, exports one bind FBX and one FBX per take with no leaf bones, NLA or simplification. [Import](../../Tools/Wildlife/Import.py) uses the legacy UE 5.7 importer with one process-scoped override. It saves the mesh and skeleton explicitly. Repeat in ReadBack mode to check package, slot, skeleton and duration after process shutdown. Review bind warnings and the actual rendered poses. The audit reports stretch on edges over 0.5 cm, face rigidity, minimum height and planted horizontal and vertical ankle residuals. The optional orbit uses the first Idle frame.

[Playback](../../Source/Genisis/Motion/Wildlife.inl) loads /Game/Art/Wildlife/Species/Species and SpeciesAction paths on first use, then shares clips across instances. Keep walk / fast distances consistent with the gait bake when changing proportions. Current distances in cm are bear 90 / 162, boar 54 / 126 and deer 88 / 186. [Queries](../../Source/Genisis/Selection/Query.cpp) use animated joints, including the lowered head. The existing hover and selection pass marks the whole poseable mesh. No physics asset is needed by these query-only actors.

[Approved references and Craft 3D handover](../../Evidence/Wildlife-lessons.md) · [Verification and deferred engineering](../../Evidence/Wildlife-3.2.md)
