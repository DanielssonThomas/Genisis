# Genisis

Genisis is a settlement simulation you play as an observer. Settlers choose their own work, negotiate over supplies and decide whether to help each other. Follow a builder carrying timber, inspect the house as it takes shape and read the Chronicle to see who agreed to help.

The game runs on Windows in Unreal Engine 5.9.0. You can start with 1–30 adults and play offline without a model or provider account. The [play guide](docs/play.md) covers packages, controls and optional models.

See the [5.9.0 qualification and rollback guide](docs/engine.md) for exact build requirements.

## Start an offline village

Install Unreal Engine 5.9.0 and Visual Studio 2022 with **Game development with C++**, the MSVC v143 x64/x86 tools and a Windows 10 or 11 SDK. Open PowerShell in the folder containing [Genisis.uproject](Genisis.uproject). Build and play from source with the following command.

```powershell
.\Play.cmd -FromSource -GameArgs "-OfflineLock"
```

In **New clearing**, press **2** for eight settlers. Keep **Offline rules** selected and press **Enter**. Press **D** instead for the Classic demo.

In **New clearing**, press **K** to choose two camps. Click a settler and press **F** to follow. Open **Plan** to compare estimated and actual trip times and see how much wood arrived. **Space** pauses or resumes play. Press **.** while paused to advance one step. **K** opens the Chronicle. **F5** saves your camp and **F9** restores a manual checkpoint. Open the Pack page for a selected settler to compare the visible basket or pack with its contents, capacity and fatigue. See the [observer controls](docs/play.md#observer-controls).

Select an adult and scroll down **Plan** after two shared duties. Press **G** to cycle civic questions, **J** to compare charter rules and **V** to request a vote. Settlers can decline and continue voluntary work. After granting work, select a coordinator and request **Survey trails**. A separate stock vote can fund a trail marker from a volunteer's pledge. Choose **Pledge marker** in that volunteer's Plan page before scheduling the party. A volunteer can explain a refusal while caring for someone. Use **Report scarce hares** to share a local observation, then **Rest hare snares** to debate a short hunting limit. See [dissent and game reports](docs/play.md#dissent-and-game-reports), [settlement charters](docs/play.md#settlement-charters) and [trail surveys](docs/play.md#trail-surveys).

## Gameplay gallery

[![Paths connect timber homes around a campfire in a village of 30 settlers.](docs/gallery/village.jpg)](docs/gallery/README.md)

[Follow a settler and inspect the Chronicle](docs/gallery/README.md) · [Capture settings and source revision](docs/gallery/README.md#capture-notes)

## Build and investigate

- [Build the editor](docs/validation.md#build-the-editor), [package the game](docs/validation.md#package-the-game) or [run offline checks](docs/validation.md#offline-regressions).
- [Measure a settlement](docs/validation.md#measuring-a-settlement) and [compare packaged runs](docs/validation.md#packaged-matrix-and-profiles).
- [Recover and migrate saves](docs/saves.md), check [replay compatibility](docs/saves.md#replay) or [verify a recording](docs/validation.md#offline-route-and-replay).
- Trace [simulation decisions](docs/architecture.md), find [art and asset guides](docs/architecture.md#authoring-and-measured-history) and review [design decisions](docs/decisions.md).

[Evidence](Evidence) records results for specific revisions. The [earlier README](https://github.com/DanielssonThomas/Genisis/blob/6c000c2f0234af58dd651715eb06bd7453d57b8f/README.md) preserves milestone procedures, controls and experiments.

Read the [development contract](AGENTS.md) and [Axiom Core v2](AXIOMS.md), pinned from [d15781e31eddd539d9e4401082613640931a6444](https://github.com/DanielssonThomas/Axiom/blob/d15781e31eddd539d9e4401082613640931a6444/core/AXIOMS.md).

## Plans

Follow [current work on GitHub](https://github.com/DanielssonThomas/Genisis/issues). The [Campfire expansion plan](PLAN.md) records the original scope.
