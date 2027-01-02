# Genisis

Genisis is a settlement simulation you play as an observer. Settlers choose their own work, negotiate over supplies and decide whether to help each other. Follow a builder carrying timber, inspect the house as it takes shape and read the Chronicle to see who agreed to help.

The game runs on Windows in Unreal Engine 5.9.0. You can start with 1–30 adults and play offline without a model or provider account. The [play guide](docs/play.md) covers packages, controls and optional models.

See the [5.9.0 qualification and rollback guide](docs/engine.md) for exact build requirements.

## Start an offline village

New camps start on a [4,096 m island](docs/finite-world.md). Pan with the arrow keys or drag with the middle mouse button. Follow the river east to the sea, or explore north for tundra and south for dry country. Settlers stop at the ocean. Shift-click revealed ground to inspect local conditions. Older worlds keep their original extent.

Install Unreal Engine 5.9.0 and Visual Studio 2022 with **Game development with C++**, the MSVC v143 x64/x86 tools and a Windows 10 or 11 SDK. Open PowerShell in the folder containing [Genisis.uproject](Genisis.uproject). Build and play from source with the following command.

```powershell
.\Play.cmd -FromSource -GameArgs "-OfflineLock"
```

In **New clearing**, press **2** for eight settlers. Keep **Offline rules** selected and press **Enter**. Press **D** instead for the Classic demo.

Click berry bushes, reeds, herbs or mushrooms to see the local species, habitat and remaining yield. Settlers and wildlife draw from the same patch. Outside its growing season the patch keeps its remaining stock and pauses regrowth. The closed village retains regional weather, its original water supply and year-round berry renewal for its single staple. Older checkpoints retain generic plant names.

Select a farmer and open **Pack** to see garden work, water, tools and practice. Settlers grow peas with turnips on drained soil or taro with beans on wet ground. Idle farmers at home tend plots between decisions, including when a provider is enabled. Classic worlds keep the home garden harvest without soil plots. Each plot uses a drink at planting. A spare stick makes a digging tool that cuts preparation from seven seconds to three. Farmers can also work by hand. After 180 or 210 seconds of growth, a settler must return to harvest up to five servings. Winter stops planting. Settlers can still gather food without learning Farming.

Press **Backslash** in a settled camp to cycle fertility, moisture, temperature, biome, resources, territory and foundation layers. Press **Esc** to clear the labels. Shift-click a sample to inspect its soil, drainage and construction limits. The resource layer shows surface clues and ore the selected settler knows and can see.

The **Territory** layer labels explored 64 m resource cells by camp. Shift-click ground to see occupied homes, repeat workers and recognition. A completed, habitable home supports the camps of its residents. Two completed axe cuts, stone collections or mining jobs in the same cell by one active worker support the worker's camp. Use **recognize-claim** beside a resident or repeat worker in that cell to acknowledge the claim. With a home in the cell, agree on **grant-extraction** for each competing worker or **grant-alteration** for overlapping construction. Passage covers travel. On open ground each competing camp can acknowledge the others. Recognition alone grants no title or power to govern.

**Passage** allows crossing. Workers can still build, mine and cut where they lack the required terms. Campmates treat local work as informal until the household records terms for that site. Visitors from other camps need explicit permission. Builders who transfer title follow the same terms as other workers. A settler who sees the work and worker in an occupied home's cell can use **report-use** near a holder. A holder who saw or heard about it can meet the worker and choose **tolerate-use** for that incident alone or **challenge-use** to request a stick and lower trust. Choose **make-amends** beside the challenger with one stick in the pack to settle once and recover some trust. Future work needs its own permission.

