# Save, restore and replay

**Back up the entire `Saved/Worlds/Camp` directory with the game closed before migration.** For a Windows package look under `Windows/Genisis/Saved`. Keep the original with its build revision. Test on a copy in an isolated profile, restore, inspect the world, save again and reload in a fresh process. [Validation commands](validation.md#current-and-older-saves) exercise disposable camps.

## Checkpoint recovery

F5 requests a manual save. F9 restores a paused manual checkpoint and F10 loads the latest intact daily autosave. Choose the world in Saves when two camps share a seed. A second manual save during a write queues the latest snapshot. Reload waits for outstanding writes while frames continue. Confirm completion before closing. Deleting a world removes its files. Roster presets and experiment settings have separate lifetimes.

1. Find the `World-<GUID>` directory in Camp. [Slots](../Source/Genisis/Storage/Slots.cpp) alternates `Manual/0` and `Manual/1` and rotates `Auto/0` through `Auto/2`. Each series has a binary `current` pointer. [VillageFiles](../Source/Genisis/VillageFiles.h) writes the packed `world.camp`. The manual `Exports-<CRC>-<bytes>/roster.txt` manifest and settler exports belong to that generation. Restore reads the packed state.
2. On a recovery warning, inspect the restored date before saving. A bad compressed payload permits fallback to an earlier intact generation. A readable payload that fails schema or state validation stops the load. Preserve the files and use the matching writer revision to investigate. The legacy unkeyed manual path can read `world.txt` when no manual generation exists.
3. For an invalid profile, repair the indicated `Settler-NNN/SOUL.md` on the copy. Keep exactly one `[offline]` … `[/offline]` pair. Supply `giving`, `forgive` and `social` from 0 to 1, `colour` from −1 to 1 and `consent` as 0 or 1, each once. Invalid entries leave the running world intact. The game preserves existing files and compares them with the saved baseline. Only fields edited on disk since that checkpoint override paused edits. A successful legacy import copies seed profiles to a distinct world identity.

## Camp compatibility

The packed profile envelope is `CampFiles 1`. On the shelter title branch, [Journal.inl](../Source/Genisis/Journal.inl) writes the provisional header `Genisis 2 46 0 0`. Container version 1 implies schema 1. Version 2 accepts schemas 1–46 with both feature flags zero. The reader validates the complete record in a candidate world before replacing play. Changing a header cannot convert the body. The public loader applies [PublicPopulation](../Source/Genisis/Roster.h). See the [roster checks](../Evidence/Roster.md) for historical transport limits.

| Schema | What to check when crossing the boundary |
| --- | --- |
| 1–17 | Preserve recorded resources and construction. Through 16 the original terrain survives resaving. Generation appears in 17. |
| 18–21 | Both Ecology and Construction wrote 18. Exactly one complete interpretation must validate. Check terrain, timber species and site progress. Earlier timber can be unsorted. Group plans persist from 20. Pre-21 huts keep their beds without a sleeping bay. |
| 22–24 | Voluntary households, then section wear, then stable membership. Older rooms keep foundation condition and start dry. Earlier rosters retain their order. |
| 25–29 | Offers and claims, racks, household deliveries, temporary supports and interrupted repairs, then treatment. Older packs have no offers, racks start empty and delivery and care counters start at zero. |
| 30–32 | Supplies keep counts with unknown provenance when sources are missing. Through second 1 coverage includes opening day, later imports start on the next full day boundary. Older homes start without active fires. Original names survive the addition of proposals and former names. |
| 33–37 | Held payments and timber disputes precede birth times, ancestry, care reviews, fertility draws and reserved places, then rescue, death and grief. Earlier adults receive seeded ages 18–45. Missing attempts, deaths and grief start empty. |
| 38–41 | Check professions, ore deposits and bronze work, then the privy and masonry. Earlier homes start without the added fitting and with plain walls. |
| 42–45 | Dated history starts on resume for earlier worlds. Completed attempts can link children to naming discussions from 43. Loading preserves earlier outcomes and cannot enable controlled births. Schema 44 stores currency charter votes and exchange progress. Schema 45 adds deposited bronze, balances and the latest 128 exchange receipts. Earlier worlds start without deposits or units. |
| 46 (local candidate) | Each recorded site keeps its holders, grants with issuer, recipient, rights and expiry, and pending share or transfer with candidate, deadline and individual approvals. Earlier worlds retain builder title and existing beds without additional grants or approvals. |

After reload, a grant ends at its expiry tick. A proposal remains eligible through its deadline while the candidate and all holders still consent and qualify. A transfer preserves unrelated grants. Bed safety and inventory custody still follow their own rules. Replay version 8 compares the final checkpoint using the opening snapshot’s schema.

See the [migration logic](../Source/Genisis/Storage/Migration.inl), [historical writers](../Tools/Integration/Legacy.ps1) and [migration cases](../Tools/Integration/MigrationTest.cpp). The [integration](../Evidence/Integration.md) and [inventory](../Evidence/Inventory.md) reports cover the revisions they measured.

## Replay

[Replay.h](../Source/Genisis/Storage/Replay.h) writes `ClearingReplay 8` and verifies versions 2–8. Versions 2–6 use one decimal mask word per field. Versions 7–8 use one word per 32 slots based on the opening roster. Older tapes retain the supply routing used before version 8 and compatibility rules selected by the opening schema, including recovery, construction and trade. Keep the original verifier for version 1, identified locally as `a16b0e8` and publicly as [9aa0d71](https://github.com/DanielssonThomas/Genisis/commit/9aa0d71).

Record one uninterrupted run with `-RecordRun` and exit normally. Keep the tape private. It contains an opening snapshot, control and waiting flags, weather, accepted choices, explanations and a final checkpoint. Restarting, editing or loading another world breaks that sequence. Autosaves omit the tape and a seed cannot recover external decisions. [Verify the exact export](validation.md#offline-route-and-replay) against a matching build.
