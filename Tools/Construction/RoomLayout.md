# Room dimensions and clearance · #220

The [owner decision](../../docs/decisions.md#2027-01-01--room-dimensions-on-new-claims)
applies to **new builds only**, subject to clearance and site checks. It
keeps both main sleeping places and the existing price. Stored buildings
and ongoing projects retain their original dimensions.

## Footprints and prices

Only the first two rows are approved. The larger rooms remain alternatives for [#221](https://github.com/DanielssonThomas/Genisis/issues/221).

| Option | Clear floor, frontage × depth | Trial outside walls¹ | Delivered timber | Base work units | What the household gets |
| --- | --- | --- | ---: | ---: | --- |
| New main room | 4 × 3 m | 4.5 × 3.5 m | 6 | 180 | Two separate sleeping spaces and a central aisle. Keep the guest place even with only one resident. |
| Separate sleeping bay | 2.4 × 2.4 m | 2.9 × 2.9 m | +6 | +180 | One guest space with its own approach. Keep the main room intact. |
| Small family | 4 × 5 m | 4.5 × 5.5 m | 12 total | 360 total | Add 2 m of depth on a clear side for a third sleeping space and shared work area. |
| Extended household | 5 × 6 m | 5.5 × 6.5 m | 18 total | 540 total | Add a fourth sleeping space and a wider middle for care and passing. |

¹ Allow 25 cm per side for posts and walls. Verify the actual structure, roof overhang, drainage, platform, woodpile, approach and rescue route separately. The outside rectangle alone cannot reserve a lot. The extra spaces in the last two rows belong in controlled fixtures until separately approved.

**Why these prices.** Preserve the opening six-timber haul and the existing sleeping-bay price. Charge another six timber and 180 base work units for each enlargement, including the roof and wall work. A household with a 4 × 3 m room could pay the same for a separate guest bay or a deeper shared room. The bay needs free land beside the house. The shared room needs an uninterrupted building site and somewhere safe for current sleepers during work. The prices are game balance proposals. A larger first shell at the old price buys more floor space per timber. It also needs more clear land and could delay the first roof on crowded or wet maps. Compare time to shelter, failed claims and hauling trips before adopting it.

The last two totals assume the household starts with the proposed main room and has no separate bay. Never absorb a paid bay, subtract it from a bill or award its bed again. Defer combined or irregular sites for review. Keeping the existing layout carries no new charge. No automatic retrofit, forced move or new rent.

### What the bill includes

- Each current build delivers six structural timbers through eight stages. The main Bough and Byre have no additional kit. A Lodge also costs **3 sticks and 2 fibre**. A Stilt costs **4 sticks, 4 stone and 2 fibre**. Keep those extras once per main shell. The existing Lodge bay requires an installed roll and skips a second kit. Stilt bays appear in the survey, but the live extension choice is Lodge only.
- **Worked example.** A new Lodge with a hearth, rack and roll would use 6 delivered timber, 6 sticks, 2 stone and 4 fibre. A later guest bay brings that to 12 delivered timber with the same extras. A woven flap adds 1 fibre and 12 seconds. A pivot door instead adds 2 sticks and 1 fibre and takes 20 seconds, or 16 with a bronze axe. Leaving the entrance open costs nothing. Keep [the existing door decision](https://github.com/DanielssonThomas/Genisis/issues/222#issuecomment-8191869903).
- Work measures progress. Each 180-unit sequence carries a design factor of 0.76 for Bough, 1 for Byre, 1.16 for Lodge and 1.30 for Stilt. For example, the Lodge's nominal effort is 208.8 per sequence. Elapsed seconds depend on aptitude, ground preparation, tools and interruptions. Hauling, repairs and fitting jobs are separate. A drawn bench, basket or shelf reserves space only. No new item, recipe or storage capacity is included.

### Conditions before any rollout

1. Test new sites in every orientation. Recompute the entrance, work and staging positions from the actual walls. Check the existing 5 m bay offset against the complete pair of buildings. Keep clear of neighbours, resources, drops, paths and flood hazards. Preserve the existing site and every unit of stock if placement fails.
2. Keep old and partly built homes on their saved geometry and prices. Preserve household identities, guest assignments, consent, alteration rights and evacuation. Recheck all of these and the full material bill before committing work. A failed proposal leaves the current layout in service.
3. Reuse the current construction sequence for each paid step. Existing records cap each build at six timber and 180 progress. Larger totals would need separate, versioned progress with explicit interruption, salvage, replay and migration tests. Never raise the existing caps in place.
4. Verify the proposed rooms in a new build with occupied beds, passing, carried loads, care, hearth access, storage, door travel and evacuation. Compare cutaway and follow views across all four tiers, replay and legacy reload. Keep the 30-resident limit. Performance, site availability and actual elapsed costs for these new rooms remain unmeasured.

Current rules are in [the construction sequence](../../Source/Genisis/Construction/Blueprints.h), [site checks](../../Source/Genisis/Construction/Sites.inl), [material ledger](../../Source/Genisis/Construction/Inventory.inl), [work progression](../../Source/Genisis/Construction/Work.inl), [furnishing bills](../../Config/Shelters.txt) and [save validation](../../Source/Genisis/Journal.inl).

## Measured baseline before the change

At `865d596`, repeat the [#217 survey](Dwelling.md) with a fresh label
(`Rooms220Base` here). Read each room in `rooms.json` alongside its
`anchors.csv`, `poses.csv`, closed `shell.csv` and cutaway `inside.csv`.
Seed 731 uses Finn in the main and Mara in the bay. Values below are cm.
The paired width sums simultaneous lateral spans. The turn diameter is the
largest sampled XY box diagonal about its centre. Both are estimates.

| Room and quarter turn | Shell opening W × H | Furnished approach W × H | Turn | Pair | Strict crossings |
| --- | ---: | ---: | ---: | ---: | ---: |
| Bough 0 | 230.0 × 164.3 | 44 × 164.3 | 186.1 | 167.8 | 1 |
| Byre (Croft) 1 | 80 × 146.1 | 44 × 146.1 | 214.7 | 173.4 | 14 |
| Lodge 2 | 80 × 146.1 | 44 × 146.1 | 214.9 | 224.0 | 34 |
| Lodge bay 2 | 80 × 146.1 | 0 × 8 | 221.0 | 256.6 | 21 |
| Stilt 3 | 80 × 146.1 | 44 × 146.1 | 214.7 | 269.3 | 17 |
| Stilt bay 3 | 80 × 146.1 | 0 × 8 | 221.0 | 256.6 | 1 |

Widths use the #217 symmetric window X = −180…−76. Heights reference
the nominal deck. Add 7 for the distance from the highest board surface.
Both bay thresholds alone measure 80 × 146.1 through X = −96. The centred
bed starts at −94, so the longer approach hits its underside. The two
main boards leave 44 between them. Strict witnesses include bedding and
assembled parts hidden in cutaway. They sample six frames.

Open [Workshop.blend](../../Art/Architecture/Workshop.blend) read-only in
Blender 5.3.1. Isolate Boards and each family's Frame, Wall and Roof at
their shared origin. Inspect vertex coordinates in Edit Mode. The scene
uses 0.01 m units and identity mesh object transforms.

- Boards span X −112.878…112, Y ±143.1, Z 16…26. The submitted UE
  bounds match to 0.001 after the deck offset. All six give 5.185 m²
  projected board samples on the 5 cm grid, including covered edges.
  Gable walls near X ±100 and Y ±126, posts and trim reduce usable area.
  Even the survey stakes span only 234 deep × 300 wide.
- Blender X points inward. The imported Y sign reverses. For example
  LodgeWall vertices 2520–2555 span Y −65.216…−40 and Z 130…134.3.
  UE `limits["LodgeWall.78"]` spans Y 40…65.216 and Z 97…101.3.
  For UE room XY use `Project::local(center, -X/100, Y/100)` in metres.
  [Blueprints.h](../../Source/Genisis/Construction/Blueprints.h) owns
  orientation, site, bay centre (±500 laterally) and entry (−244, 0).
- [Architecture.inl](../../Source/Genisis/Construction/Architecture.inl)
  raises the Stilt upper kit 46. Board tops are 26 above room ground
  or 72 on stilts. [Room.h](../../Source/Genisis/Interiors/Room.h)
  sets the nominal deck at 33 or 79. The Workshop Bed mesh is a
  construction layer. [Floor.inl](../../Source/Genisis/Interiors/Floor.inl)
  draws the sleeper boards at X −94…40, Y ±61 (main centres) or 0
  (bay), each 78 wide, top 20 above nominal deck.
  [Grove](../../Source/Genisis/Grove.cpp) presents sleep at X −30
  on the assigned board while navigation stays near the entrance.
  In all six, the selected root matches across frames 150, 165, 179
  and 186 with stable pause/reload bounds. Compare follow, paused
  cutaway and reload views against these coordinates. A hidden wall
  cannot establish clearance.

## Compare usable rectangles

Read maxima across rooms in `stage_sizes_cm`. Approach reaches 92.8 wide,
189.4 high and 121.8 turn. The carrier's body reaches 113.5 wide and 133.6 turn during delivery.
The carried timber needs a separate sweep.
The axe sample reaches 191.3 high. Sleep reaches 190.8 long and 94.4 wide.
At 165 the Lodge sleeper alone spans 190.4 × 90.7 on a 134 × 78 board.
Use **200 × 100** per sleeper, including the child place along the side until child
poses are measured. Keep **120 clear × 210 high** through the entrance
and overhead along the walking route. Reserve a centred 120 × 120 landing
on each side, with any outward leaf sweep clear of goods and occupants.
Plan for one person through the opening at a time. No leaf mechanism is assumed.

These are paper tests. Measure frontage W along UE Y and depth D inward
from the front inner face. Exclude walls, posts, eaves and stairs. Reserve
the front 70 for a left 70 × 70 hearth (measured ring about 66 × 67)
and right 90 × 45 shared sitting and tool bench. Use a 40 × 30 shelf and
40 × 40 basket. Bench, shelf and basket dimensions are allowances.
Allow 120 between front fittings. The central rectangles below
assume a fully open entrance. Their shorter side gives the available
turn diameter.

| Clear W × D (m) | Arrangement | Central passage W × D (cm) | Turn (cm) | Assessment |
| --- | --- | ---: | ---: | --- |
| 2 × 2 primitive | One transverse rear bed, 40 side strip | 160 × 30 nominal | 30 | Reject. Only 40 each side of the door. Hearth overlaps it by 30 and bench by 50. The bed cuts 20 into the landing. |
| 3 × 3 single | One transverse rear bed, basket and rear shelf along one side | 260 × 130 | 130 | One approach turn fits. Loaded turn falls short by 3.6. Reject as a two-place starter. |
| 4 × 3 couple | Two longitudinal beds against sides in rear 200, 30-deep shelf between at rear, basket beside bench in front right 140 | 200 × 200 | 200 | Retain for two places. Approach and delivery turns fit. Largest transition and widest pair exceed it. |
| 4 × 5 small family | Two transverse rear beds, one longitudinal side bed, opposite 40 strip for shelf and basket | 260 × 330 | 260 | Retain for study. Clears sampled single turns. Widest pair exceeds passage by 9.3. |
| 5 × 6 extended | Two transverse rear beds plus one on each side. Remaining rear 100 takes shelf and basket | 300 × 430 | 300 | Retain for study. Clears the sampled pair estimate inside. Wider sites still need independent checks. |
| 2.4 × 2.4 Lodge bay | Single transverse rear bed, shared services in main | 240 × 140 | 140 | Retain for sleeping only. Fits approach and delivery turns, below 221 transition. |
| 2.4 × 2.4 Stilt bay | Same bed on raised floor | 240 × 140 | 140 | Same turning limit. Require a clear raised landing and separate stair check. |

## Site constraints

[Occupancy](../../Source/Genisis/Construction/Integrity.inl) derives two
main places from [Shelters.txt](../../Config/Shelters.txt) even with just
one resident. Only Lodge and Stilt have the surveyed single guest bay.
Its entrance is separate. [Fitting services](../../Source/Genisis/Furnishings/Services.inl)
stay at the host, about 500 away laterally. The bay has no duplicate
hearth, rack or stock. Larger household rows imply no new entitlement.

The submitted main rack spans X 137…173, Y ±96.8. A centred 300-deep
room already overlaps that rack. Keep the separate exterior pile at
(−285, 165) in the site check. At 500 depth the old entry lies inside.
Even at 300, only 94 separate it from the proposed inner front face.
Check the full approach, neighbours, water, resources, bay and new outer
envelope before any placement. Keep existing sites, stock and occupants
intact wherever those checks fail. Moving stock between owners and
adding capacity require separate decisions.

## New-build anchors

The [portable layout](../../Source/Genisis/Interiors/Layout.h) gives both
the site check and the cutaway the following positions in centimetres.
Measure from the centre of the board surface, with X inward and Y across
the entrance. A stop is the centre of a 100 × 100 cm standing space.
The path starts at the centre of the inside landing, follows the aisle,
then turns sideways. These are individual approaches. The bench has two
places and one shared approach. The shelf and basket are reservations
for #225. Goods remain on the existing ledger and the rack stays outside.

| Destination | Centre (X, Y) | Approach stop (X, Y) |
| --- | --- | --- |
| Owner bed | 50, −150 | 40, −50 |
| Guest bed | 50, 150 | 40, 50 |
| Sleeping bay bed | 70, 0 | −40, 0 |
| Hearth | −110, −100 | −100, −10 |
| Bench | −120, 108 | −85, 10 |
| Work position | −85, 0 | −85, 0 |
| Basket | −75, 127 | −3, 50 |
| Shelf | 135, 0 | 70, 0 |
| Outdoor rack | 205, 0 | 280, 0 |

The front approach spans 120 cm between the jambs. Keep 120 cm clear
inside and outside the wall, plus 26 cm of tread on the ground or 104 cm
on stilts. The main and bay require separate landing checks. A later
upgrade to stilts must still leave the extra treads clear. If a basket
blocks the work after it starts, cancel and return the reserved materials.

### Constrained lots

The [construction fixture](../ConstructionTest.cpp) starts four residents
on the same terrain with an existing Lodge or a fresh survey. Coordinates
are simulation metres. The builder keeps the original doorway and pile.

| Forest seed | Main site | Bay outcome |
| --- | --- | --- |
| 166, original Lodge | −5.580, 9.303 | The existing site stays fixed. A new bay on side −1 finished at second 1,158 with 6 delivered timber and 3 dropped. |
| 166, new Lodge | −6.598, 5.732 | Neither side was visible from the entrance at commitment. The extension was declined. The snapshot before and after the attempt matched. |
| 47, new Lodge | −1.954, −4.175 | A new bay on side −1 finished at second 1,062 with 6 delivered timber and 2 dropped. |

On seed 166 a tin deposit at (−7, 9) lies inside the proposed new main
footprint at the historical site. Keep the existing Lodge there. Do not
replace its walls or move the deposit to fit an enlargement.

Both completed bays reached 180 work and three places in all. Each test
reloads while carrying timber and reconciles every drop. The starting
Lodge is furnished in the fixture. The times measure the offline bay
run from the handoff at second 314. They do not measure first-roof time.
Do not treat the second row as permission to move the first household
or to clear a neighbouring lot. A forced move would require a separate
owner decision.

### Approved wet-ground foundation

**Price for a main room on marginal ground** — 6 timber and **198 base work
units** plus the existing kit. The extra 18 units buy a second pass of
drainage and compaction before footings. This doubles the effort in
the current 18-unit preparation stage. The ordinary main room and
sleeping bay each stay at 6 timber and 180 base work units. No new
resource, skill, bed, privilege or weather protection is included.

Builders prefer ordinary foundations. If only a marginal plot fits,
they sample the same visible area more densely before committing the
extra labour. A resident looking to leave a host starts with twice
the usual samples and keeps their bed until a destination passes.

The [wet basin test](../Integration/Marsh.cpp) starts eight residents
on forest seed 731. A 10 cm grid in the square extending 36 m either
side of the origin found 1,310 position and orientation combinations
where the centre and four outside corners could support a prepared
main room. Every centre fell within 2.75 m of stand 73 at (28.99, 0.75).
Keep the stand. On the old parcel at (26.971, 4.130), the centre
scored 0.341. Three corners of a new room there scored 0.330, 0.331
and 0.294 against the 0.34 requirement.

The approved rule keeps the centre at 0.34 or above and requires
the existing preparation step. For marginal corners only, allow up to
0.05 of improvement through the extra work. Require the current
preparation limits at each marginal corner, including slope ≤ 0.12,
flood < 0.62, stability > 0.10, drainage > 0.20 and moisture < 0.95.
Reject any corner below 0.29 even with preparation. Keep every other
clearance check. Existing homes, ongoing builds and bays are excluded.
These scores are game balance assumptions.

In the grid study, 818 combinations cleared the ground, stock, approach
and trail screens with this allowance. Adjacent samples overlap. These
are potential placements, not a count of buildable homes.

An isolated comparison at `da7fb35` ran the same eight-person opening
for 6,400 offline steps. The trial modelled the extra work by halving
progress during preparation on the affected plot. It left the live
simulation and the wet basin test unchanged.

| Placement rules | First roof at simulation second | Peak roofs | Active drainage ticks across camp | Survivors |
| --- | ---: | ---: | ---: | ---: |
| Historical rooms | 1,295 | 2 | 108 | 1 of 8 |
| Approved rooms with strict checks | None | 0 | 0 | 0 of 8 |
| Proposed second pass | 1,735 | 1 | 132 | 0 of 8 |

Every recorded death was from starvation. The additional work allowed
construction on this seed and did not improve survival. One run cannot
establish the effect on other settlements. The approved second pass doubles the work per unit of drainage progress.
The same 180-point construction scale and saved fraction record the
extra labour without changing timber delivery or salvage. Food access
in this basin remains an independent concern.

## Reproduce the room checks

Use the [single machine lock](Dwelling.md) from a fresh worktree. Run
`Tools/Check.ps1` for the portable site, replay and migration fixtures.
Use a unique label on each attempt. The original survey remains available
without `-Spacious`.

    ./Tools/Construction/Exclusive.ps1 Rooms220 {
        & "$engine/Binaries/ThirdParty/Python3/3.13/Win64/python.exe" -B Tools/Construction/DwellingTest.py
        if($LASTEXITCODE){throw 'Survey calibration failed'}
        ./Tools/Construction/Rooms.ps1
        Build-Editor
        foreach($tier in 0..3){
            ./Tools/Construction/Dwelling.ps1 -Spacious -CheckedSites -Fidelity $tier -Label "Rooms220Tier$tier"
        }
        ./Tools/Construction/Dwelling.ps1 -Spacious -Label Rooms220Obstructed
        ./Tools/Construction/Dwelling.ps1 -Label Rooms220Legacy
    }

The checked survey uses four fixed test plots on seed 47. In orientation
order they are (−2, 4), (1, −4), (2, −4) and (2, −4) in separate worlds.
The run stops if the main footprint, a required bay or either approach
fails its site check. Each `timber.csv` records the projected bounds of
nearby world stock from the submitted meshes. No piece may overlap a
foundation, landing or tread, including below a raised deck. These are
furnished test scenes, separate from the offline construction runs.

The fixed seed 731 survey deliberately bypasses placement. Its Lodge bay
at (−5, −4) must show timber intrusion. This is a negative control for
stock detection. Keep its original coordinates and the legacy comparison.

[RoomCheck.py](RoomCheck.py) compares submitted decks and both sides of
the entrance with the clearances above, matches visible boards to portable
anchors and checks the selected sleeper after reload. Each new survey
also records the aisle and turn for every approach in `routes.csv`.
The check clips submitted triangles against those volumes with the
optional fittings installed. The woven mat is a walkable surface.
Inspect the captured
follow and cutaway views alongside the [survey](Dwelling.md) surface
witnesses. The portable approach uses a 100 cm square body at service
stops. It cannot certify moving loads, two-person turns or evacuation.
Keep the original adverse controls for the occupied trials in #224.

### Observations from the admitted plots

`Rooms220E` used the integrated code at `da7fb35`. The six seed 47
scenes on each of tiers 0–3 passed the entrance and fitting sweeps.
All 24 matched the selected sleeper's assigned room, board position and
paused body bounds across restore. The furnished approach measured
120 × 213.1 cm or more. No nearby stock overlapped the reserved floor or
steps. The same check found ten overlapping pieces in the fixed Lodge
bay and three in the fixed Stilt bay on seed 731. This counts pieces,
not separate piles. All 24 checked scenes showed the walkers exchange
sides. Both seed 731 controls failed to show that exchange at the
Bough and Lodge main entrances.

| Survey | Entry, frame 84 | Sleep, 165 | Exit, 208 | Passing, 251 | Carry, 309 | Staged axe, 337 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Original rooms, seed 731, tier 3 | 22 | 28 | 0 | 0 | 0 | 38 |
| New kit on fixed plots, seed 731, tier 3 | 0 | 7 | 0 | 0 | 0 | 50 |
| Checked plots, seed 47, each of tiers 0 and 1 | 0 | 8 | 0 | 0 | 0 | 52 |
| Checked plots, seed 47, each of tiers 2 and 3 | 0 | 8 | 0 | 0 | 0 | 51 |

These are strict surface witnesses across six rooms at each sampled
frame. The sleeping contacts include pillows and bed boards. The axe
trial places a guest at a fixed offset with no assigned construction
project. It still intersects walls, fittings and another resident.
These observations leave continuous movement and tool clearance open
for [#224](https://github.com/DanielssonThomas/Genisis/issues/224).
