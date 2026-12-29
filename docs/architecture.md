# Where a settlement decision happens

Follow an offer of timber from a settler's available choices to the other settler's pack. The portable world owns what can happen, the decision service selects a proposal, and the game displays the result. A reply can arrive after the offer expires.

| Question | Start here | What to trace |
| --- | --- | --- |
| Who can act? | [Storm](../Source/Genisis/Storm.h), [roster](../Source/Genisis/Roster.h), [membership](../Source/Genisis/Roster/Membership.inl) | Follow the stable settler ID through membership changes. Historical slots, relationship references and public admission have different purposes. |
| What can this person choose? | [Choices](../Source/Genisis/Choices.inl), [movement](../Source/Genisis/Movement.inl) and [household duties](../Source/Genisis/Households/Duties.inl) | Build choices from observed resources, personal skills, obligations and current needs. Work and travel continue between decisions. A job proposal leaves the recipient free to decline. |
| Who owns the supplies? | [Inventory](../Source/Genisis/Inventory/Operations.inl), [barter](../Source/Genisis/Inventory/Barter.inl) and [construction](../Source/Genisis/Construction/Work.inl) | A held serving still weighs on the giver. Refusal or interruption releases usable payment. A willing worker must gather, carry and deliver the stick. Check both packs at handoff. A plan or household agreement alone moves no stock. |
| Who decides next? | [Council](../Source/Genisis/Council.cpp), [scheduling](../Source/Genisis/Decision/Scheduling.h) and [English checks](../Source/Genisis/Decision/English.h) | Follow a request through actor selection, provider dispatch and validation against the submitted menu and the current world. Trace fallback separately from model commits. |
| What does the observer see? | [StormView](../Source/Genisis/StormView.cpp), [UI](../Source/Genisis/UI) and [Grove](../Source/Genisis/Grove.cpp) | StormView translates input and advances the game. UI reads the inspector and presents commands. Grove draws the world using actual construction progress and carried stock. A missing board on screen with a correct delivery count calls for a rendering check. |
| What survives reload? | [Journal](../Source/Genisis/Journal.inl), [VillageFiles](../Source/Genisis/VillageFiles.h) and [Storage](../Source/Genisis/Storage) | Journal defines the portable snapshot. VillageFiles coordinates profiles, world selection and exports. Storage commits generations and verifies recordings. Follow the [save boundaries](saves.md) before changing any persistent state. |

For a construction change, preserve the IDs and order in [Shelters.txt](../Config/Shelters.txt). The columns give ID, sticks, stone, fibre, capacity, footprint in metres, protection, comfort and taste tag. Check finite values, positive room capacity and the opening six-unit timber assumption. Follow site reservations through delivery, interruption and release. A furnished bed and safe occupancy are separate checks.

## Decision timing and privacy

Launch with `-OfflineLock` for deterministic rules and zero in-game discovery. Offline rules can run the entire camp. A selected model receives one actor's observations, nearby names and relative locations, needs, skills, pack, available actions, memories and relevant conversations. A bounded SOUL excerpt can enter that prompt. A connected provider receives those details and consumes account quota. Inspect [personality evidence](../Evidence/Personality.md) and [inference evidence](../Evidence/Inference.md) for the original experiments.

Settlers see a forward half-circle out to 26 metres. Trees and homes block sight. Witnesses may approach a conversation but hear only lines after joining. The local English check retries once after stripping enclosing backticks, keeps valid lines, drops invalid impressions and substitutes short fallback speech. An explanation grants no materials, permission or private knowledge. Check the actor, serial, snapshot, target, costs and consent again at application time. Superseded work can finish on a worker after cancellation.

