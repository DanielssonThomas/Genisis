# Generations and family eligibility

[Owner decision for #12](https://github.com/DanielssonThomas/Genisis/issues/12#issuecomment-8147302479) | [Households and care #1](https://github.com/DanielssonThomas/Genisis/issues/1)

This record describes future play. M6 keeps its current roster, controls, offline behavior, saves and replays.

## Approved timing and age boundaries

A year lasts twelve settlement days. At 720 simulation seconds per day, each birthday falls another 8,640 simulation seconds after birth. Adulthood takes 216 days, or 103.68 real minutes at uninterrupted 25x. A pause or clock hold adds no age.

Follow one cohort from birth. Times count elapsed simulation seconds from the instant of birth, even for a birth halfway through a day. Each row gives the stage and permitted activity one second before and at the boundary. The named tasks illustrate the approved categories.

| Age reached | Elapsed seconds | One second before | At the boundary |
| --- | ---: | --- | --- |
| 0 | 0 | No resident yet, no tasks | Infant in care (0-5), receives care, no work |
| 6 | 51,840 | Child in care, no work | Nearby learner (6-12), may observe sorting at camp |
| 13 | 112,320 | Nearby learner, may observe sorting, no apprenticeship | Apprentice age (13-17), may sort supplies in a safe apprenticeship |
| 18 | 155,520 | Apprentice age, safe training only | Adult, may accept independent work and make family decisions |
| 65 | 561,600 | Adult, may accept independent work | Adult, same work and rights, natural mortality risk begins to rise gradually |

For example, at 155,519 seconds a settler can apprentice but cannot consent to a birth. One second later they can consent. All other birth conditions still apply.

## Approved family rules and worked cases

Households are voluntary. A birth requires mutual adult consent, no close kinship, a safe sleeping place, two committed caregivers and room for the newborn within the validated population limit. Each case below changes one fact from the first case.

- **Consent.** Two unrelated adults aged 24 and 27 choose to share a home. Both agree to a birth and both commit to care. They have a safe bed for the child and one validated place left in camp. The birth is eligible.
- **Refusal.** One adult wants the shared home and declines the birth. The household can continue. The birth is blocked even if the other adult and a camp leader request it.
- **Missing care.** Both agree to the birth but only one commits to care. The birth is blocked. A second resident sharing the roof supplies no commitment by itself.
- **Other vetoes.** Repeat the consent case with siblings, then separately with an unsafe sleeping place, then with a full camp. Each run blocks the birth.

## Approved recovery and mortality rules

Incapacity gives a settler time to recover. Untreated critical needs or severe injury can cause death after that opportunity. For example, a collapsed adult who receives timely care can recover and resume work. If critical thirst persists untreated through the recovery window, death becomes possible. Turning 65 sets no death date.

## Recommendations awaiting owner review

- For a four-year-old, one committed caregiver brings food and water and the other takes over at the safe bed while the first gathers supplies. If the first collapses, the second continues care and seeks relief. If both become unavailable, flag an unmet care need and seek a willing replacement. At six, nearby learning can start while care continues.
- Define the kinship cutoff, care schedule, safe task list, recovery duration and mortality curve before implementation. Keep the simulation responsible for eligibility in both offline and model play. Recheck all gates when committing a birth, especially if two families request the last place.

## M6 reference points

The [camp clock](../Source/Genisis/CampPanel.inl#L142) displays day one at time zero. [Camp setup](../Source/Genisis/Storm.h#L149) limits starting rosters to 30 and [personal ties](../Source/Genisis/Life.h#L135) use 30 slots. Future growth depends on validated capacity. The [simulation step](../Source/Genisis/Storm.h#L449) checks emergencies before shared work, [collapse handling](../Source/Genisis/Community.inl#L535) allows recovery and [decision validation](../Source/Genisis/Choices.inl#L394) checks the current menu before accepting a choice.