Select a confirmed delegate on **Plan**. Use **G** to choose **Cooperate once**, **Federate** or **Unite under chair**, **J** to select a nearby delegate and **V** to ask both councils. Check **Memory** for the [shared authority and hall](docs/play.md#shared-authority). Use **Joint survey** to ask each town for volunteers. A shared hall gives visitors no access to the building or its stores.

At the western tin seam on compact maps or the tropical copper seam on continental maps, look for a twelve-unit [silver pocket](docs/play.md#silver-treaties). Select a delegate and open **Memory** to check passage and the agreed split. After a successful shift, the holder and visitor each carry one silver ore in **Pack**.

In a settled camp, Shift-click revealed ground to compare air temperature, rain, wind and soil moisture. Each season lasts three days. Summer dries well-drained patches, autumn showers speed reed and mushroom renewal, and winter frost slows the spring’s refill and pauses tender growth. Click a patch to see its current regrowth rate.

In **New clearing**, press **K** to choose two camps. Click a settler and press **F** to follow. Switch to a local builder while the traveller is away, then follow the traveller again. Distant plants drop out of view while both camps keep working. Open **Plan** to compare estimated and actual trip times and see how much wood arrived. **Space** pauses or resumes play. Press **.** while paused to advance one step. **K** opens the Chronicle. **F5** saves your camp and **F9** restores a manual checkpoint. Open the Pack page for a selected settler to compare the visible basket or pack with its contents, capacity and fatigue.

Switching camps leaves each settler’s decisions and discoveries private. [The return journey](Evidence/Population.md#distant-work-across-camps--80) checks that the same timber reaches the same camp after you look away and reload.

### Inside a home

A new pivot door on a spacious lodge includes an 80 × 120 cm side platform in its existing bill. A builder checks the footing and free space through the last work step. If the side is blocked, the woven flap still uses the narrow landing. Earlier fittings work by cord from the approach.

A settler can choose **Sleep** for an assigned bed. At the main entrance a fitted woven flap or pivot door takes two seconds to open, two to cross and two to close. Residents take turns, wait if the entrance is obstructed and start recovering once inside. Emergency evacuation takes priority. An open doorway and the separate sleeping bay keep their ordinary travel time. Pause and step to inspect a crossing. Saving mid-turn preserves the operator and the position of the door.

Select a finished home and press **Enter** to lift its roof. Choose **Bay** to inspect a completed sleeping bay. Select a resident and press **F** to follow them to bed. **Space** pauses play and **.** advances one step.

Newly claimed homes have [4 × 3 m of clear floor](Tools/Construction/RoomLayout.md), two beds along the sides and a central entrance. A new Lodge sleeping bay has one bed across the back of a 2.4 × 2.4 m room. Each build takes six delivered timbers and 180 base work units. A new main room on marginal wet ground needs another 18 work units for drainage and compaction. The existing kit and furnishing costs still apply. A cramped site can rule out a plan. Homes and projects already in your save keep their original layout.

Select a household member and inspect **Housing**. A full Lodge can add one sleeping bay for a visible partner or a child who needs a bed. Both partners must still agree when planning a shared room. The builder checks alteration rights, timber skill, bedding, a known timber source and a clear site. Choose **extend** to reserve that site. Timber arrives in stages. The new place opens after the sixth timber and the final joint check. A household can keep its existing beds or follow its current work and travel plan.

Open **Memory** on a selected settler after a [first encounter](docs/play.md#meeting-visitors). Check the visitor’s own account against what a companion confirmed. Switch to a neighbour to see whether the news has reached them.

### Food and storage

In a new continental camp, click a fruit stand to read its species, harvest count and ripening season. Look for plums in spring and summer and apples in autumn near temperate woodland. Tropical sites grow coconut palms all year, bananas from spring through autumn and mangoes in spring and summer. The frozen north has no orchard fruit. When a settler sees ripe fruit, **eat** can take them to the closest stand instead of the berry patch. Walking within 1.8 m with room for food lets a settler pick it automatically. Check the Pack for the named lot. Taking the last timber unit fells the tree permanently. Bananas grow on non-woody stems.

Look for wild boar and copper in tropical forests and hares and tin in the tundra. Mining uses **mine-copper** or **mine-tin** after the individual miner spots a seam. The Pack reports the remaining amount only while that miner can see it.

Click an animal and press **F** to follow it. Its number stays the same when it flees. The inspector shows its life stage, recorded parents and keeper. Young follow their mother until weaning and can die if they lose her or run short of food. A snared hare leaves the wild population while its keeper tends it. After a successful defensive harvest, the area can recover through births or arrivals from elsewhere. An empty area needs new arrivals first.

Watch a hungry settler with **Cordage**, one stick and one fibre near the lake, the main river or the eastern coast on a continental map. Choosing **Eat** with an empty food pack lets them make a rod and practise on open water. Lake perch take two casts to learn, sea bass three and brown trout four. On the east coast, look for rising fish one metre inland at 1,791 m east and 200 m south. Select the settler and open **Pack** for rod practice and the catch name. [Check all three banks offline](docs/validation.md#shore-fishing).

Follow a hungry settler with a stone axe and free carrying space. At a close sighting of a wild hare, deer or fox the encounter shows the animal’s number and the available choices. **Hunt** risks a miss, **withdraw** lets it flee, and **snare** costs one stick and one fibre for a live hare. A trained trapper can use a snare without an axe. Offline choices follow hunger, nearby young and the settler’s recent returns. Click the hunter to see attempts, catches, hides, bones and meat lots. Nearby witnesses can discuss poor returns and decide whether to spare the next animal. [Follow the camera example](docs/validation.md#hunting-review).

Select a snared hare to inspect its keeper, activity, hunger, thirst and fatigue. It seeks the keeper's safe roof. A willing keeper within four metres can **feed-hare** using one fresh fruit or root from the front of the pack and one serving of uncontaminated water. After 60 simulation seconds, choose **harvest-hare** with a cutting tool or stone and room for one serving of hare meat, a hide and a bone. Another feeding keeps the hare alive and starts a fresh cycle. Offline keepers preserve their own reserves and harvest when hungry with an empty food pack. [Compare care and neglect](docs/validation.md#hare-care).

Check the Pack page for available, reserved and placed food. Each harvest keeps its species, remaining seconds and rot and mold damage through gifts, drops and pickups. Heat above 22 C speeds rot. Dampness above 60% speeds mold on exposed ground or racks under wet, leaking roofs. The Pack page shows extra seconds lost to each cause and total servings wasted by that settler. Settlers use the earliest expiry first.

In moist woodland, watch a hungry settler sample a fictional Embercap. The picker and close witnesses learn to refuse it raw. Other patches yield Mossbells for immediate consumption. Check Woodland trial on each settler's Pack page. After learning **Fire** and **Cook**, a hungry settler who recognizes the bitter cap can collect another with one stick in hand. Follow the cook to the shared fire. Nine seconds at the pot produce one Campfire serving in the Pack. A gale interrupts cooking. Interrupting the trip or the fire wastes that portion and its fuel.

Open a settler’s **Pack** to review today’s energy, protein, diet variety and four latest servings. The game assigns each fruit, fungi, roots and pulses serving 27, 12, 116 and 170 kcal respectively. They relieve 1.25, 0.33, 1.30 and 1.40 hunger. Drying retains 90% of energy and hunger relief, smoking 85% and cooking 95%. Reheating applies one preparation adjustment per serving. Stale food gives half the usual relief, up to half of current hunger. Protein stays at 1, 2, 2 and 13 g. Variety needs two groups with at least 8 g from one group during the same day.

At their own fitted hearth, a settler who knows Cook and bronzeworking can **cook** a root and pulse stew. Stand by the hearth with one stick and two fresh lots due to spoil first, one roots and one pulses. The first batch casts a reusable personal pot from one bronze. Hungry settlers can choose this offline. After nine seconds they eat one mixed serving and pack the other. Each contains half of each ingredient, yielding 136 kcal and 7.5 g protein. The Pack shows the pot, preparation, expiry and nutrition. Both servings use the earlier deadline and retain 95% of the average energy and fullness. Interrupting the stew leaves the inputs in the pack, where they continue to age.

A settler who knows Cook can choose **season** within 1.8 m of a yarrow patch. This spends one harvest for the next hot or fire-cooked serving. Yarrow adds five enjoyment points to morale without changing nutrition. The latest serving’s mood effect lasts until the next serving or daybreak.

A cook with two or more servings can preserve one if the first to expire is fresh, identified fruit. Choose **dry-fruit** for 18 seconds of clear weather at 10 C or warmer, or **smoke-fruit** beside the public fire for 12 seconds and one stick with Fire learned. Drying adds half the time left at completion and smoking doubles the time left. Interrupting work costs the serving and any fuel. Fit masonry and a rack on drained ground for cellar storage with **store:0**. Check **Cellar** in the Pack for cooling. Heat damage slows only while the recess is cooler and the room stays safe and dry.

The settler action menu uses **try-Barrel** for the three-stick, two-fibre recipe. A successful Barrel trial equips a five-serving barrel. A worn basket gives nine litres of carrying space. At a furnished rack choose **store:0** or **withdraw:0** to move one serving. All six slots count food and materials together. **share-meals** opens the food store to a consenting household partner with site use and extraction rights. The partner can choose **store-meal** or **take-meal** nearby. **close-meals** ends sharing. Hungry household members can draw approved meals offline.

A completed shelter with a rack can serve as a granary. Use **grant-use** to let another settler deposit food and **grant-extraction** to let them recover their own servings. Near the rack, choose **deposit-harvest** or **retrieve-harvest** with the builder’s number. Open **Pack** to check free slots, your private lots and withdrawal access. Household sharing applies only to the ordinary rack stock. A council leader who holds title can choose **party-granary** to send willing workers with surplus food to store one serving each. A holder can choose **revoke-extraction** with a settler’s number. The depositor can record the refusal with **dispute-extraction** and recover the food when extraction resumes. See the Chronicle for receipts. Dismantling leaves each owner’s servings at the site or returns them to the owner’s pack if no more placements fit. See the [observer controls](docs/play.md#observer-controls).

During setup, open **F8 → Activity** to share 124 model calls per world day across camps in continuous play. The limit starts off. After the last call, settlers use their own rules until the next day. [Model controls](docs/play.md#daily-calls) include other limits and camp totals.

Select an adult and scroll down **Plan** after two shared duties. Press **G** to cycle civic questions, **J** to compare charter rules and **V** to request a vote. Settlers can decline and continue voluntary work. After granting work, select a coordinator and request **Survey trails**. A separate stock vote can fund a trail marker from a volunteer's pledge. Choose **Pledge marker** in that volunteer's Plan page before scheduling the party. A volunteer can explain a refusal while caring for someone. Use **Report poor hunting returns** to share a warning after witnessing two misses or accepting an account from a witness, then **Rest hare snares** to debate a short hunting limit. See [dissent and game reports](docs/play.md#dissent-and-game-reports), [settlement charters](docs/play.md#settlement-charters) and [trail surveys](docs/play.md#trail-surveys).

A household miner can weigh an extra bed, commuting and a temporary camp against building near a distant vein. On **Plan** inspect the choice, estimated commute, timber and supplies. Founders can choose **name-for-family** or **name-for-copper** at the village. [Follow the split household](docs/play.md#work-away-from-home).

## Gameplay gallery

[![Paths connect timber homes around a campfire in a village of 30 settlers.](docs/gallery/village.jpg)](docs/gallery/README.md)

[Follow a settler and inspect the Chronicle](docs/gallery/README.md) · [Capture settings and source revision](docs/gallery/README.md#capture-notes)

## Build and investigate

Run **ResourceRegionsTest** through [offline checks](docs/validation.md#offline-regressions) to compare walking and horse carts on the same route. The [transport assumptions](docs/decisions.md#2026-12-31--transport-comparison) explain trip seconds and upkeep.

- [Build the editor](docs/validation.md#build-the-editor), [package the game](docs/validation.md#package-the-game) or [run offline checks](docs/validation.md#offline-regressions).
- [Measure a settlement](docs/validation.md#measuring-a-settlement) and [compare packaged runs](docs/validation.md#packaged-matrix-and-profiles).
- [Recover and migrate saves](docs/saves.md), check [replay compatibility](docs/saves.md#replay) or [verify a recording](docs/validation.md#offline-route-and-replay).
- Trace [simulation decisions](docs/architecture.md), find [art and asset guides](docs/architecture.md#authoring-and-measured-history) and review [design decisions](docs/decisions.md).

[Evidence](Evidence) records results for specific revisions. The [earlier README](https://github.com/DanielssonThomas/Genisis/blob/6c000c2f0234af58dd651715eb06bd7453d57b8f/README.md) preserves milestone procedures, controls and experiments.

Read the [development contract](AGENTS.md) and [Axiom Core v2](AXIOMS.md), pinned from [d15781e31eddd539d9e4401082613640931a6444](https://github.com/DanielssonThomas/Axiom/blob/d15781e31eddd539d9e4401082613640931a6444/core/AXIOMS.md).

## Plans

Follow [current work on GitHub](https://github.com/DanielssonThomas/Genisis/issues). The [Campfire expansion plan](PLAN.md) records the original scope.