- **Continuous.** A tactical turn takes priority, followed by threats, requests, reconsideration and rotating routine work. A shared predator sighting can use one witness while others continue. A personal emergency can interrupt a job. The 30-second reconsideration cooldown uses simulation time. Outside encounters, pacing can hold the clock after eight simulation seconds when everyone waits. Opening dialogue can hold it earlier. During a tactical wait, the participants stay in place while needs and unrelated work advance. The eight-world-second encounter limit is a study setting only.
- **Wall time.** Unsent continuous work can fall back after eight wall seconds outside ordinary dialogue. Once dispatched, local Ollama, Hermes and ChatGPT requests have 12, 150 and 100 wall seconds respectively. Encounters use these same queue and provider deadlines. Count queue time separately from inference. A cancelled worker still occupies its slot until it returns.
- **Strict.** Pending choices hold the simulation boundary and failed requests retry. Keep each witness's choice. Switching to offline rules invalidates outstanding requests. Local generation and tactical turns are sequential. ChatGPT can have one to four requests in flight, spaced by at least 250 ms and applied in dispatch order. Remote errors pause new starts.

Use [validation](validation.md) to compare a portable fixture with the game. A portable pass establishes the tested rules. Follow up in the editor for input, real disk operations, rendering and actual transport.

### Provider boundaries

The official Windows launcher checks loopback even in check-only mode. Pass `-GameArgs "-OfflineLock"` to force offline rules inside the game. Use the [standalone offscreen procedure](validation.md#offline-route-and-replay) to skip that launcher probe.

Ollama uses status, tags and generate on `127.0.0.1:11434`. Each generation checks cloud-disabled status and the installed local ID. WinHTTP connects directly without proxy, redirects, cookies or automatic login. One local worker handles a single model with an 8,192-token context and requests unloading after generation. Hermes GGUF uses the configured local llama-server for one request. ChatGPT uses an authenticated Codex session with fresh context per request. Preserve exact model IDs and the provider shown in the log. Review synthetic responses with [DecisionTest](../Tools/DecisionTest.cpp). Process isolation and live account behavior need separate evidence.

## Authoring and measured history

Use the feature maintainer's guide before editing scenes or regenerating assets. Keep editable sources with the art and compare imported, cooked results under matching conditions.

| Authoring source | Prior review |
| --- | --- |
| [Architecture and workshop recovery](../Art/Architecture/README.md) | [Occupied homes and construction](../Evidence/Construction-4.md) |
| [Lakeside originals and generation](../Art/Lakeside/README.md) | [Approved first milestone](../Evidence/M1-Recovery.md), [terrain correction](../Evidence/Lakeside-Correction.md), [stage comparison](../Evidence/Craft/Stages.md) |
| [Motion editing and regeneration](../Art/Motion/README.md) | [Activity coverage](../Evidence/Motion-coverage.csv), [motion measurements](../Evidence/Motion-3.md) |
| [Protected wildlife inventory](../Art/Wildlife/README.md) | [Approved cast](../Evidence/Wildlife-lessons.md), [verification](../Evidence/Wildlife-3.2.md) |

Use the [project contract](../AGENTS.md) and [Axiom Core v2](../AXIOMS.md) at the [upstream pin](https://github.com/DanielssonThomas/Axiom/blob/d15781e31eddd539d9e4401082613640931a6444/core/AXIOMS.md). [Current issues](https://github.com/DanielssonThomas/Genisis/issues) track work. [PLAN](../PLAN.md) records the Campfire expansion. [Evidence](../Evidence) preserves the conditions and limits of each investigation. Compare the report's revision, mode and hardware with your target before using a number. For older [architecture](../Evidence/Architecture.md) and [interface](../Evidence/Interface.md) reports, the local hashes `784ef7d`, `a16b0e8` and `568b562` correspond to public `16fd6d0`, `9aa0d71` and `d50bd30` respectively. Find the original setup, retired review procedures and screenshots described in the [pinned README](https://github.com/DanielssonThomas/Genisis/blob/6fe00ee527f9003c154ae16fd8d57493cb7751cb/README.md#setup-record).
