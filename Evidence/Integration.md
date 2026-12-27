# Genisis 5.5 · Combined settlement

The integration starts at `1a239b7` and incorporates the complete histories at `5f25829` ([motion and selection](Expression-3.1.md)), `3ea90c6` ([construction](Construction-4.md)) and `ecd60dd` ([ecology](Ecology.md)). The merge commits are `fe99c12`, `5591677` and `8d8bbdf`. The latter begins the join. Use the finished main revision for play.

## What to watch

Choose **Offline rules**, seed **473** and eight settlers. The opening discussion holds the world clock. Follow a builder with **F**. During a delivery the **Pack** tab identifies the load. Click a stake or building to see materials, phase and condition. **Previous** and **Next** expose more fields in a short window. **Left Shift + click** reads the terrain under a building. The **Body** tab shows exposure and heat. **Space** pauses, **period** advances one step, **1**, **2** and **3** request 1×, 5× and 25×.

### Ground and shelter

An opening clearing is a scouting suggestion. A claim needs visible timber, an accessible building footprint, door, approach and pile. Rechecking the claim prevents two residents taking the same space. `Watershed::assessGround` owns the sampled terrain and the older generation-zero fallback. The survey considers slope, moisture, flood exposure, stability, drainage, geology and preparation. The saved risk remains the original risk.

In the wet basin on seed 731 the initial untreated ground is poor. A settler may plan a drained, compacted footing if the projected suitability reaches 34%. A grade over 12%, flood risk of at least 62%, stability at or below 10%, drainage at or below 20% or moisture of at least 95% prevents that improvement. Projected work costs extra time. Only finishing the drainage course reinforces the foundation. The ground and the weather stay unchanged. These thresholds apply only inside Genisis.

At the drainage course the renderer clears decorative scatter within 2.6 metres of the lot centre. A change of site or collapse restores the original plants. The construction atlas samples the instance slots before work, after flooring and after collapse. The story checks Luca’s occupied home on step 494. Both captures also record the available supply slots. Trees, harvest patches and supplies stay outside the clearing index.

The floor, walls and roof contribute at different stages. Occupancy starts after final inspection. A guest has a reciprocal bed assignment, with any first-use agreement honored. Below 25% condition the structure is evacuated. Its roof, enclosure, insulation, hearth and capacity all stop contributing. A completed repair restores them. Collapse retires the lot and releases claims. The campfire is an independent heat source.

`Storm::step` advances the weather clock, examines structures, regrows plants and calls one metabolism path per eligible resident. The ecology balance owns exposure and mass costs. Cutting a living stand charges species-specific effort once. Sleep, rest and collapse use distinct recovery paths. Construction pace changes the number of seconds worked. No second weather or labor charge is added by the renderer.

### Timber

| Course | First choice |
|---|---|
| Footings and joint checks | Oak |
| Floor | Birch |
| Frame and walls | Spruce |
| Roof binding | Willow |

The six receipts include loose and installed units. A new course picks its preferred loose board if available, otherwise the first loose board. Installed boards stay in place. Hardness, quality, tool ownership and fit affect work. Durability affects wear. The original delivery quantities and salvage floors still apply. The pile receives all loose boards and the recoverable prefix of installed boards. A dropped load retains its species and never regrows.

The pack records known species within the stick count. An upgrade reserves the bill once, returns it on cancellation or transfers it into a claimed dwelling when completed. Extra kit prefers oak for raised supports, spruce for huts, willow for screens and birch for other furnishings. Other spending uses willow, birch, spruce, oak, then unsorted stock. The first repair adds a brace. Subsequent repair materials replace worn lashings. Fuel, recipes and snares consume their materials.

### Animation and input

The simulation exposes a contact, outward direction, working height, course, implement and progress at the reserved entry. Grove derives a stance from the front face of the frame. The existing settler playback code owns the pose and final palm transform. Only an equipped worker at an upright uses the driving stroke. Low work and hand assembly reuse the existing tending and making clips. A receipt triggers placement. A dropped load cannot trigger that event. Any interruption invalidates the active work pose. The legacy shelter still uses its own post positions.

