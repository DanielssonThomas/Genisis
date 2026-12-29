# Settlement capabilities

The [owner decision for #20](https://github.com/DanielssonThomas/Genisis/issues/20#issuecomment-8147378077) sets the Bronze and survival requirements below. The examples describe expected outcomes for review. The owner refined [daily eligibility and Stone](https://github.com/DanielssonThomas/Genisis/issues/20), [food and water](https://github.com/DanielssonThomas/Genisis/issues/22) and [fresh production](https://github.com/DanielssonThomas/Genisis/issues/38). The [camp record](../Source/Genisis/Civilization/History.inl) records recognition and the supply review checks sanitation.

**Reject any age claim based only on population, elapsed time or both.** A camp of 30 can spend years beside ore without producing or using bronze. Any supply method qualifies. People may share work and supplies. Recognition gives nobody a technique or a recipe.

## What qualifies

| Gate | Evidence to inspect | Boundary cases |
| --- | --- | --- |
| Stone | Record the first completed job using a learned stone tool. For example, link the worker's Stone axe knowledge to a successful harvest and its yield. | A known technique alone leaves use unproven. A recorded axe harvest qualifies even for a lone worker. Two logs alone are ambiguous because experienced haulers can carry two. |
| Bronze production | Show two independent completed cycles producing fresh bronze. Recasting earns no credit. For each, trace the inputs consumed and bronze produced. | One batch divided into two tools still counts once. Two separate batches with their own inputs and outputs qualify even with the same maker. Recounting a batch after reload adds nothing. |
| Bronze use | Link a bronze tool to work a settler actually performed with it. Record the worker, tool, job and result. | A tool in storage fails. Using it to complete a job demonstrates use. Compare labor for equivalent work to check the benefit in [#38](https://github.com/DanielssonThomas/Genisis/issues/38). |
| Stable living conditions | Show four consecutive completed world days meeting the coverage and continuity checks below. Keep waste away from water sources throughout. | Three good days and a partial fourth fall short. A failed day breaks the run. Four qualifying days in a row satisfy this gate. |
| Bronze recognition | Require production, use and stable conditions together. Record when the last requirement is met and retain the supporting evidence. | Two cycles and four stable days with an unused tool fail. Demonstrated use with the other gates satisfied qualifies. |
| Setback and recovery | Track which capability is available now alongside its historical achievement. Identify what was lost and show when it becomes available again. | If the camp loses its ability to produce bronze, suspend production and keep the original achievement. Restore availability when production resumes. A surviving usable tool can still do work. |
| Later capability (deferred) | [#43](https://github.com/DanielssonThomas/Genisis/issues/43) requires a recorded Bronze settlement, a remaining need and a proposed capability with a measurable benefit. Compare the same outcome before and after the proposed change. | A longer run or more residents fails. Fewer worker-seconds for equivalent output would support review. The next age needs its own decision. |

## Check each day

Use Chronicle's 720-second days. Include each resident from their first full day present. A mid-day arrival starts the next day. Track each resident by persistent ID. Count them once only if they drink safe water, meet the diet requirement and finish the day below both critical thresholds.

| Check | Measurable evidence | Boundary cases |
| --- | --- | --- |
| Water reliability | Count drinks from protected springs, clean rain collection or treated supplies. Flooded or waste-contaminated water needs treatment. | A safe drink from a shared bucket counts. An accessible spring, an undelivered reserve or unsafe water alone fails. |
| Nutrition | Require 8 g or more from one group and a serving from another group, eaten that day. | Two pulse servings alone fail. Pulses and fruit qualify. One serving each of fruit and fungi fails. Yesterday's second group cannot fill today's gap. |
| Closing needs | Require hunger and thirst each below 0.96 at day close. | A resident who recovered before close can qualify. Exactly 0.96 for either need fails even during a meal or drink. |
| Daily coverage | Require at least one eligible resident. Compare whole counts using `10 Ã— covered >= 9 Ã— residents` each day. | 9/10 and 27/30 pass exactly. 8/9 and 26/30 fail. A solo resident must be covered. A better day cannot offset a shortfall. |
| Continuity | Compare each day's uncovered resident IDs with the previous day's. Any overlap fails. | At 9/10 each day, missing Ada twice in succession fails. Missing Ada then Bo passes this check if all others are covered. Check across the start of a candidate streak too. |
| Sanitation | Check waste locations against water sources, including sources outside the current supply route. | Waste at a spring fails even when everyone gets safe water elsewhere. Keeping waste away from all sources satisfies this check. |

## Food portions

A serving is a game unit. The [implementation interpretation of #22](https://github.com/DanielssonThomas/Genisis/issues/22#issuecomment-8155175235) uses Health Canada nutrient tables. The 8 g benchmark measures one substantial contribution in the game. For this implementation, add up the portions in each group during the day. Four servings of mushrooms and one of fruit qualify. Three servings of mushrooms plus two of fruit split 8 g across two groups and fall short.

| Source | Group | Representative serving | Protein |
| --- | --- | --- | --- |
| Berries | Fruit | [84 g strawberries](https://www.canada.ca/en/health-canada/services/food-nutrition/healthy-eating/nutrient-data/table-5-fruit-fruit-juices-nutrient-value-some-common-foods-2008.html) | 1 g |
| Edible fungi | Fungi | [54 g raw mushrooms](https://www.canada.ca/en/health-canada/services/food-nutrition/healthy-eating/nutrient-data/table-4-vegetables-vegetable-products-nutrient-value-some-common-foods-2008.html) | 2 g |
| Garden roots | Roots | [135 g peeled boiled potato](https://www.canada.ca/en/health-canada/services/food-nutrition/healthy-eating/nutrient-data/table-4-vegetables-vegetable-products-nutrient-value-some-common-foods-2008.html) | 2 g |
| Garden pulses | Pulses | [146 g boiled lentils](https://www.canada.ca/en/health-canada/services/food-nutrition/healthy-eating/nutrient-data/table-10-legumes-nuts-seeds-nutrient-value-some-common-foods-2008.html) | 13 g |

Count a gift when the recipient eats it and a hot meal when cooking finishes and the cook eats. Keep the identity of each portion through storage and transfers. Recovered provisions and old stock with unknown contents can ease hunger but supply no evidence of a particular group. Feeding from a tame animal gives no evidence of meat or milk. The examples for identifiable meat ([75 g roast beef](https://www.canada.ca/en/health-canada/services/food-nutrition/healthy-eating/nutrient-data/table-9-meat-poultry-nutrient-value-some-common-foods-2008.html), 24 g protein) and milk ([250 mL whole milk](https://www.canada.ca/en/health-canada/services/food-nutrition/healthy-eating/nutrient-data/table-6-dairy-foods-other-related-products-nutrient-value-some-common-foods-2008.html), 8 g) require a demonstrated source.

## Reproducing the Bronze checkpoint

Run `./Tools/Check.ps1` for the portable [history test](../Tools/HistoryTest.cpp). Launch a rebuilt editor with `-VillageCheck -OfflineLock` for the mid-loss disk comparison. The gate writes a reloadable format 42 snapshot in `Saved/Worlds/Regression/Bronze97.txt`. Use `Storm::restore` on its contents. Run `-InspectionCheck -OfflineLock` for StoneHistory.png and BronzeHistory.png.

[Seed 97](../Source/Genisis/Civilization/HistoryReview.h) starts with eight adults offline. The ordinary rules produce two batches and a completed bronze axe job at second 3332. The fixture then advances only the daily review clock, replaces daily intake with rainwater, pulses and fruit and sets hunger and thirst to 0.2. The first settler misses the initial review and the review immediately after recognition. Other reviews include everyone. The existing sanitation and coverage checks run each time.

| World second | Recorded result |
| --- | --- |
| 7200 | Bronze begins after four consecutive qualifying reviews. |
| 7920 | Coverage falls to seven of eight. Stable supplies lapse. Save and reload. |
| 10800 | Four consecutive qualifying reviews restore supply stability. The original age and both smelts remain recorded. |
| 11520 | After an ordinary offline day from that checkpoint, zero of eight qualify. Stable supplies lapse again. |

## Proposed next capability for [#43](https://github.com/DanielssonThomas/Genisis/issues/43)

**Daily provisioning.** Can settlers replenish and distribute safe water and varied food on their own? The fixture supplied intake during recovery. The next day's 0/8 leaves open which requirements each resident missed.

Replay seed 97 offline from second 10800 with identical terrain, stock and residents, first under the existing rules and then with the proposed capability. At 11520 compare the number covered and the total worker-seconds spent gathering, preparing and delivering supplies. Trace water and food from collection to consumption by resident. Let the simulation handle intake and needs throughout both runs.

Propose recognition at the fourth consecutive qualifying daily review after recovery if all eight original residents stay covered and each consumes safe water and two qualifying food groups gathered that day. Apply the [daily checks](#check-each-day) to everyone eligible. This would raise first-day coverage from 0/8 to 8/8 and demonstrate that settlers can repeat the work.

- **Qualifies at 13680** if settlers supply all eight this way for four days, even if they share the work.
- **Still Bronze at 13680** if one resident misses the fourth day's safe drink. Even four perfect reviews from injected intake alone would leave the work unproven.

The next age and its implementation await a separate decision.
