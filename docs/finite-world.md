# Finite exploration and residency (#101, #109)

## Owner decision

New settlements use **4,096 m per side** with an impassable ocean perimeter. The square runs from −2,048 m inclusive to +2,048 m exclusive on both axes. Coordinates never wrap. The owner selected the larger of the two options below for separation between settlements. Existing camps retain their saved generator and travel bounds.

Generation 4 samples the seeded landscape directly in world metres. The two springs at x = −896 m feed a tributary and main channel. At x = 1,024 m their centrelines coincide. Both lose 0.54 cm per metre east to the ocean at x = 1,792 m. Elevations, fords, shore, moisture, climate and ground surveys share the sampler. Humid forest lies southwest, warm dry ground to the south and tundra to the north. The familiar spring, lake, gathering sites and individual discoveries keep their camp rules. Stock placement and later maritime travel are separate work.

The simulation reuses 64 m resource keys on both axes from −32 through 31. Surveys are disposable values. A query neither requires neighbours in memory nor advances time. Reload reconstructs views from the seed and authoritative journal, including depleted quantities and private knowledge. An 8 m chart aligns eight cells to each chunk, with 32 KiB of discovery bits. [Save format](saves.md#camp-compatibility) describes the version tag. The renderer bakes a coarse overview with extra samples for riverbanks and camp. The overview, relief texture and discovery mask have finite, map-wide costs. There is no resident array of resource surveys or generated simulation heights.

**Repeatable checks.** ResourceRegionsTest covers seeds 44, 473 and 731. It walks the generated water profiles at 1 m intervals, checks 360 coast rays at 8 m intervals, rebuilds a 64-chunk strip in reverse and reloads a distant survey. In the offline editor combine `-ResourceCheck -FiniteCheck -Receipt` in a fresh profile to walk a scout through x = 1,024 m, save and restore, compare twenty continued ticks, then pick the revealed site beside the seam. The gate requires zero provider calls.

## Original comparison

Design proposal for #96. Start with **1,024 m per side** for new worlds. It keeps the current 16 by 16 resource grid and gives every edge chunk its full width. The extra 12 m per edge buys little new travel. Use this size to test uninterrupted journeys and persistent consequences before increasing distances. A 4,096 m side gives settlements more separation at four times the straight crossing distance. It also exposes much more empty land if site placement stays near camp.

## Local observations

At f7bb4f6 a temporary portable probe used MSVC x64 19.44.35217, C++20, /O2 /fp:precise, Storm(97,false,8,Forest,false,3) after settle(), offline. Varying x with y zero gave these results from Watershed::withinMap, Wildlife.inl chartCell and ResourceRegions.inl resourceCell.

| x (m) | Inside | Chart column | Resource column |
|---|---|---:|---:|
| -1500 | no | 0 | -24 |
| -501 | no | 0 | -8 |
| -500 | yes | 0 | -8 |
| -0.1 | yes | 49 | -1 |
| 0 | yes | 50 | 0 |
| 499 | yes | 99 | 7 |
| 500 | yes | 99 | 7 |
| 501 | no | 99 | 7 |
| 1500 | no | 99 | 23 |

The closed 1,000 m square clips the outer 64 m chunks to 52 m along each affected axis. The 100 by 100 exploration mask uses 10 m cells and occupies 1,256 bytes in memory. An invalid query can alias explored ground even when the resource column also looks valid.

The opening had 90 trees and a 43,548 byte snapshot. Six row-major sweeps of both axes from -8 through 7 retained all 256 actor-free resourceChunk results in a pre-reserved vector. The first took 24.093 ms and the following five took 23.639–24.514 ms each. Each sweep held 41,736 bytes counting 160 bytes per result plus allocated integer capacity of the four member vectors. The snapshot matched after all sweeps. This measures a synchronous survey including result construction. Each query scans stocks including the tree list, so locality alone cannot bound work as stocks grow.

## Candidate estimates

Keep #74 floor division by 64 m and continuous movement. Use 8 m chart cells aligned eight per chunk, independent of terrain and the 19 m exploration radius. Count square rings by maximum absolute chunk offset around one focus, clipped at edges.

| Side (m) | Chunk axis | Total chunks | Chart cells | Detailed / total resident chunks | Estimated resident survey bytes | World fog bytes |
|---:|---|---:|---:|---:|---:|---:|
| 1,024 | -8 to 7 | 256 | 128 × 128 = 16,384 | 9 / 25 | 4,076 | 2,048 |
| 4,096 | -32 to 31 | 4,096 | 512 × 512 = 262,144 | 25 / 49 | 7,989 | 32,768 |

The smaller layout uses radius one for detail and radius two for prefetch. The larger tries radius two and three to allow earlier route preparation. Compare both at identical radii too, since speed and load latency determine the needed margin. Estimated survey bytes multiply 41,736 / 256 by resident count, rounded up. Fog assumes one packed bit per cell. For an illustrative 32 byte binary change record per dirty chunk, touching every chunk once adds 8,192 or 131,072 bytes before indexing and additional changes. Actual Journal encoding, busy camp densities, allocator overhead, overlapping or disjoint active camps, actor memory and assets require measurement. These figures establish no capacity limit.

## Proposed rules and checks before adoption

- **Traversal.** Storm validates finite coordinates in [-half, half) on both axes before lookup. Reject outward goals and invalid placements without spending stock or revealing ground. Keep the last valid position on an attempted exit. Test both axes at each bound and just either side, all corners, negative seams and a loaded return across zero. Compare route seconds, delivered cargo and fog against a fully resident run. Watershed and GroundAssessment supply terrain. Grove draws the chart from simulation dimensions and StormView reads surveyed knowledge.
- **Eviction.** Reuse #74 keys and discard derived surveys outside the union of active rings. Invalidate affected views when stocks or occupants change. Keep seed, terrain version and layout plus stable IDs and ordered changes in Journal through Storage. Retain depleted sites, claims, jobs, moving residents and individual discoveries independently of cache lifetime. Mine the final unit, leave, evict, reload offline and return. Check conserved inventory, zero remaining ore, hidden remote quantities and no discovery by a stranger.
- **Distant events.** Keep due work in the portable simulation independently of focus. Order equal-time events by stable identity and sequence. Advance a distant herd crossing a seam and a timed regrowth while away. Save just before the deadline, replay offline with reversed visit order and compare IDs, stocks, memories and pending events to continuous advancement. Each consequence must occur once with no camera-triggered provider request.
- **Migration.** Preserve schema 59 and earlier supported worlds on their original bounds, terrain version, chart centres and inclusive endpoints. Introduce a versioned layout for new saves. Load old edge discoveries at ±500 m and exhausted seams, resave and compare restored positions, fog, privacy and subsequent replay. Reject unknown layouts and duplicate changes atomically.
- **Scale trial.** Repeat the same seeded walk and separated camps in fresh builds. Record frame time (ms), VRAM and peak RSS (MiB), simulation seconds per wall second, provider calls per simulated hour and oldest queue age (s), save bytes and reload ms. Those limits and candidate timings remain unknown.

The recorded decision above resolves the scale and edge choices. Resident ring sizes and performance limits remain estimates.

## Coastal discovery and passage (#111)

Generation 4 supplies ground and water geometry (#109). `Watershed::reachable` checks travel on foot. Its fords and 24 m coastal biome cannot establish navigable depth or safe landings. The following examples propose future simulation rules. All depths and clearances are illustrative.

Connect adjacent water reaches only across a continuous wet passage wide enough for the load. Check minimum seasonal depth against loaded draft plus clearance in each direction at expected passage time. Launch and land only where a reachable, firm bank with a manageable slope meets sheltered water of adequate depth and has a usable path inland.

- **River mouth.** Walk to a sheltered bank below the confluence at x = 1,024 m. Launch beside the main channel and follow its bends east to x = 1,792 m. A 0.6 m minimum depth clears a 0.5 m requirement. If low water leaves 0.4 m at the mouth, close that crossing even if the upstream launch remains open.
- **Isolated lake.** Assume the camp lake has a clear interior and two gentle beaches. Launch from one and land at the other. Without a wet outlet the river stays unreachable by water, even across a narrow strip of land. Ice could close both beaches until thaw.
- **Open sea.** Leave a protected cove for connected deep water and follow the coast to another sheltered beach. An exposed cliff permits passage offshore but blocks landing. Keep the entire trip inside the finite map. Open water provides no launch point on its own.

Extend #75's known routes with foot approaches, transfers and water legs. Compare delivered yield per total trip time including detours, waits, carrying limits, repeated trips and the loaded return. Reject a return through a closing mouth unless a known safe wait or alternate route works. Recheck conditions before entry without erasing discoveries.

A scout walking to an unknown headland records only the visible shore in personal memory. Inspecting the beach adds a dated access observation. The unseen inlet beyond the bend stays unknown. A second settler must explore or receive a specific report before using that information. Check offline reload mid-trip for identical cargo, arrival time and private observations, with no route discovery from camera movement or provider calls per step.

**Decide before boats.** Choose sampling resolution and connectivity at shallows, seasonal water and ice schedules, load and clearance limits, current and exposure thresholds, bank slope and transfer costs, observation range and report expiry, and how to shelter or turn back during a closure. Define what Journal must preserve for replay before changing saves.