Scripted tours retain their requested viewport pixel through the input sample. The controlled second pointer move reproduced missed hover and clicks before the correction. This explains the demonstrated race in scripted input. It cannot establish the cause of every historical failure. Gameplay uses the player's pointer and the normal ray query.

The survey marker has a hollow center. Its four corner stakes and four cords are separate pick targets for one lot. A single rounded volume used to miss the corners and select the empty ground. The settlement tour checks 31 results on each tier, with a different orientation for each run. These include persistent selection while the cursor moves elsewhere, a completed house, soil under it, a depleted plant and following the fox. The separate Track tour follows a moving animal or settler.

At normal speed a carrier's final visible stride can finish after the simulation has already credited the wood. The upper body finishes the delivery over that stride. The pile owns the stock from receipt. Carried bundles and stacked boards are distinct visual representations. The contact fixture checks the right-hand attachment, tool-tip position against a wall post, two body scales, four plans and eight set-downs. This checks sampled points in the clip. It does not measure continuous physical collision or every finger.

While following Luca on 473, the first pickup passed behind a willow. The generic crown cleared space above the character and left low branches across the line of sight. A ray to the resident met timber first in 53 of the 90 sampled frames. With the actual pick volumes included in the follow test, the resident was first in all 90 frames of the rebuilt Editor run. The temporary sightline clearance changes only the rendered instance and picking. Timber stock and location stay in the simulation.

## Save compatibility

| Writer | Read policy |
|---|---|
| M3.2 and M3.1, schema 17 | Keep the generation, original stand positions, previous inventory and existing home progress. |
| M4, schema 18 | Preserve claims, orientation, progress, partial deliveries, risk, damage and mending. |
| M5, schema 18 | Preserve ecology density, yields and regrowth clocks, wildlife, weather and recorded species. A generation-one M5 save also uses this layout. |
| Combined, schema 19 | Store both sets of fields plus carried species, delivery order, kit and stick provenance. |

Both schema 18 readers start at the same body offset in separate temporary worlds. A complete parse, exact trailer and cross-reference checks must identify exactly one layout. Zero or two valid interpretations fail without replacing the live camp. The desktop envelope remains `CampFiles 1`. Its human-readable identity export names the nested schema. Existing older readers remain available. The fixture matrix covers versions 17, 18 and 19. Arbitrary earlier modifications and unknown future versions have no compatibility guarantee.

No species is inferred from nearby trees for earlier carried or installed timber. Earlier M5 drop records retain the value written by M5, which may have been its default. A historical home already underway without a modular project finishes by its original rules. Keep the original save directory backed up before resaving. A schema 19 save requires a compatible reader.

## Natural settlement observations

In the eight-person rules run on 473, 4,800 calls produced 4,577 world seconds, 48 delivered units and eight occupied homes. Each resident carried, delivered, worked at a valid anchor, slept under cover and resumed activity. There were 961 calls with multiple unfinished projects, 24 with discussion during development and 128 with a tactical encounter. The tape played back to the same snapshot with 1,486 decisions and zero model approvals.

The following 30-person runs each used 6,400 calls and compared 25 checkpoint and continuation pairs. A joint observation counts a resident carrying a load with a partner in one call. Two observations can be from the same haul. A cycle requires the same resident to complete the sequence described above.

| Seed | World seconds | Roofs at end | Delivered units | Joint observations | Complete cycles |
|---:|---:|---:|---:|---:|---:|
| 473 | 5,920 | 29 | 178 | 49 | 29 |
| 97 | 5,341 | 30 | 180 | 67 | 30 |
| 44 | 5,644 | 30 | 180 | 104 | 30 |
| 882 | 5,744 | 30 | 180 | 0 | 30 |
| 1907 | 6,003 | 28 | 176 | 0 | 28 |
| 731 | 5,518 | 2 | 12 | 0 | 2 |

The wet basin is a difficult start. Only two residents reserved sites on 731 by this checkpoint. The separate eight-person fixture recorded 111 resident calls working on drainage. No result here guarantees every seed will support a large settlement. The speed-key exercise checks key binding, actual rate choice, positive advancement and pause. Clock holds and sustained throughput need separate measurements.

