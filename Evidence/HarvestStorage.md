# Harvest and storage validation for #98

## Functional checks

On 31 December 2026 the full `Tools/Check.ps1` suite and the UE 5.9 Development editor build passed on source `5e3d787`. The [validation guide](../docs/validation.md) describes the isolated profiles and command lines.

- The household fixture measured 50 seconds to spoil in damp storage, 63 in heat and 100 under shelter. At a fixed one lot, both one and one million servings required 63 first-deadline projections and one full settlement. A transfer with accrued exposure matched reference stepping across reload.
- The [preservation trials](../docs/decisions.md#2026-12-31--fruit-preservation-and-cellar-storage) measured 336 seconds remaining after smoking and 243 after drying. The [cold storage evaluation](ColdStorage.md) distinguishes observations from illustrative assumptions.
- The rebuilt game passed `-StorageCheck` with 18 historical migrations and zero provider calls. The resumed smoking job paid once. The untreated and smoked deadlines were 110 and 206. Revocation after a disk restore kept private stock intact. At day ten, the 30-person world occupied 140,306 raw bytes and 29,456 packed bytes.
- The council and Pack capture passed at 1920 × 1080. The staged lot showed two smoked Lingonberries, age 0 s, 420 s left, 4.25 s rot and 1.50 s mold. These are display inputs.
- In a fresh offline editor build, a temporary capture driver ran the seed 473 campfire scenario from the ecology fixture at 1920 x 1080. Successive frames showed the cook beside the suspended pot, changing flames and steam. The job consumed the stick and produced one fire-cooked serving. Pack showed one Embercap aged 28 s with 152 s remaining.
- Backslash cycled fertility, moisture, temperature, biome, resources and foundation overlays, then cleared the grid. At the wet shore the ground inspector showed silt, 81% moisture, 25% drainage, weak footing and an unconfirmed deposit. The driver was removed after inspection. No production rendering changes were needed.

## Population comparison

One 180-second sample per policy on each revision using the [30-adult route](Population.md) at 1×. Both runs used the i7-14700K, RTX 4070 SUPER, UE 5.9 and local Q4_K_M qwen3-vl:4b-instruct for model traffic. The first build was `0803cae`. The integrated build was `b36292b`, before the Pack layout and capture-only revision. These samples predate the provider and Classic gardening repair below. They establish the comparison for that revision only. The final portable verifier matched all three integrated recordings at world seconds 402, 402 and 166.

| Build and policy | World s | FPS | Calls / applied | Peak queue age s | Peak RSS MiB | Peak device VRAM MiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| First offline | 180 | 262.36 | 0 / 0 | 0 | 3210 | 4743 |
| Integrated offline | 180 | 194.04 | 0 / 0 | 0 | 3165 | 5106 |
| First continuous | 180 | 119.37 | 33 / 14 | 14.00 | 3035 | 9998 |
| Integrated continuous | 180 | 117.49 | 28 / 15 | 14.00 | 3045 | 10622 |
| First strict | 0 | 119.15 | 41 / 41 | 17.10 | 2955 | 10268 |
| Integrated strict | 1 | 111.44 | 27 / 27 | 63.67 | 2980 | 10615 |

Both local policies exceeded the eight-second queue limit. Continuous participation reached 41.38% of eligible residents. Strict advancement missed the 99% target. The integrated offline sample averaged fewer frames per second, with GPU p95 rising from 4.26 to 6.20 ms. No measured frame exceeded 100 ms. Single samples cannot isolate the cause or establish release performance. Keep the population limit unchanged.

Local capture labels are `Stores98/offline`, `Stores98Local/continuous`, `Stores98Local/strict` and `Stores98Final` for all three integrated policies. Use `Tools/Report.py` with those policy paths to reproduce the comparison from the private captures.

## Farming review follow-up

The new nutrition regression failed on the reviewed build for both provider planting and Classic harvest. After the repair it passed in the portable fixture and a fresh offline UE build with a temporary scenario driver. A farmer with a pending decision kept both drinks. The idle provider-controlled farmer spent one to plant, returned to the decision boundary during growth and harvested at maturity. Classic retained the home harvest without a terrain survey. The test exercised provider scheduling locally without calling a model.
