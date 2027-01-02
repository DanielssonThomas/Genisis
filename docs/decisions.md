# Genisis decisions

When a PR changes a lasting rule, interface or limit, the affected feature maintainer updates the guide and adds a dated entry here with the revision, decision, reason, evidence and impact. Before merge, the reviewer follows the links and checks the guidance against the change. Track progress on issues and PRs. A texture touch-up needs no entry.

## 2027-01-02 · Residents operate their fitted entrance

For [#223](https://github.com/DanielssonThomas/Genisis/issues/223) the owner approved six simulated seconds on a clear passage. A resident spends two seconds opening the fitting, two crossing the sill and two closing it. Recovery starts once inside. An unfitted opening keeps its original timing. An alarm or unsafe room uses the existing evacuation path immediately.

The owner approved an 80 × 120 cm side landing for a paid pivot door on a new lodge. The pose check found the operator’s feet 52 cm beyond the existing edge. The deck runs 80 cm outward and 120 cm across the latch side. Its clearance is checked before work and at each fitting step, with the original stock refund on interruption. The fitting records the deck so walking past it cannot move the operator. Earlier doors and narrow legacy rooms use a cord from beyond the swing. The flap needs only the original landing.

The owner approved keeping both household histories under schema 79 playback and adding independent, unscripted histories under current rules. In seeds 2864 and 3879 the first resident affected by the new recovery timing belongs to neither original pair. Changes to ordinary decisions then affect who meets. After 3,165 and 4,180 seconds respectively, both camps still had eight residents and neither had formed a household. [The offline checks](validation.md#other-offline-checks) retain each previous deadline, exercise the same openings with live doors, and verify natural formation through shared residence in two further openings.

The [portable passage](../Source/Genisis/Furnishings/Passage.inl) follows the existing bed assignment. One resident handles the fitting while another yields outside its travel. The [door checks](../Tools/DoorwayTest.cpp) exercise both sides and both materials through obstruction, interruption, save and replay. [Schema 80](saves.md#camp-compatibility) preserves the operator and the side reached. When the sweep is obstructed the operator holds position. Existing repairs determine when normal service can resume after evacuation.

## 2027-01-02 · Household consent before extending a home

For [#221](https://github.com/DanielssonThomas/Genisis/issues/221), schema 79 uses the [bay survey](../Source/Genisis/Construction/Sites.inl) at reservation. When a household plans for a partner or child, the survey checks that person's need for a bed. A partner who declines to share cannot trigger the same work through the general construction menu. The existing six-log delivery, 180 work units, site rights and bed assignments still apply.

The [household tests](../Tools/HouseholdTest.cpp) exercise refusal, controlled family growth and interrupted work. The [Village check](../Source/Genisis/VillageFiles.h) repeats the request with a refreshed menu and compares construction across a disk reload. Older recordings retain the original decision rules during playback.

## 2027-01-01 · Room dimensions on new claims

For [#220](https://github.com/DanielssonThomas/Genisis/issues/220) the owner approved a clear 4 × 3 m two-place main room and a clear 2.4 × 2.4 m sleeping bay on sites that can accommodate them. The [comparison](../Tools/Construction/RoomLayout.md) records why the smaller plans fail and why some sites must be declined. Each project keeps the existing six timber, 180 work units and kit rules. Larger family layouts remain proposals.

The owner approved a second drainage and compaction pass costing 18 additional work units for a new main room with marginal corners. The centre must still pass the ordinary footing check. The [wet basin study](../Tools/Construction/RoomLayout.md#approved-wet-ground-foundation) records the limits and the survival results. No extra materials or weather protection apply.

[Layout.h](../Source/Genisis/Interiors/Layout.h) gives placement and the cutaway the same floor, entrance, bed and fitting positions. The [site check](../Source/Genisis/Construction/Sites.inl) tests the new footprint before commitment. [Schema 78](saves.md#camp-compatibility) preserves the two choices independently so a new bay can stand beside an older house. The bigger footprint can leave fewer sites near other buildings.

## 2027-01-01 · Optional shared authority

[#91](https://github.com/DanielssonThomas/Genisis/issues/91) limits [delegation](../Source/Genisis/Civilization/Association.inl) to calling trail survey votes. Two delegates who confirmed each other can ask their own councils to cooperate once, federate or accept a common chair. Only named signers take shared citizenship in a federation or union. Existing village and camp identities remain separate so each council can reject a survey, withhold stock or lose a work grant. Successors need their own authority and cannot use a previous delegate's signature.

A willing host's occupied home represents one previously acknowledged cell. Checking its current residents, holders and the visitor's signature keeps the hall from expanding a claim. This check runs on request and inspection. The agreement ledger retains active receipts. [AssociationTest](../Tools/AssociationTest.cpp) exercises three independently governed towns, refusal and replay. The [offline gate](validation.md#shared-authority) checks disk restore and the resident view.

## 2027-01-01 · Silver passage and work

[#90](https://github.com/DanielssonThomas/Genisis/issues/90) uses named [camp parties and terms](../Source/Genisis/Civilization/Treaties.inl). Each representative needs personal corroboration and local charter authority. A site holder can grant the other delegate passage for one term. It binds only the people who met. Extraction needs a second signature from each party with stock authority. A shift opens a promise in the existing agreement ledger and pays a physical share in [Silver](../Source/Genisis/Civilization/Silver.inl). The finite pocket shares a surveyed seam location so travel, terrain and private discovery remain consistent. It has its own reserve and job. Regional copper and tin keep their paired indices.

The holder and worker must meet at the mine to settle. This limits unattended work and avoids debt collection across the map. A completed shift authorizes just that extraction at the signing site. Other occupied sites in the cell keep their own claims. Witnesses use ordinary work incidents and the existing voluntary stick settlement. Offline choices consult current job, consent and local trust. For the [portable and editor checks](validation.md#silver-treaties), the four residents begin at a meeting beside an occupied home. [TreatyTest](../Tools/TreatyTest.cpp) also checks an ordinary survey in the remote claim cell. One seed with no visible timber at the seam required the builder to survey from a nearby stand.

## 2027-01-01 · First contact

[#89](https://github.com/DanielssonThomas/Genisis/issues/89) keeps [visitor accounts](../Source/Genisis/Civilization/Contact.inl) with the listener. A claim, a local response and a corroborating witness have different meanings. Settlers use existing distance, availability and consent rules during introductions. The charter affects the greeting alone. No contact changes camp assignment or site rights. A private conversation passes one account at a time, so two neighbours can retain conflicting versions. The tradeoff is one record per informed observer and visitor pair. Same-camp play needs no such records.

Local numbers connect a speaker’s prompt and menu to a captured set of choices. The decision layer restores the stable target before validation and replay. [FirstContactTest](../Tools/FirstContactTest.cpp) checks anonymous first sight, local ballots, correction and reload. The [offline gate](validation.md#first-contact) follows a natural meeting through a manual disk slot.

## 2027-01-01 · Work sites and separate homes

[#87](https://github.com/DanielssonThomas/Genisis/issues/87) gives [residence planning](../Source/Genisis/Plans/Residence.inl) to the individual worker. A worker at a visible seam estimates up to nine copper trips or one tin trip against the last known household roof. The route estimator assumes walking. The worker compares the cost of the return trips a permanent move could save with six local log hauls and the full 180 seconds of construction through inspection. A quoted time describes that comparison under current conditions. Weather, real navigation and resource changes can interrupt the work.

[Construction](../Source/Genisis/Construction/Sites.inl) releases a guest bed only after accepting the new lot. The housing agreement and each person’s original council stay intact. The founder’s permanent ID identifies the named village. Its neighbours can organize an extraction shift using the [voluntary plan review](../Source/Genisis/Plans/Assignments.inl). Their own jobs still govern stock, travel and extraction. [SatelliteTest](../Tools/SatelliteTest.cpp) compares two home locations on the same terrain with the same seam. See the [offline reload check](validation.md#separate-homes).

## 2027-01-01 · Coastal food and demand

[#127](https://github.com/DanielssonThomas/Genisis/issues/127) adds one finite shoal beside the eastern shelf on continental maps. Sea bass use the existing seasonal check, rod practice and food lot rules. Local sight and stock determine whether a hungry settler can fish. One bank per species bounds the renewal scan to three sites every five simulation seconds. The cost is limited coverage along a long coast. [Schema 68](saves.md#camp-compatibility) preserves depletion and species identity.

[LivelihoodTest](../Tools/LivelihoodTest.cpp) measures ordinary offline choices in three openings and changes one input at a time in paired comparisons. A depleted shoal sends a hungry visitor to berries. An existing axe redirects the same serving toward timber. Keeping the decision in the food planner and the existing barter system lets a worker respond immediately to local need. [Reproduce the measurements](validation.md#livelihood-comparison).

## 2027-01-01 · Shore fishing

[#113](https://github.com/DanielssonThomas/Genisis/issues/113) uses [two inland stocks](../Source/Genisis/Environment/Fishing.inl) with the existing growth timer. A local meal decision can spend one stick and one fibre to make a rod. Each open-water cast builds private practice up to the hardest species threshold. A successful cast removes one unit and creates a single [named serving](../Source/Genisis/Inventory/Stock.h). This bounds renewal work to two sites every five simulation seconds. It gives the first lake and river different returns without tracking individual fish. [NutritionTest](../Tools/NutritionTest.cpp) checks both stocks, handling and [save compatibility](saves.md#camp-compatibility).

## 2027-01-01 · Finite wildlife

[#130](https://github.com/DanielssonThomas/Genisis/issues/130) adds [species calendars](../Source/Genisis/Environment/Fauna.inl) and [family events](../Source/Genisis/Environment/AnimalFamilies.inl) to the existing animals. Every 60 simulation seconds the camp checks breeding, births, care, dispersal and natural mortality. Habitat quality and nearby forage limit litters. Seasonal timings and litter sizes are gameplay values. Movement updates balances when an animal crosses a 64 m resource boundary. Only witnesses who can see both mother and young receive the family cue in decisions.

The original opening has up to 80 animals. Breeding can use up to 128 slots to bound movement and predator searches. A birth can reuse a dead animal’s slot with a fresh ID. The inspector, parent links and sightings distinguish those IDs. [Schema 63](saves.md#camp-compatibility) preserves the balances, including depleted areas. [WildlifeTest](../Tools/WildlifeTest.cpp) follows hares and boars, compares restraint with harvest, and replays birth and care from checkpoints. [VillageTest](../Tools/VillageTest.cpp) retains the historical encounter sequence and checks household formation independently under the new population rules.

## 2027-01-01 · Servings and seasoning

[#106](https://github.com/DanielssonThomas/Genisis/issues/106) extends [daily intake](../Source/Genisis/Inventory/Stock.h) at the point of eating. The [protein and variety rule](../Evidence/Capabilities.md#food-portions) counts each group once toward diversity. Processing changes energy and fullness once. Cooks can spend one local yarrow harvest on enjoyment. The [Pack](../Source/Genisis/UI/Inspector.inl) reads the selected resident’s latest four servings. Keeping daily totals separately lets earlier portions contribute after their rows leave the inspector. [NutritionTest](../Tools/NutritionTest.cpp) compares equal servings, reload and historical replay.

## 2026-12-31 · Regional yields

[New continental openings](https://github.com/DanielssonThomas/Genisis/commit/49fe643083c3c3b2ffd3ac9842d8676fd5a62720) place five fruit plants in ordinary stand slots. Each has a separate seasonal crop. Picking preserves the stand. Taking its last timber unit leaves a stump. The banana has no timber. Regional boars and hares use the existing wildlife roster. Tropical copper and tundra tin divide the original ore supply so the number of possible bronze batches stays fixed. [Schema 61](saves.md#camp-compatibility) preserves existing camps without moving their resources.

The [regional tests](../Tools/ResourceRegionsTest.cpp) check 32 seeds in three starting biomes. The [Ultra comparison](validation.md#regional-harvest-and-tree-detail) pairs each [fruit model](../Art/Ecology/Orchard/README.md) with an established tree. On 553d9b4, one paused 1080p run averaged 3.59 ms GPU time and 3.95 ms per frame across 1,800 samples in views 0–5. Substituting existing trees gave 3.61 ms and 3.86 ms. These are whole-scene observations on one RTX 4070 SUPER.

## 2026-12-31 · Distant work across camps

[#80](https://github.com/DanielssonThomas/Genisis/issues/80) schedules [fixed tree surveys](../Source/Genisis/Perception.inl) around each resident. Repeated visibility checks cost more than movement in the measured two-camp opening. Each resident tests the actual line of sight on every observation. People, work sites, injuries, wildlife and decisions keep their original sequence. Camera position has no scheduling role. Reload rebuilds the temporary lists from the existing geography. The [paired controls](../Evidence/Population.md#distant-work-across-camps--80) matched full stepping and reproduced the same roster loss during the extended control. The cap remains 30.

## 2026-12-31 · Continental worlds

The owner selected the 4,096 m option in the [extent comparison](finite-world.md). [Generation 4](https://github.com/DanielssonThomas/Genisis/commit/0e176d65b02a6ecc3fccc32e3ce03b551cb88123) gives new settlements room to explore beyond the original chart. An ocean blocks the edges. The simulation derives terrain from the seed and retains discoveries independently of each 64 m resource survey. The [regional tests](../Tools/ResourceRegionsTest.cpp) trace both rivers and revisit the same survey strip in reverse. [Older camps](saves.md#camp-compatibility) keep their original terrain, boundaries and chart cells.

## 2026-12-31 · Continuous calls across camps

[#78](https://github.com/DanielssonThomas/Genisis/issues/78) uses an optional shared allowance of 124 continuous dispatches per 720 simulated seconds. The owner selected the rounded [two-camp journey](../Evidence/Population.md) rate of 123.55. A call pays for one provider attempt irrespective of tokens or transport outcome. One gate in [Council](../Source/Genisis/Council.cpp) serves full steps and local work between steps. Keep strict waits and offline rules. [Daily accounting](../Source/Genisis/WorldStats.inl) follows the camp across saves. See [the burst and local results](../Evidence/Population.md#daily-continuous-allowance--78) for controlled bursts and final-call encounters.

## 2026-12-31 · Harvests and shared storage

[Food lots](../Source/Genisis/Inventory/Stock.h) retain their original harvest, preparation and exposure through custody changes. A container tracks the accumulated heat and dampness shared by its lots. Only the earliest deadline needs a projection until food moves or expires. The [household check](../Tools/HouseholdTest.cpp) compares single servings with a million servings in one lot.

The hearth uses the existing Cook action and the cook’s own bronzeworking discovery. A reusable pot binds one bronze in the same conservation check as axes. The two servings share heat and fuel, with each serving contributing half the roots and half the pulses to protein and variety. The earlier expiry governs both servings. A cook must stay at the personal hearth through completion. Interrupting work leaves the unconverted inputs available. Run the [Village check](../Tools/Integration/Gates.ps1) with `-Checks Village` on a fresh game and look for `Kitchen gate: PASS`. The [furnishing fixture](../Tools/FurnishingTest.cpp) covers the underlying recipe, interruptions and schema 66 replay.

A furnished rack has six slots across building materials, household meals and [private deposits](../Source/Genisis/Furnishings/Granary.inl). A grant controls access while ownership stays with the depositor. Revocation can therefore stop a withdrawal without confiscating food. The [furnishing check](../Tools/FurnishingTest.cpp) follows the grant, refusal and replay. [Schema 59](saves.md) preserves the separate balances. See the [cold storage evaluation](../Evidence/ColdStorage.md) for the conditions that would justify an ice trial or powered cooling.

## 2026-12-31 · Fruit preservation and cellar storage

[#120](https://github.com/DanielssonThomas/Genisis/issues/120) uses [one reserved input](../Source/Genisis/Furnishings/Preservation.inl) for both jobs. The cook needs a second serving for immediate use. Offline cooks with low needs consider fruit within 120 s of expiry and try free drying before spending fuel. Both methods keep the original harvest and damage. Age, exposure and work consume time before the single extension. [EcologyTest](../Tools/EcologyTest.cpp) starts with two 180 s servings. Smoking takes one stick and 12 s, leaving 336 s on the smoked serving and 168 s on the raw one. Drying takes 18 s and zero fuel, leaving 243 s and 162 s respectively. Rain during drying or a gale during smoking costs the reserved serving.

The cellar is a recess under the existing rack in a finished masonry home. A tool, two stones, one stick and 12 + 24 work seconds pay for the masonry. The recess shares the rack’s slots and access rules. In this model, drainage of at least 0.5, flood risk below 0.4, site moisture at most 0.6 and a dry safe shell allow the shaded daily mean to limit heat. The normal clock always runs. [MasonryTest](../Tools/MasonryTest.cpp) measures 23.40 C outside and 17.56 C in storage, avoiding six extra seconds of rot over 30 s. Flooding removes cooling and adds damp damage immediately.

## 2026-12-31 · Transport comparison

[#86](https://github.com/DanielssonThomas/Genisis/issues/86) reuses the [timber journey](#2026-12-30--timber-journeys) estimate in a [read-only comparison](../Source/Genisis/Construction/Transport.inl). Supply a carrier, delivery point, pickup point and number of hand loads. Each trip goes out empty and returns loaded. Each leg uses the fastest known walk, including any bend at a remembered landmark. A sampled slope above 10% in either direction rules out a cart on this route. The comparison holds weather and fatigue constant and rounds each leg up to whole simulation seconds.

The following are design assumptions. A walker brings one hand load at the usual solo return pace. A local wheel capability, working cart and domesticated draft horse together allow six loads. Hitching and loading take 180 seconds per trip. Empty and loaded cart speeds relative to free walking are 0.90 and 0.75 on a trail, 1.15 and 1.00 on an existing graded road. Cart maintenance takes two labour-seconds per 100 m of round trip. Maintaining the graded surface adds eight more. Round upkeep up to whole seconds for each trip. Choose the cart only when travel, handling and upkeep together cost less labour than walking.

The [seed 731 comparison](../Tools/ResourceRegionsTest.cpp) measures model estimates for twelve hand loads from (5,163) to (−112,155), 117.3 m each way. Walking takes 12 trips and 3,276 seconds. The horse cart takes two trips and 888 seconds on the trail plus 10 seconds of upkeep. On the graded road it takes 764 seconds plus 48 seconds of upkeep. On the parallel climb 22 m away, a settler can still walk but the cart cannot pass. A single load favours walking. Equipment and road access are local scenario inputs. The comparison grants no technology, constructs no road and writes no save state. Paving awaits a separate review under [#43](https://github.com/DanielssonThomas/Genisis/issues/43).

## 2026-12-30 · Timber journeys

[e30ec4e](https://github.com/DanielssonThomas/Genisis/commit/e30ec4ec582c471fa971f93e85a3e7ec1b8e3468) ranks timber walks in current clearings by estimated seconds per delivered log. A settler compares the direct walk with a bend at a personally known landmark on each leg. This keeps the search small and lets a longer valley beat a climb. Routes requiring multiple bends can escape the estimate. A remembered stand offers no live information about stock or reservations until the settler sees it again.

The [Plan panel](play.md#watch-a-timber-journey) reads the most recent trip. [Schema 50](saves.md) keeps the route and receipt across reloads. Historical replays retain the old policy. The [regional fixture](../Tools/ResourceRegionsTest.cpp) times both paths and counts deliveries. The [observer check](validation.md) follows the traveller through disk restore. See the [30-adult comparison](../Evidence/Population.md) for performance limits.

## 2026-12-28 · Resident identity

[1371514](https://github.com/DanielssonThomas/Genisis/commit/1371514ad012c5ce05a3f3140cd6e883a2162420) gives each arrival a permanent slot so a replacement cannot inherit earlier agreements. Count active residents separately from allocated slots. The player cap stayed at 30. See [roster compatibility and reproduction](../Evidence/Roster.md) and [integration results](https://github.com/DanielssonThomas/Genisis/issues/44#issuecomment-8153603408).

If Genisis ever replaces permanent slots, retain this entry and append “Superseded by” with a link to the new dated heading. Link back from the replacement.

## Hare keeping (#115)

A live snare places the same animal in the keeper's care. A feeding uses the first fresh fruit or root at the front of the pack, one drink and a work tick at a safe household roof. Existing home duties protect personal reserves. Hunger, thirst and exposure advance on the wildlife review clock. The keeper can catch up between reviews. When the keeper leaves, a willing adult in the same household can inherit the animal and its feeding record. Otherwise the hare returns to the local wild population.

Harvest uses the hunting ledger and ends the animal's life. A keeper with supplies can choose another feeding and delay slaughter. Identity and needs stay on the animal so a transfer never restarts its production clock. See the [matched fixture](validation.md#hare-care) and [save format](saves.md#camp-compatibility).

## Release review

At each release, the release maintainer follows guidance links, checks heading targets and the Axiom pin, and reruns documented commands from the release checkout. Send stale references or failed instructions to the feature maintainer for correction. The reviewer rechecks the corrected path or command before release. Keep only verified, reusable lessons. For recurring failures, prefer a focused fixture or hook.