## Reproduce

Use a checkout with the pinned Git history and an empty test save area. Reserve the shared machine for one heavyweight operation at a time. From the project root run the following separately in PowerShell.

```powershell
./Tools/Check.ps1
& 'C:/Program Files/Epic Games/UE_5.7/Engine/Build/BatchFiles/Build.bat' GenisisEditor Win64 Development "-Project=$pwd/Genisis.uproject" -WaitMutex -NoHotReloadFromIDE
./Tools/Integration/Gates.ps1 -Label Source
./Tools/Integration/Settlement.ps1 -Label Source -Tier 2
./Tools/Construction/Capture.ps1 -label Contacts -mode ConstructionContacts -n 8
./Tools/Construction/Capture.ps1 -label Story -mode ConstructionStory -n 8
./Tools/Construction/Capture.ps1 -label Natural -mode ConstructionTour -n 8
./Tools/Construction/Capture.ps1 -label Atlas -mode ConstructionAtlas -n 8
./Tools/Lakeside/Capture.ps1 -Mode Zoom -Tier 2 -CampZoom -Offscreen
```

`Check.ps1` compiles the original historical writers from pinned Git archives and generates 18 fixtures in `Intermediate/Legacy`. Each migrated state must reproduce every original field when written back in its source layout. The test also rejects corrupt, extra and truncated records and checks deterministic advancement. The storage gate tests both raw and desktop-wrapped fixtures in `Saved/Worlds/StorageTest`. The tests never open a player's original world.

`Intermediate/Lifecycle.exe` observes an ordinary eight-person camp. Its optional arguments are the seed, population and call count. For a crowd run use `./Intermediate/Lifecycle.exe 473 30 6400`. The CSV under `Intermediate` contains events and state transitions. Calls include discussion and encounter holds. `ConstructionTour` follows a normal offline game at a scripted review cadence. `ConstructionAtlas`, `ConstructionContacts`, the target tours and the stock, exposure and interruption fixtures control conditions deliberately.

`ConstructionStory` follows resident eight on 473 in eleven cuts. Only the camera and cadence are scripted. The two single-log trips play at 1×. The rest samples activity at 5× and 10× and cuts between events. The story round-trips the snapshot during the second trip, then shows the wall, interruption, rain, roof, sleep and return to daily activity. The final wide shot reaches call 1,200. Use `-Reel` for all 1,992 frames at 30 fps. This is a deterministic presentation sequence. Use timed play for simulation throughput.

From a clean source revision with a current Editor build, run `./Tools/Package.ps1`. The default archive is `Saved/Package`. Use `-Archive CombinedRun2` to keep a previous build. For a Shipping build use `-Configuration Shipping`. Each archive contains `Build.json` with the commit, tree and SHA-256 digests of the launchers and content containers. The build checks source cleanliness before and after the cook.

The unused Android file server is disabled at the project level. UE 5.7 generated a token in the tracked engine config during a Windows cook even with the server and network settings off. The check rejects a generated token before it can enter a verified archive. Keep any credentials out of Git.

For a fresh packaged Development build set `$game="$pwd/Saved/Package/Windows/Genisis/Binaries/Win64/Genisis.exe"`. Pass `-Game $game` to Gates, Settlement, Lakeside and Ecology, or `-exe $game` to Construction. The interactive input tours need a desktop session. Run Low first so later replay tests can compare bytes against it.

```powershell
foreach($tier in 0..3){
    ./Tools/Ecology/Capture.ps1 -Mode Replay -Tier $tier -Label Combined -Game $game
    ./Tools/Integration/Settlement.ps1 -Tier $tier -Label Combined -Game $game
    ./Tools/Lakeside/Capture.ps1 -Mode Targets -Tier $tier -Label "Combined$tier" -DisturbPointer -Game $game
    ./Tools/Lakeside/Capture.ps1 -Mode Track -Tier $tier -Label "Combined$tier" -DisturbPointer -Game $game
}
```
