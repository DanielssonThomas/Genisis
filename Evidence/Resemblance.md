# Family resemblance · design review #153

**[Owner decision](https://github.com/DanielssonThomas/Genisis/issues/153#issuecomment-8157191090).** Plan modular hair and clothing (C) after the #51 age-stage art review. Keep the approved cast intact. This study covers design only.

**Recommendation.** Start that work with one fitted adult and use the small palette in A for family resemblance. Give players independent cuts and clothing through C. The palette alone is cheaper but cannot change a silhouette. Keeping today's presets (B) costs nothing and makes relatives harder to distinguish in winter.

## What the six adults support

I opened the six [approved scenes](../Art/Lakeside/README.md) read-only in Blender 5.3.1 at `e77371b`. [Inspect.py](../Tools/Lakeside/Inspect.py) ran `scene(path, True)` for each. All six returned the same rest digest for 17 bones and passed the armature, normalized weights, six action names and absence of shape keys checks. I counted mesh vertices and inspected material slots and corner colors on every mesh. [Baseline.ps1](../Tools/Lakeside/Baseline.ps1) with `-Family people` matched all 24 pinned objects.

| Scene | Body vertices | Hair and clothing in body | Separate mesh |
| --- | ---: | --- | --- |
| Mara | 17,546 | Dark bun, teal tunic | MaraCord |
| Linn | 17,546 | Same bun and tunic, wider fit | LinnCord |
| Finn | 16,784 | Gold swept locks, beard, ochre tunic | None |
| Birch | 16,784 | Same locks and beard, narrower fit | None |
| MaraWinter | 18,362 | Dark bun, blue-green long sleeves | MaraWinterCord |
| FinnWinter | 17,600 | Gold locks, beard, rust long sleeves | None |

Each cord has 1,050 vertices. All nine meshes have one Paint slot. [The generator](../Art/Lakeside/settlers.py) builds the cap, locks and bun or beard on Head inside the same mesh as the face, tunic, sleeves, belt and boots. Separate surfaces within that mesh have no runtime part selector. The hem blends across hips and both thighs, sleeves across shoulders and elbows. Each cord blends Chest and Neck and follows its own garment profile. [Import](../Tools/Lakeside/Import.py) uses the Mara skeleton and M_Paint with vertex colors. The painted corners carry final shades including folds. A whole-body tint would also affect eyes, cuffs and boots.

[Playback](../Source/Genisis/Lakeside/Playback.inl) selects Mara or Finn by the female flag, then Linn or Birch for style 4–7 in ordinary camps. The review scene uses LakeSwap. Winter replaces the complete body in each pair and switches the matching cord through leader pose. Linn and Birch lose their distinct fit until summer returns. The active variation is a mesh swap. The Build, Shoulders, Torso, Bearing, Face and Cut keys in `identity.py` and the proportions in `Identity.h` belong to inactive experiments. Free swaps would require new fitting work on the existing rig.

[Grove](../Source/Genisis/Grove.cpp) uses Lakeside for fireside camps and the shoreline scene. Changing quality alone does not turn them into procedural settlers. On the procedural path one style from 0 to 7 drives skin by `style % 4`, hair by `(3 * style + style / 4) % 4` with integer division, and cloth by style. The outfit selects the garment. Low and Medium join skin and hair at a ring in SculptHead, High uses Portrait in Tailoring.h, and Ultra builds hair into the head in Sculpt.h with fitted limbs and clothing from Garments.h. A global style swap can change skin, hair, cut and shirt together. For example, styles 1 and 5 keep skin 1 but change hair 3 to 0 and cloth 1 to 5.

## Options and cost

| Choice | Fit and rendering | Save and maintenance |
| --- | --- | --- |
| **A. Keep fitted bodies and vary two colors** | In an isolated copy, mask skin and hair separately for per-person parameters in one material slot. Preserve painted shading, bun tie, brows and beard boundaries. Feed the two indices directly to procedural colors while keeping cut and cloth local. No new seams or components. Adds shader work and mask storage. Winter still collapses builds. | Four skin and four hair swatches need four bits together. Reserve a byte per person including a legacy marker. Keep existing style and outfit. Requires versioned reading and stable swatch meanings. |
| **B. Keep six presets** | Existing components, clips and fit. Siblings may look identical or share only their winter coat. No independent hair color on Lakeside. | Zero extra fields, migration or content. Weak cue for kinship. |
| **C. Modular cuts and garments** | A fitted Head attachment needs scalp coverage and checks at ears, beard and winter collar. A skinned garment needs matching rest transforms, weights, hidden surfaces, cuffs, hem and cord clearance. Two extra single-section parts per visible adult could add 60 section submissions per pass at 30 adults before batching. Procedural tiers need matching hairlines and garment joins. | In addition to A, budget one byte each for cut and garment design if each catalog stays below 256 entries. Keep season separate. Version part IDs, compatibility and retired-part fallbacks. Each build, season and stage multiplies fitting tests. |

These are payload and rendering estimates. Journal encoding, draw calls, memory and frame times require measurement. A color mask needs a new region signal on trial copies because the existing Paint channel already carries shading. Preserve dot eyes, broad separated locks and the beard outline. Treat cut, tunic dye, cord and seasonal clothing as personal choices independent of resemblance.

## Reproducible sibling check for A

Use a proposed portable fixture with world seed 5 and two explicitly recorded biological parents ordered by permanent ID. Parent 1 has (hair 0, skin 0), parent 2 has (hair 3, skin 2). The values are cosmetic swatches. Take the next two permanent [roster IDs](Roster.md). For each child initialize `x = 5 + 73471 * id`. Twice, first for hair then skin, set `x = (1664525 * x + 1013904223) mod 2^32`. Bit 31 selects the source for that channel, zero for parent 1 and one for parent 2. This illustrative draw leaves the simulation random streams untouched.

| Child ID | Source bits | Expected (hair, skin) |
| --- | --- | --- |
| 3 | 1, 0 | (3, 0) |
| 4 | 0, 0 | (0, 0) |

Both share parent 1's complexion. As a second check, change only parent 2's hair to 1. Only child 3 should change, to (1, 0). Give them identical clothes and cuts to check that the hair remains distinguishable. Repeat after changing first names, surnames, caregivers and homes before assignment and again after reload. Expect the same pairs. Swap coats and graphics tiers and compare swatches again. If lineage is missing, use a seed and permanent ID founder draw for the missing source. Never infer a parent from a surname, cohabitation or care.

The portable simulation would resolve the pair once, with Journal and Storage persisting it in a new format and Grove mapping it to the available presentation. Keep legacy camps on their recorded style via the reserved marker. Reject unknown codes and test checkpoint, offline replay and migration without consuming gameplay randomness. Never copy personality, memories, skills or beliefs from relatives. Give parent 1 rope knowledge and an opinion. Both siblings start with their own defaults. Teach only child 3 and let only that child hear and adopt the claim. Check child 4 retains its prior knowledge and views across reload. Changing caregivers can change future opportunities to learn.

## Boundary with #51

Leave stage, posture, fitted clothing, injury, pregnancy, birth and recovery under #51 and its simulation inputs. That work can proceed with the approved cast. The later modular trial would consume whichever clothed variant #51 selects. Reapply the same colors on every swap. No visible cue should reveal lineage or determine stage timing.

After the #51 art review, compare one isolated Blender 5.3.1 to UE 5.7 pilot against the protected baseline on the Mara rig with its matching cord. Match light, camera and clip time across summer and winter. Check front, side, rear and HUD-hidden follow views at idle, walk, turn, reach, folded arms and carry. Compare the [known Hesitate intersections](M1-Recovery.md) separately. Reject new gaps, sliding, clipping, color bleed or popping. Require an independent observer to spot the shared and differing traits across all tiers before expanding. Measure the same 30-person scene for frame time, memory and draw calls. No pilot, live gameplay or save change was part of this design review.
