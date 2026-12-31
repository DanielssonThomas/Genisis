# Should a household haul ice? (#122)

Keep the cellar as the baseline. In [#120's cellar trial](../Tools/MasonryTest.cpp), 23.3988 °C air and a 17.5578 °C bed cost 6 and 0 extra seconds of freshness respectively over 30 s. Normal ageing continues. At that exposure ice has no heat penalty left to prevent. A flooded cellar loses cooling and adds damp damage. Ice alone cannot repair drainage.

## One winter harvest through summer

Use the [#86 seed 731 transport comparison](../Tools/ResourceRegionsTest.cpp) and its [route assumptions](../docs/decisions.md#2026-12-31--transport-comparison). Twelve hand loads take 3,276 s walking. Two draft cart trips take 888 s on trail plus 10 s upkeep or 764 s on an existing graded road plus 48 s upkeep. Labour totals are 898 and 812 s respectively. Charge upkeep separately from exposure.

**Illustrative inputs.** Assume 1,200 kg harvested in winter, 100 kg per load, split evenly between two cart trips. Assume each load of six blocks waits outdoors through its entire round trip, including pickup time. Allow 1 kg/s melt per exposed cart, 200 kg total leakage loss in an insulated store before summer and 100 kg for summer cooling. Start empty. These figures test the decision boundary. Actual yield, safe payload, exposure, insulation, demand and harvest labour are unknown.

- Trail cart delivers 2 × (600 − 444) = 312 kg. After storage and use, 12 kg remain.
- Road cart delivers 2 × (600 − 382) = 436 kg. The same deductions leave 136 kg.
- On a warm trail at 2 kg/s, each trip loses its full 600 kg after 300 of 444 s. Delivery is zero. Summer demand falls short by 100 kg even with perfect insulation. Walking already takes 273 s per 100 kg load, enough to lose each block at the assumed 1 kg/s per exposed load.

## Decisions for #98

**Seasonal ice — defer.** Proceed to a trial when local winter ice, cutting tools, safe hauling capacity, insulating material and a dry drained store are available. Budget collectors, carriers and a keeper to repair insulation and clear drains. Human or draft work must cover harvest, trips and upkeep. Require enough ice through peak demand and more edible servings than the cellar after charging displaced work. A positive mass balance alone leaves that benefit unknown.

**Powered refrigeration — defer independently.** Proceed when a specialist workshop can fabricate and seal a cooling circuit, supply working fluid and replacement parts, and staff a technician for leak checks and repairs. Require a demonstrated power source that can drive the machine through peak heat, a place to reject heat and a tested outage fallback. Compare servings saved against the best available passive store after fuel, maintenance and labour. Defer while power, downtime or net benefit is unknown. A mechanical drive may qualify at any age.

Any future trial must preserve batch identity and elapsed damage across moves, offline advancement and reload. Charge losses at route and storage events. This decision adds no simulation or save fields.
