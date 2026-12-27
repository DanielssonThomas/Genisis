# Craft 3D handover · Genisis wildlife 3.2

**Independently approved and frozen.** The bear, boar and deer designs and their current animations were accepted together. The checkpoint `art/m3.2-wildlife` points to `a1624f7aeeef1badb784f8d959994abb0dd14084`. Its assets and runtime match the reviewed `19aae40` tree. Use the existing files for recovery. No regeneration, retouching, weighting or animation edits are authorized.

## Reusable modelling and integration lessons

- Block the profile with a few changing cross-sections along the spine. Shape the chest, shoulder, waist and haunch before adding the smaller silhouette accents. Inspect both ends and a high camera view.
- Let upper limbs overlap the torso where they rotate. Keep the abdomen out of leg groups and rigid facial details on the skull. Inspect each side in compression and extension for gaps, pinching and webbing. A local edge ratio alone cannot assess a shoulder.
- Bake a two-link leg solution against ankle paths in Blender. Keep the root fixed for distance-driven travel. Compare the stance trajectory with ground contact in the game. Terrain, turns and capped playback can change the result.
- Isolate one action per FBX, key both endpoints and disable NLA, extra leaf bones and simplification. Save the mesh and skeleton explicitly in Unreal. After closing the importer, reopen the packages and check skeleton identity, material, duration and live playback before processing another species.

## Genisis art decisions and approved frames

The [cast comparison](Wildlife/Cast.png) shows the doe beside the approved hare and settlers. Small dark eyes, broad sculpted forms, warm pigment and restrained highlights carry across species. The existing Lakeside writer supplies Surface UVs and Paint corner colors for M_Paint. Distinct masses and limb proportions do the work at village zoom.

| Animal | Approved render | Animation frame | Decisive shapes and movement |
| --- | --- | --- | --- |
| Bear | ![Bear](Wildlife/Bear.jpg) | ![Paw strike](Wildlife/Bear-strike.png) | Shoulder saddle, broad plantigrade feet, rounded ears and buff muzzle. A low weight shift supports the lifted forepaw. |
| Boar | ![Boar](Wildlife/Boar.jpg) | ![Rooting](Wildlife/Boar-root.png) | High withers, short legs, crest locks and a wedge head. The plate tips down between the tusks to root. |
| Deer | ![Doe](Wildlife/Deer.jpg) | ![Escape stride](Wildlife/Deer-flight.png) | Long neck, large rimmed ears, pale throat, flag and narrow split hooves. The doe unloads one hind foot at rest and extends into flight. |

The three-quarter stills are from the approved gallery. Animation frames are zero-based, 30 fps captures from Wild12 at 676, Wild13 at 504 and Wild14 at 401. Cast is Wild15 at 266. These are directed Unreal studies from the reviewed build.

## Failure cases and corrections

| Symptom | Cause and correction | Repeatable check |
| --- | --- | --- |
| First bear playback aborted with a missing skeleton | The importer retained a valid in-memory object without a saved package. Saving the skeleton and mesh explicitly fixed playback. | Close the importer and run ReadBack before playback. The separate FBX bind warning remains unresolved. |
| Boar snout sank 5.23 cm while eating | Checking the feet missed the rooting disk. Reducing the body drop from 9 to 3.5 cm left 0.27 cm clearance. | Sample all vertices across the feed cycle, then check the side view. |
| Deer muzzle stayed 7.52 cm above the feeding plane | The original 10 cm body drop was too shallow. At 17 cm the minimum was 0.52 cm. | Compare Eat and Drink at maximum reach. Check foreleg compression as well. |
| Rocks hid the end of the first walk | The staged path crossed a deposit. Turning back through the clearing exposed the legs. | Keep an unobstructed view alongside ordinary gameplay footage. |
| One controller run missed Z cycling | Hover was empty at the check. The cause remains unknown. | Six subsequent full tours passed with the original expectation intact. |

[Source inventory and recovery](../Art/Wildlife/README.md) · [Verification record and deferred engineering](Wildlife-3.2.md)
