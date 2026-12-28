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

For example, at 155,519 seconds a settler can apprentice but cannot consent to starting a pregnancy. One second later they can consent. All other pregnancy start conditions still apply.

## Approved pregnancy rules ([amendment #150](https://github.com/DanielssonThomas/Genisis/issues/150))

Households are voluntary. Pregnancy requires mutual consent from eligible adult household partners, one male and one female. Direct ancestors and descendants, full and half siblings, and first cousins are excluded. The household needs safe sleeping space for the child, two committed caregivers and room within the validated population limit. After agreement, conception depends on each partner’s age-dependent fertility.

This replaces the earlier recommendation to recheck all conditions at birth. The simulation checks eligibility at pregnancy start in both offline and model play. Starting a pregnancy and reserving one population place happen atomically. Later housing or care shortages change the support plan. The pregnancy continues on schedule.

### Trying for a child

The [owner’s balance decisions for #150 and #152](https://github.com/DanielssonThomas/Genisis/issues/150#issuecomment-8157157268) allow one attempt per 12-day year. Each attempt requires fresh mutual consent. Both individual fertility rolls must pass. These chances are for game balance.

| Age in years | Female partner | Male partner |
| --- | ---: | ---: |
| 18–34 | 90% | 90% |
| 35–39 | 70% | 70% |
| 40–44 | 40% | 40% |
| 45–49 | 10% | 40% |
| 50–59 | 0% | 40% |
| 60 and older | 0% | 20% |

### Who gets the last place?

Two unrelated partners aged 24 and 27 have a safe bed for the child and both commit to care. Camp has one place left. Consider three outcomes from that same starting point.

- **Refusal.** One partner wants the shared home but declines pregnancy. The household can continue. Neither the other partner nor a leader can override the refusal. The place stays free.
- **Unsuccessful conception.** Both agree. One passes the 90% roll and the other fails. That uses their attempt for the year. The place stays free. Agreement alone reserves nothing.
- **Simultaneous claims.** Two eligible couples agree and try at the same instant. Suppose the first couple starts a pregnancy at time t. Its reservation immediately fills the last place. The other couple cannot start a pregnancy. Neither couple gains a resident yet.

With only one committed caregiver, the first couple cannot start either. Sharing a roof supplies no commitment by itself. An unsafe bed or a full camp independently prevents a start.

### Pregnancy, birth and recovery

Each stage lasts three settlement days (2,160 simulation seconds). Food and rest needs rise by 5% in stage one, 10% in stage two and 15% in stage three. Limit heavy hauling and dangerous jobs during stage three and the three days of recovery after birth. Offer voluntary help daily and whenever support changes. Supplies and care reduce unmet needs. Prioritize recovery without adding complications.

| Simulation time | Event in the first household |
| --- | --- |
| t | Stage one starts with one reserved place. |
| t+2160 | Stage two starts. Roof damage makes the bed unsafe. Seek safe sleeping space and plan repairs. The place stays reserved and birth remains due at t+6480. |
| t+4320 | Stage three starts. A caregiver becomes unavailable. Seek a willing replacement and replan care. The same reservation and due time hold. |
| t+6480 | Even with both needs unmet, birth converts the reservation into one resident. The newborn is age zero. Support efforts continue and postpartum recovery begins. |
| t+8640 | Postpartum recovery ends. The child is exactly three days old. |

If a partner withdraws consent after initiation or the other parent dies, replan support and keep the reservation and due date. If the pregnant settler dies before birth, release the place and record the loss privately without graphic presentation.

Pause at t+4319. The pregnancy stays in stage two for the entire pause. One simulation second after resuming, stage three begins. Pauses also freeze recovery and age.

Suppose support returns and both partners agree again one year and one day after the first start. A successful attempt at t+9360 brings a sibling at t+15840. The older child is then exactly 9,360 seconds old (13 days), the newborn zero. At t+162000 the older child turns 18 while the younger is still 146,160 seconds old. The younger turns 18 at t+171360. Compare exact birth times to preserve age order even when both display the same whole years.

## Approved recovery and mortality rules

Incapacity gives a settler time to recover. Untreated critical needs or severe injury can cause death after that opportunity. For example, a collapsed adult who receives timely care can recover and resume work. If critical thirst persists untreated through the recovery window, death becomes possible. Turning 65 sets no death date.

## Open decisions and care example

- For a four-year-old, one committed caregiver brings food and water and the other takes over at the safe bed while the first gathers supplies. If the first collapses, the second continues care and seeks relief. If both become unavailable, flag an unmet care need and seek a willing replacement. At six, nearby learning can start while care continues.
- Seek owner decisions before implementing affected rules. Detailed care schedules, safe task lists, exact healthcare modifiers, incapacity recovery duration and the mortality curve remain open. Severe pregnancy complications require separate approval.

## M6 reference points

The [camp clock](https://github.com/DanielssonThomas/Genisis/blob/21b5467d1facc00d5c90803574d6b42105e773a7/Source/Genisis/CampPanel.inl#L142) displays day one at time zero. [Camp setup](https://github.com/DanielssonThomas/Genisis/blob/21b5467d1facc00d5c90803574d6b42105e773a7/Source/Genisis/Storm.h#L149) limits starting rosters to 30 and [personal ties](https://github.com/DanielssonThomas/Genisis/blob/21b5467d1facc00d5c90803574d6b42105e773a7/Source/Genisis/Life.h#L135) use 30 slots. Future growth depends on validated capacity. The [simulation step](https://github.com/DanielssonThomas/Genisis/blob/21b5467d1facc00d5c90803574d6b42105e773a7/Source/Genisis/Storm.h#L449) checks emergencies before shared work, [collapse handling](https://github.com/DanielssonThomas/Genisis/blob/21b5467d1facc00d5c90803574d6b42105e773a7/Source/Genisis/Community.inl#L535) allows recovery and [decision validation](https://github.com/DanielssonThomas/Genisis/blob/21b5467d1facc00d5c90803574d6b42105e773a7/Source/Genisis/Choices.inl#L394) checks the current menu before accepting a choice.
