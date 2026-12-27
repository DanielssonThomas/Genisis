# Craft 3D intake · Genisis wildlife 3.2

## A · Reusable production principles

- Inspect the smallest useful gesture in the actual game first. An animal lowering its muzzle reveals neck reach, muzzle shape, elbow compression, grass occlusion and foot contact in one shot.
- Keep the abdomen out of limb influence groups. An overlapping shoulder allows an editable boundary, but inspect the join at both ends of a stride. A numerical stretch test cannot decide whether a crease is a convincing shoulder.
- Check stance in two spaces. Compare an authored ankle trajectory to the expected travel curve and inspect the real ground moving past the foot. A good local result says nothing about a capped clock or abrupt turn.
- Close the importer. Reopen the packages in a new process and then play them. A reference can be valid in memory while its dependency is missing on disk.

## B · Genisis decisions

The supplied sheet and Craft 3D animal plate guide the wedge shape and tusks of the boar and the doe's ear rims, bib, split toes and flag. The bear was designed separately around the hare's small eyes, the cast's matte finish and the existing encounter space. Keep the hare and settlers pinned. Use original vertex colors with M_Paint. The shared writer preserves centimetres, +X forward, +Z up and Surface UVs. Keep every independently edited species in its own Blender file and Unreal folder.

The three 21-bone rigs share a hierarchy and motion writer. Proportions, pivot positions, stance, stride and feed angles live in the species recipes. A standing doe unloads one rear foot. The bear reaches with one paw. The boar lifts its snout for defense. The game decides who moves and wins. The review driver may stage unused takes.

## C · Failure cases

| Trigger and symptom | Cause and attempted remedy | Verified correction and remaining gap |
| --- | --- | --- |
| First bear playback aborted at BoneContainer.cpp with “Bear missing skeleton.” Inspect Saved/Lake/Pilot12/log.txt. | First import checked the object and saved its mesh and actions. No Bear_Skeleton.uasset existed after exit. Importer success alone missed it. | Explicitly save the newly created skeleton and mesh. ReadBack in a fresh commandlet checked all clip bindings. Fixed12 and Wild12 ran. A separate FBX relative-matrix warning remains, with no established link to the missing package. |
| Boar Eat reached −5.23 cm and Drink reached −3.74 cm. | The neck arc, projecting disk and 9 cm body drop together exceeded available clearance. Checking only the feet missed it. | Reduce body drop to 3.5 cm, keeping the disk. Minimum face heights became 0.27 and 1.76 cm. Recheck all vertices at every key and review the feeding clip. Rest still reaches −0.63 cm. |
| Doe food and water poses stopped high. | At 10 cm body drop, the lowest measured face vertices were 7.52 and 8.66 cm above the reference plane. | Move to 17 cm drop. Eat and Drink minima became 0.52 and 1.66 cm. The plane does not describe the actual water surface. |
| The first walking study ended behind a rock. | The camera followed the full 7.1 m traverse into the deposit. A closer crop could not show the legs. | Turn back through the clearing instead. Compare Source14 to Wild14 at 17 s. Preserve ordinary field footage and use the scrubber when plants obscure the orbit. |
| First controller tour missed Z after selecting the overlapping resident. | Hover was empty at the check. The reason is unconfirmed. | No selection rule or existing expectation was relaxed. Six full subsequent tours passed on source and package. Repeat with the game focused if it recurs. |

Detailed evidence and limits are in [the review record](Wildlife-3.2.md). Keep this intake in the project until a separate skill update is requested.
