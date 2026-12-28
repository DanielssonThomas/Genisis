# Settlement capabilities

The [owner decision for #20](https://github.com/DanielssonThomas/Genisis/issues/20#issuecomment-8147378077) sets the Bronze and survival requirements below. The examples describe expected outcomes for review. The current game has individual techniques and needs. This record adds no gameplay rules.

**Reject any age claim based only on population, elapsed time or both.** A camp of 30 can spend years beside ore without producing or using bronze. Any supply method qualifies. People may share work and supplies. Recognition gives nobody a technique or a recipe.

## What qualifies

| Gate | Evidence to inspect | Boundary cases |
| --- | --- | --- |
| Stone baseline (proposal for review) | Show a settler applying a learned stone technique to completed work. For example, link the worker's Stone axe knowledge to a successful harvest and its yield. | A known technique alone leaves use unproven. A recorded axe harvest qualifies even for a lone worker. Two logs alone are ambiguous because experienced haulers can carry two. |
| Bronze production | Show two independent completed bronze production cycles. For each, trace the inputs consumed and bronze produced. | One batch divided into two tools still counts once. Two separate batches with their own inputs and outputs qualify even with the same maker. Recounting a batch after reload adds nothing. |
| Bronze use | Link a bronze tool to work a settler actually performed with it. Record the worker, tool, job and result. | A tool in storage fails. Using it to complete a job demonstrates use. Compare labor for equivalent work to check the benefit in [#38](https://github.com/DanielssonThomas/Genisis/issues/38). |
| Stable living conditions | Show four consecutive completed world days meeting the coverage and continuity checks below. Keep waste away from water sources throughout. | Three good days and a partial fourth fall short. A failed day breaks the run. Four qualifying days in a row satisfy this gate. |
| Bronze recognition | Require production, use and stable conditions together. Record when the last requirement is met and retain the supporting evidence. | Two cycles and four stable days with an unused tool fail. Demonstrated use with the other gates satisfied qualifies. |
| Setback and recovery | Track which capability is available now alongside its historical achievement. Identify what was lost and show when it becomes available again. | If the camp loses its ability to produce bronze, suspend production and keep the original achievement. Restore availability when production resumes. A surviving usable tool can still do work. |
| Later capability (deferred) | [#43](https://github.com/DanielssonThomas/Genisis/issues/43) requires a recorded Bronze settlement, a remaining need and a proposed capability with a measurable benefit. Compare the same outcome before and after the proposed change. | A longer run or more residents fails. Fewer worker-seconds for equivalent output would support review. The next age needs its own decision. |

## Check each day

Evaluate the same residents across all parts of coverage. A resident must get safe water and food from two distinct groups during that day and finish it with neither critical hunger nor critical thirst. Count that person once. Keep individual identities across day boundaries.

| Check | Measurable evidence | Boundary cases |
| --- | --- | --- |
| Water reliability | For each resident and day, identify water received and its safety at delivery. | Safe water delivered from storage or collected directly counts. An accessible spring, an undelivered reserve or unsafe water alone fails. |
| Nutrition | Record the distinct food groups each resident gets that day. | Two servings from the same group fail. Two different groups qualify. Yesterday's second group cannot fill today's gap. |
| Closing needs | Inspect both needs at day close. | A resident who recovered before close can qualify. Either need still critical at close fails even with both supplies. |
| Daily coverage | Compare whole counts using `10 × covered >= 9 × residents` each day. | 9/10 and 27/30 pass exactly. 8/9 and 26/30 fail. A solo resident must be covered. A better day cannot offset a shortfall. |
| Continuity | Compare each day's uncovered resident IDs with the previous day's. Any overlap fails. | At 9/10 each day, missing Ada twice in succession fails. Missing Ada then Bo passes this check if all others are covered. Check across the start of a candidate streak too. |
| Sanitation | Check waste locations against water sources, including sources outside the current supply route. | Waste at a spring fails even when everyone gets safe water elsewhere. Keeping waste away from all sources satisfies this check. |

## Implementation questions

The owner approved the Bronze and survival targets. Review the proposed Stone test, how independent batches and reprocessing count, and how to show recovery. Define food groups, safe water, waste separation and how to count residents who join or leave mid-day before implementing those checks. The coverage examples assume a fixed roster.

Reuse the simulation's world day as reflected in [Chronicle](../Source/Genisis/Chronicle.inl). For closing needs, the proposed interpretation of critical is the existing urgent drink or eat boundary in [Community](../Source/Genisis/Community.inl) (`emergency`). Check both values even if a resident is already eating or drinking. [Life](../Source/Genisis/Life.h) owns individual techniques and [Inventory](../Source/Genisis/Construction/Inventory.inl) shows why haul size alone is ambiguous. [Quartz indicates possible ore](Ecology.md) and supplies no production evidence.

For future offline verification, replay a fixed sequence of supplies and work through the portable rules. Save after the first cycle and a day with a missed resident. Reload and compare with uninterrupted play for cycle count, consecutive misses, day streak, recognition and subsequent suspension and recovery. A reload must preserve evidence without duplicating achievements or sharing discoveries.
