# Genisis

Genisis is an offline-first wilderness settlement simulation in Unreal Engine 5.7. Watch the settlers face their first storm, inspect their plans and follow the history of the village.

## Measuring a settlement

[Architecture and authoring](docs/architecture.md) · [Build, checks and benchmarks](docs/validation.md) · [Saves, migration and replay](docs/saves.md)

For the 30-adult population comparison, build GenisisEditor and start the cloud-disabled loopback server under [Local decisions](#local-decisions). Run these commands in PowerShell 7 from the project root on an idle machine. Use a fresh label per repetition. Supply `-Policy offline` to run without a server or `-Speed 5` for accelerated diagnostics.

    ./Tools/Route.ps1 population -Label M6
    & 'C:/Program Files/Epic Games/UE_5.7/Engine/Binaries/ThirdParty/Python3/Win64/python.exe' -B Tools/Report.py M6/offline M6/continuous M6/strict

Each editor process runs one policy in order, offline rules, continuous local decisions and strict local waits. The harness checks the first eligible installed model against the game log. Keep the files together in `Saved/Routes/M6`. The report separates dispatches, decoded replies, validated model decisions and all decisions. `queue_age_s` in the report is the longest wait in wall seconds, including time in flight and waits that end between draws. `eligible` counts distinct adults reaching a controlled decision boundary, including pending choices at entry. `participants` counts those with a validated choice during measurement. `participation_pct` divides participants by eligible adults. `NA` marks missing evidence or a percentage with no eligible adults. Older captures retain their original age samples. See [population evidence and growth gates](Evidence/Population.md) for units, sampling windows and stop conditions.

The current simulation supports 1–30 adults. Run `./Tools/Release/Population.ps1` for the portable cap probes, step timings and deterministic reload checks. Add `-Calls 86400` for longer histories. Larger requests are reported as unsupported. The portable roster fixture checks stable membership, guide assignments, decisions and replay past slot 32. Run it through `./Tools/Check.ps1`. See [roster compatibility](Evidence/Roster.md).

Build GenisisEditor and run `./Tools/Release/Capture.ps1 -Label Town1 -Scene Town -Rate 1 -Tier 2 -Board` from the project root. Add `-Game "$pwd/Saved/Package/Windows/Genisis/Binaries/Win64/Genisis.exe"` to measure a fresh Development package. Use a new label for each run. **Early**, **Building** and **Town** start from 260, 929 and 6,400 natural rule steps. The first uses eight adults on seed 473. The others use thirty on seed 44. Choose **Close**, **Village**, **Overview** or **Travel** with `-Camera` and 1, 5 or 25 with `-Rate`. Tiers 0–3 run from Low to Ultra. Omit `-Board` without NVIDIA tools.

Use Python 3 to run `Tools/Release/FrameReport.py Saved/Release/Town1/frames.csv`. The real-time 1080p run uses a private profile and defaults to offline decisions. The warmup includes scene creation and a paused settling period. Frame percentiles exclude both. The report separates rendered intervals, simulation steps and world seconds. A discussion or an encounter can hold world time. The optional `-Local` switch requires a running, cloud-disabled Ollama with the documented local Qwen model. It activates the ordinary decision provider for that run only.

## Building a home

The first title request sets the 20-second reply window for all approvals. **Home** shows the deadline. Declining clears that proposal. If time runs out, holders can start again. Every holder and the recipient must still be present in the community and willing when the change takes effect. A visiting cook with use rights can cook at the hearth with their own food and sticks. The rack stays under its custodian’s control.

Open **Home** to see who holds the site title. A builder starts with sole title. **Invite** promises a bed subject to safety and capacity. Nearby local decision makers can offer **share-title** to add a holder or **transfer-title** to replace the holders. The recipient must accept each offer. Every holder must approve the same change. A suffix such as **share-title-1** identifies the original builder’s site by person number. **grant-passage**, **grant-use**, **grant-alteration** and **grant-extraction** grant separate permissions. After a transfer, the original builder needs **grant-alteration** to resume construction or repairs. Interrupted fittings return reserved materials to the builder's pack. Pack contents and bed assignments stay with their existing custodians. This development branch holds agreements in memory pending save integration.

Start a new clearing with **Offline rules**. Use **F** to follow a settler and **Z** to cycle overlapping objects. Stakes mark a reserved lot. Click the stakes, stockpile or building and use **Next** for additional details. The site panel distinguishes timber on the pile, boards in use and extra fittings. The **Pack** tab shows carried species and what an upgrade has set aside.

The site inspector names the preferred wood for each course and any substitute. Builders use what they can gather. Draining and compacting marginal ground takes extra work. A partially covered structure can shed some rain before it offers a bed. A failed support, wall or roof forces sleepers out of the affected room. A failing shared foundation closes both rooms. Guests keep their invitations. The owner walks to the damaged room’s doorway and spends the listed **Repair** cost after 12 seconds of work to prop it up. Temporary cover keeps some rain off the worker while beds stay closed. A second payment and 24 more seconds of work reopen the room. Ordinary cracks take one payment and 24 seconds. Follow the repair in the Chronicle. Open **Body** to see how cover, wet clothing and temperature affect the resident.

Click a dwelling to see **Beds** and the names of residents assigned there. Open a settler’s **Home** tab to see where they can sleep. Each finished, safe, dry home reserves one place for its owner and can host a guest if the shelter has a second bed. A helper can earn first use for 30 seconds. Flooding suspends access until the water recedes. The panels show outstanding promises separately while a bed is unavailable.

A full gabled hut with an installed roll can add one sleeping bay. A willing timber builder needs visible wood, a nearby unhoused neighbour in sight and clear, stable ground beside the hut. Offline builders decide when to start. Local decision makers can choose **extend**. Follow the builder from the shared pile to the second doorway. Click the site for the bay phase and loose boards. The original beds stay in use while six boards are fitted. After inspection a new guest can accept an invitation. Flooding or cracks close the bay until the water recedes or the builder repairs the hut.

A builder who knows **Shaped stone** can walk to a completed home's doorway and dress two free stones with a stone or bronze axe in 12 seconds. Fitting the block takes one free stick and 24 seconds. Offline builders use spare supplies automatically. Local decision makers can choose **dress-stone** and **fit-masonry**. Follow the block in **Pack** and click the site for the result. The stone skirt cuts main room wear by 45%. A free bronze axe reduces shoring to 8 seconds and restoration to 16 seconds in either room.

Click a completed home to compare the foundation, frame, walls and roof in each room. **Weathering** shows the highest damp, mold and rot levels in that room. Poor drainage keeps the foundations wet after rain, and prolonged damp encourages mold and decay. A leaking roof soaks the people sleeping beneath it. Watch their **Body** tab as they dry out. Builders brace damaged sections and seal leaks with the sticks listed under **Repair**.

Run `./Tools/Construction/Capture.ps1 -label Bay14Live -mode ExtensionRun -n 4` after building the Editor to watch a surveyed, occupied hut expand offline. The fixture starts with a household and an accepted plan. The simulation owns gathering, carrying and building. It reloads during the first delivery. For the staged visual check, run `./Tools/Construction/Capture.ps1 -label Bay14 -mode ExtensionStudy -n 1` from the project root after building the Editor. This fixture supplies boards at each shortage and checks save reload at the wall stage. The portable construction fixture covers actual cutting, carriage, delivery and invitations.

A bedroll improves fatigue recovery for sleepers assigned to that home. Cooking uses one provision and one stick when the resident starts a meal. The cook walks home to the hearth. A missing hearth or unsafe room interrupts the meal.

A collapsed worker releases reserved work. The assignment is uncovered. After recovery the worker checks the original target again if the planner has left it open. Open **Body** to see seconds until recovery and household care received. An idle, willing household partner who can see the patient within three metres can spend up to four work seconds on care. Each second replaces one second of rest and reduces the injury penalty on waking by one point for a wounded patient. A controlled partner can choose **first-aid** once to volunteer for a short shift. Interrupted treatment keeps its progress. Without help, recovery still takes up to 18 seconds.

Click a finished home to check **Privy** and **Owner cover**. Builders who know **Shaped stone** and **Joinery** can spend two sticks and one stone to install a privy at home. Offline builders can choose it themselves. Local decisions can choose **make-privy**. Keep the house centre more than 3.47 m from the spring, allowing a 2.32 m house radius and the 1.15 m collection ring. Floods, fire and unsafe rooms close the fixture. At each 720-second day boundary, each assigned resident at home who ate an identified serving uses one fibre from their own pack for dry cover. Restock with reeds. Uncontained waste in the spring area contaminates the source until the next clear daily check and breaks the stable supply streak, even when residents drink rainwater. Click the water source to check **Waste**. Boil affected drinks at the hearth.

Click a storage rack to inspect its contents. It holds six units in any mix of stone, fibre and sticks. At home the resident can use **store** and **withdraw** in local decisions. The target selects stone (2), fibre (3) or sticks (4). Each action moves one unit. If the home collapses, the resident recovers stone and fibre and the wood returns to the salvage pile.

A cooking or boiling hearth can ignite a stick on the outside rack through a cracked, dry wall. Click the site or rack to check the risk. Removing the sticks, repairing the wall or waiting for rain prevents ignition. The cook warns neighbours and people leave both rooms. A resident at the entrance can spend one free bucket of water from outside before the roof catches. Once the roof burns, everyone stays clear. Flames can reach the dry sleeping bay. Follow the fire number in the Chronicle through evacuation, damage and paid repairs.

In the controlled family check, open **Body** to see stage, due second, reserved place, light duties and requests for shelter or help. Both adult household partners must agree to each attempt and commit to care. They need a safe spare bed and room within the 30-person limit. Each gets one fertility draw per 12-day year. Editing a profile or rerolling it with V preserves earlier attempts. While parents discuss a child’s name, profile edits and rerolls keep the child listed as **Pending Name**. If the home becomes unsafe, a nearby volunteer can offer shelter while the original partner continues care. Food and fatigue rise by 5%, 10% and 15% across three 3-day stages. Heavy work stops at stage three and resumes after three days of recovery. The pregnancy check leaves the place pending on day nine. A separate offline birth check converts each reserved place into one child at the due second. Care and bed searches start immediately, including while a name is pending. Open **Body** to compare birth times, permanent IDs, earlier names, birth parents and current caregivers. Parents can object to unsafe assignments in **Events**. Ordinary play keeps growth disabled at the existing 30-person limit pending fresh capacity evidence. Run `./Tools/Check.ps1` for the portable checks or launch a rebuilt editor with `-VillageCheck -OfflineLock` for the disk checkpoint.

Open **Body** during collapse to check the recovery timer. Exhaustion alone resolves with rest. If hunger or thirst stays above 1.18 or a second wound received before the first heals goes untreated after recovery, the settlement has 18 more seconds to help. A willing household partner can use **first-aid** to dress a wound or spend available water or food. Each birthday from 65 brings a seeded annual risk that starts at 1%, doubles every five years and levels off at 80%.

Check **Events** for the death and **Body** for the rescue countdown or the name and cause of a loss. A nearby awake witness can tell others within three metres. Relatives and household partners who learn the news may pause to mourn during the next 180 seconds when urgent needs and assigned work allow. The camp retains each permanent ID and family link, including the last resident. Run `-VillageCheck -OfflineLock` for the disk test.

In the **Body** inspector, check age in years and seconds since the last birthday. Controlled cohorts also show birth parents by permanent ID, generation, the current caregiver and shortages of beds, supervision, food or water. One year takes twelve 720-second days. Care visits occur every 180 simulation seconds from birth and on urgent needs. A willing adult brings actual food and water and looks for a safe guest bed. From six, a nearby child can watch rope making, gardening and lean-to construction. At thirteen a supervised learner can also carry one light bundle. Independent decisions and adult work open at eighteen. An adult who missed the lean-to demonstration can learn from a nearby builder through the usual **Y** lesson. Once the lesson succeeds, they can survey and claim a suitable home site. Only the controlled fixture admits children. Ordinary worlds still start with adults and keep the 30-person limit. Run `./Tools/Check.ps1` for the offline cohort and replay checks. Launch the rebuilt editor with `-VillageCheck -OfflineLock` to test the disk checkpoint.

The current camp format is **45**. Format 45 saves deposited bronze, individual balances and the latest 128 exchange receipts. Format 44 preserves charter votes and completed barter progress. Older camps have no deposited metal or spendable units. Earlier recordings retain their original trade rules. Format 43 links a completed attempt to a permanent child ID and a naming discussion. Earlier attempts keep their saved status. A save cannot enable controlled births. Format 42 saves dated discoveries, completed jobs, smelts, age transitions and each loss and recovery. Earlier saves begin recording evidence when play resumes. Earlier recordings still compare against their original camp format. Format 41 saves dressed blocks, fitted masonry and unfinished masonry jobs. Earlier camps start with plain walls and earlier recordings keep their original repair times. Format 40 adds a privy slot. Earlier homes load without one and earlier recordings keep their original water and building rules. Format 37 saves the rescue countdown, wound treatment, death time and cause, who learned of the death and each relative’s period of grief. Earlier camps start without recorded deaths or grief. Older replay tapes keep their original recovery rules. Format 36 saves both fertility draws, the parents’ permanent IDs, the attempt time, support plan and reserved place. Earlier camps start with no attempts. Format 35 records birth instants, parent IDs, generation and care reviews. Older residents start at a seeded age of 18–45 when the camp loads. Format 34 records timber disputes. Format 33 records held payments and the worker gathering timber. Earlier camps start without priced work. Format 32 saves family names, earlier identities and each householdâ€™s naming proposals. Existing settlers keep their original names when older camps load. Format 31 saves active fires and their repair history. Earlier camps start without fires. Format 30 records food identity, bucket sources, finite spring stock, in-progress meals and daily coverage. Older supplies keep their counts with unknown provenance. An opening roster through second 1 counts from day one. Later migrations start coverage on the next full day. Format 29 introduced care during recovery. Earlier camps start with zero seconds of treatment. Format 28 added repairs. Each room keeps its temporary supports and the builderâ€™s interrupted work. Format 27 added household duties. Each household keeps its completed delivery count. Older agreements start with zero deliveries. Format 26 added racks. Earlier racks start empty. Format 25 introduced offers. Pack supplies, shared offers and their claims survive reload. Existing packs start without offers. [Inventory checks](Evidence/Inventory.md) track who owns each handoff. Format 24 introduced stable membership. Each settler keeps a permanent place in the campâ€™s history. The reader migrates earlier rosters in their original order. Format 22 added voluntary households. Format 23 saves each roomâ€™s condition, moisture, mold and rot. Earlier homes retain their recorded condition at the foundation and start with dry sections. Keep an original copy before saving a migrated world. The reader distinguishes both historical versions of format 18 and preserves terrain generation, construction progress and recorded resources. Huts built before format 21 start with their original beds and no sleeping bay. Timber carried before species were recorded is shown as unsorted. See [integration and migration checks](Evidence/Integration.md).

## Ecology and survival

In campfire worlds, when there aren’t enough drinks at the spring or servings at the berry patch, the thirstiest or hungriest settler within 1.15 metres gets priority. Settlers carrying their own supply use it first. When a settler loses ground on an early trip for food or water, they look for a clear detour around obstacles before the need becomes urgent. Replay format 8 records these trips. Earlier recordings use the original routes.

Use **Trees** in New clearing to cycle sparse, normal and dense woodland. You can also launch with `-WoodlandDensity=1.25` for custom density between 0.35 and 1.65. This affects new worlds. Existing saves keep their generation and density.

Click revealed open ground or **Left Shift + click** below an object to inspect soil, flood risk, planting, foundations, geology and temperature. Click a standing tree for its timber properties and available units. Select a person and open **Body** to compare air temperature, felt temperature, cover and fire warmth. Press **Esc** to dismiss the inspector. Settlers make their own decisions. The classic demo and the historical lakeside scene retain their original resource rules.

[Ecology notes and checks](Evidence/Ecology.md) · [Local interactive review](Saved/Ecology/Review.html) · [Craft 3D handover](Evidence/Craft/Ecology.md)

## Collective plans

In a new offline camp, residents may endorse someone whose proposal they heard and adopted. Generosity, willingness to help and anger toward the speaker influence the vote. An elected leader can coordinate a timber search among residents who volunteered to look for wood. Other jobs keep their own targets. For a reproducible example, start a 30-adult forest camp with seed 5 and standard varied profiles. Advance through the meeting and pause at the first second.

During play a leader who needs to scout can ask up to four visible neighbours to join. Another proposal can follow after the crew finishes and a minute has passed since the previous offer. With models selected, a single party choice names the team and its job. A provider receives the planner's observations and visible roster. Each worker weighs the proposal locally. Open **K → Events** to follow offers, replies and interruptions, or select a worker to view their goal. Everyone returns to individual decisions when the team finishes. **F9** or **F10** can resume a saved assignment in a rules-only world without further model calls.

After the meeting, the elected leader can propose a shared goal. A plan records one assignment per member, its priority, start second and target. Workers check the target again when work starts. A lost tree or flooded destination cancels that assignment. Reloading a camp restores the remaining schedule. Members consider consent, reserves, trust, skills and prior commitments. A refusal preserves current work. A routine counteroffer can delay a start by ten seconds. An emergency takes precedence and the worker checks the same target before resuming.

## Campfire worlds

Run `.\Play.cmd -FromSource` to use these changes when an older Windows package is installed. See the [expansion plan](PLAN.md) and [development contract](AGENTS.md).

**World** previews the selected forecast without advancing time. Click the seed, type a number and press Enter. Shuffle uses R. Use 1, 2 or 3 for 1, 8 or 30 settlers and the minus and plus buttons for individual changes. Scroll the portrait strip or select **Edit roster**. In setup, Tab and Shift+Tab move between controls and Space activates the focused control. Use arrows, Enter and Esc in dropdowns. The launch option `-UIScale=1.1` enlarges the interface within the viewport limits.

**Roster** searches by name. Brackets change settlers, L locks a profile and V rerolls an unlocked one. Use the steppers or drag the attribute and personality bars. Click a number and type a value, then press Enter. The starting cap comes from the simulation. Click a home preference to cycle forward or right-click to go back. Profile edits apply immediately.

**SOUL.md** opens the selected settler’s file in the game. Use normal text selection, clipboard and undo shortcuts. Expand **Offline settings** to edit the five rule values. **Save and apply** validates the draft and checks for external changes before replacing the file. On conflict, copy your draft before reloading. The model introduction ends before the offline block and includes at most 240 UTF-8 bytes, stopping before a split character. Hover over the byte count to inspect the excerpt. The complete file stays on disk. A new simulation checks the files again at start.

Open **Inner thought** and click a row to expand it. Continue and Previous page through longer entries. In the Chronicle, green marks commitments, amber indicates hesitation or a counterproposal, and red marks refusal or inability to help.

Open **Tech tree** in a settler's inspector. Hover a node to see who knows it and what it requires. A joiner and a stoneworker can design a raised cabin together. Only participants learn the design. A stone axe improves gathering. Buckets carry two drinks. Barrels hold five servings and extend storage from 600 to 1,800 simulation seconds. Stored food eaten directly in the last 120 seconds gives half nourishment. Spoiled food is discarded. Farmers with water tend a garden at home automatically. The Pack tab shows supplies and remaining shelf life.

Open **Pack** in a new ecology camp to compare daily protein by group, safe drinks, time spent on supplies and yesterday's coverage. Farmers with a bucket can catch rain near a finished home and use water to grow pulses and roots. One harvest takes a drink. Each harvest needs 600 seconds before the next. If a flooded spring fills a bucket, a settler who knows Fire can boil a drink at a working hearth with one stick. Carrying and gifting a serving keep its origin. Eating it credits the recipient.

The [daily checks](Evidence/Capabilities.md) combine 8 g from one group with a second group, a safe drink and closing hunger and thirst below 0.96. A surplus day requires coverage, more garden servings and water collected than consumed, and a remaining serving and drink. The streak resets after a shortfall. Supply work counts seconds spent eating, drinking or travelling for supplies plus collection and garden labor at home.

Click **World status** at bottom left to pause. Close with Esc or × to restore the previous speed, including pause. Hover over a day or press Left and Right for local and ChatGPT totals over the last 14 world days. Scroll the lifetime settler ranking with the wheel, Up and Down or Page Up and Page Down. Usage belongs to the saved world and includes reported input and output tokens. Older worlds begin tracking on their next model call. ChatGPT cost appears only if the provider reports USD charges for every subscription response. Missing charges are never estimated from token counts.

Open **World status** and choose **Age history**. Scroll with the wheel, arrows or Page Up and Page Down. Each world day lasts 720 simulation seconds. The Stone Age begins when the camp opens. The first job completed with a learned stone axe has its own entry. Two fresh smelts, completed bronze axe work and four consecutive stable days establish the Bronze Age. The chart keeps counting Bronze time during a shortage. It tracks supply interruptions separately from loss of living smelters or enough ore for another batch and loss of all carried bronze axes.

**Camp goal** in **World status** shows what the settlement needs next. Water comes first if anyone reaches 96% thirst or lacks a known or visible usable route to water. Food follows the same rule for hunger and access, and a settler can spot an empty crop. A carried serving only covers a shortfall temporarily. Once everyone has access to both, the goal shifts to dry beds and then maintaining supplies. Seeing the goal teaches nobody a location or technique.

The progress bars show unique techniques and fully satisfied settlers. Satisfaction requires hunger and thirst below 20%, sleep that reduced fatigue below 16%, fatigue still below 45%, and no injury, collapse, wound, movement penalty, shivering or soaked clothes. Open **World tree** on the left and hover over any technique for its owners and prerequisites.

**F8 → Activity → View model log** shows 100 recent errors and cancellations with settler, simulation time, provider and elapsed seconds. **Logs folder** opens the Unreal logs. Search for `Model diagnostic`. Cancellations reflect a changed situation and do not increment the error counter. Diagnostics omit prompts and generated dialogue.

A settler keeps working or walking until completion, failure or a change that warrants a choice. Seeing a nearby predator, discovering needed water or food, finding every step blocked by terrain, or witnessing a promise being broken can prompt a continue/stop decision. A 30-second simulation cooldown limits repeated prompts. Tactical encounters take priority. In continuous play, a visible threat jumps ahead of routine work at the next free provider slot. When several settlers see the same nearby predator, one observer considers whether to stop. The others keep their own tasks and can still respond to personal needs, requests and combat. Routine choices resume in rotating order. Other settlers keep working while a request stalls. If everyone is waiting, the clock holds after eight simulation seconds. Strict mode waits immediately and keeps individual choices.

Heat from the central fire falls off with distance and reaches 4.5 metres. Settlers can observe cold and wetness and choose to return to camp. Their prompts contain no explanation of the effect.

Campfire exploration permanently clears fog. Animals roam, forage, seek water and rest. Hares flee or become livestock when a trapper has a stick and fibre. Deer graze, drink, rest and flee people and bears. They cannot be trapped. Click an animal to inspect it, press **Z** to cycle overlapping targets and **F** to follow. The [approved wildlife](Evidence/Wildlife-lessons.md) is frozen. See the [protected inventory](Art/Wildlife/README.md) and [verification record](Evidence/Wildlife-3.2.md). Boars defend their territory and hungry bears charge. Threats and fights between angry settlers hold the world clock. Watch the encounter panel for each participant's turn and the outcome. A nearby helper may cover the settler or distract an animal. Offline rules choose actions when models are disabled or fall back. The clock resumes automatically after resolution. **Space** pauses or resumes playback. Wounds interrupt work and nearby helpers may intervene. Serious untreated wounds can now prove fatal.

Use **Enter** to start a new world. **D** keeps the original First Storm demo. A solo settler skips the meeting. In larger camps the meeting opens as a group chat. Speakers are drawn at random with priority for those who have spoken least. Use one @Name for a direct request, or no tags for the whole meeting. A question can follow an introductory sentence. The recipient gets the next eligible turn and can accept or decline. Direct questions require a spoken response from the model. If the model fails validation after a retry, continuous play can proceed with a clearly marked missing reply. Select the linked question in Inner thought to return to the conversation. Click a Reply to excerpt to find its original message and Latest to return to the conversation. New rosters use 96 names, with no duplicates. The opening meeting holds the clock. In continuous play, bystanders can keep moving while a conversation waits for a reply. The camera returns to the previous view after the last line unless you drag away. **K** opens Events, Meetings and Group chats. Messages read from top to bottom. After the meeting, each discussion starts with a query, a travel invitation or an order. The model chooses an action and writes its own dialogue. English rules check common claims about items, surroundings, bearings and work against game state. These checks cannot catch every possible invention. A failed check prompts one retry, then suppresses the invalid line. Orders exclude people already doing the requested work. A character can decline without losing their current task. The chat log records the goal and outcome.

Queries cover wood, water and food. A respondent who knows a location can give a distance and compass bearing or offer to lead. Accepting a guide starts a physical journey. Guides slow down for stragglers and stop if a route becomes unsafe or a destination is lost. Travel invitations can include a second guest who makes their own choice. Accepted orders switch the recipient to gathering wood, drinking, foraging or scouting. Active journeys and pending requests are saved with the world.

The opening meeting has one required decision, **Delegate work**. A settler proposes a task for the group or a named person. Each speaker confirms a first job during the meeting, accepting a proposal or choosing another job. They can gather wood for homes, seek water or food, or scout. Direct addresses get priority. There are at most two extra replies across the whole meeting. When everyone has committed, work begins. A settler who cannot see the needed resource sets out to search.

Leadership is optional. A settler can abstain, vote, claim leadership or nominate someone else as monarch. Each person has one final endorsement. The candidate with the most endorsements wins, with no leader on a tie. A majority of crown endorsements among the winner's supporters makes them monarch. A sole uncontested claim produces a self-declared leader. Leadership is social context and grants no power to override a job choice.

Profiles use full names. Use first names in conversation. Speakers see recent lines, reply counts and excerpts of earlier remarks they heard. The game filters similar wording. Open a settler's **Inner thought** tab for their saved decision history. Pick **Opinion changes** to see trust changes with the affected person, signed amount and explanation. Select a quoted message to open it in the Chronicle. A meeting impression requires a prior spoken contribution and an explanation. The quote is the speaker's most recent contribution heard at the time. Saved history starts with this version. Existing saves have no record of earlier private thoughts. Floating trust changes show how a settler's opinion of the named person changed.

Each settler sees a 180-degree semicircle extending 26 metres. Tree trunks and shelters block sight. Visible people are sorted by distance. The closest visible people within two metres are marked as adjacent. The model receives object labels and relative coordinates, and can turn or travel. Eligible bystanders within 12 metres of a chat starter who see either speaker can ignore the discussion or walk over during dialogue. They must get within 3 metres of the group to join and hear only subsequent lines.

Setup waits for discovery. Click the provider name to choose offline rules, local Ollama, Hermes GGUF or a connected ChatGPT model. Use **Refresh** or **F8 → Model → Discover models** to scan again. The fit estimate uses the discovered variant size plus allowances for an 8K context and runtime. It compares one model against the available local memory budget on the game adapter. Actual cache requirements and the inference device can differ. Hermes uses Node.js and the installed llama-server under %LOCALAPPDATA%/hermes/tools. Set GENISIS_HERMES_MODELS to override D:/Hermes/models and GENISIS_LLAMA_SERVER to select a specific executable. Each Hermes request loads the selected file on loopback and stops the server after generation. Discovery tries to start a stopped Ollama server on loopback with cloud access disabled for the lifetime of the game. If an existing server allows cloud access, restart it as described under Local decisions. The default rules use scripted speech. Selecting a model defaults to continuous scheduling. Settlers finish walking before requesting their next choice. Interruptions such as direct conversations or urgent needs supersede the pending choice. Three bouncing dots indicate an active generation. Activity icons fade out after 3.2 seconds. Characters steer around tree trunks, shelters, the fire and other people. After four blocked attempts a settler can cross a crowd to an open spot, with solid obstacles still enforced. Trees avoid the lake, river and seasonal flood zone. A low-needs warning can prompt a choice to continue or stop. Critical needs still interrupt work.

In World setup, click **ChatGPT: sequential** to cycle through limits of one to four simultaneous ChatGPT requests. Local models and tactical turns run sequentially. The game spaces parallel starts by at least 250 ms, applies replies in dispatch order and pauses new requests on remote errors. Experiment presets store this limit. Loading F7 during play preserves the limit chosen at setup. ChatGPT via Codex uses the connected account and plan quota. Choosing an online model sends individual prompts, including character details, local observations and relevant chat history, to the provider. Each request starts with fresh context. Keep offline rules selected for play without model calls.

**M** toggles local speech in play. The voice runtime uses Config/Voice.py and can be set up with Tools/InstallVoice.ps1. Each character has a stable voice identifier in the save. Only spoken messages are read aloud.

**Esc** closes the current panel, then opens the pause menu with save and exit options. In **Saves**, search by landscape, seed or world ID. F9 and F10 restore the selected manual or automatic checkpoint. F6 and F7 save or load a separate roster preset. Confirm deletion only if you intend to remove the world's files.

## Playing the Windows build

[Start an offline settlement and learn the Windows controls](docs/play.md).

1. Double-click **Play.cmd**. From Git Bash on Windows, run `./start.sh`.
2. Press **D** to start First Storm with eight settlers on seed 731. For a fresh world choose **1**, **2** or **3** for 1, 8 or 30 settlers, optionally change the biome with **B**, then press **Enter**.
3. Drag with the middle mouse button or use the arrow keys to pan, scroll to zoom, **Space** to pause and **F1** for controls. Click a settler to inspect them.

**With a Windows package** the launcher runs `Saved/Package/Windows/Genisis.exe` directly. Keep the entire package together. No Unreal Editor installation is needed.

To make a Windows archive after building the Editor, use `./Tools/Package.ps1` from a clean checkout. Use `-Archive` with a new folder name under `Saved` for another build. The [build notes](Evidence/Integration.md#reproduce) describe the contents and verification.

**From a fresh clone** install Unreal Engine 5.7 and Visual Studio 2022 with Game development with C++ and the Windows SDK. The launcher builds GenisisEditor and runs the project in standalone game mode. The first build and shader compilation can take several minutes. Use `.\Play.cmd -FromSource` in PowerShell to play code changes when an older package is present.

**Local AI is optional.** The launcher checks Ollama on loopback. The game scans automatically and defaults to offline rules. Pass `-GameArgs "-OfflineLock"` to skip in-game discovery and force rules. Use `.\Play.cmd -CheckOnly` to check availability without launching or building. See [Local decisions](#local-decisions) to opt in. Both memory experiments are disabled by default.

### Observer controls

The two floating controls keep the camp and clock in view. Open **Village** for people, weather or saves. **Chronicle** opens the log. **?** or **F1** shows the controls. Click an animal, resource, dropped timber, building or campfire to see its current details. Click a settler for their plan or open **Pack** to track carried supplies, tools, food freshness, water and timber deliveries as they change. Open **Body → Clothing** and choose **Summer**, **Winter** or **No clothing**. Each settler keeps their choice when you save and reload. Older saves start in Summer. In ecology worlds, clothing also affects warmth and exposure. Hover shortened text to read it in full or choose **Follow** to keep the settler in view. Use **Esc** to close the open view. Panel animations also work while paused.

**Tab** cycles inspector pages, **F** follows, **K** opens the chronicle and **F8** opens settings. **F3** toggles debug and **H** hides the interface. Use **N** for a fresh setup. A manual save uses **F5**, **F9** loads the manual camp and **F10** loads the latest intact daily autosave.

Pause with **Space** and advance one step with **period**. Use **1–3** for 1×, 5× and 25×. Hover over the clock to compare steps per second and advancing world time. The default **Dialogue · Read at 1×** gives you time to read. Open **Esc** and click **Dialogue** to follow the selected speed during conversations. This preference stays on this computer. Speech playback and pending decisions can still hold a turn. A conversation or fight can take several steps at the same world time.

### Release review

At maximum zoom, the distant shading follows the valley, woodland and river. The gold house label counts completed roofs on discovered ground. Press **H** for an unobstructed view. The distant mist is scenery. The playable area and exploration rules are unchanged.

[Desktop verification, captures and benchmark recipes](Evidence/Release.md) · [Distant scenery and material handover](Evidence/Craft/Release.md)

### World selection and visibility

For the offline controller regression run `./Tools/Lakeside/Capture.ps1 -Mode Targets -Tier 0 -LargeUI -DisturbPointer` from the worktree root under the shared heavy-work lock. Repeat with tiers 1–3 and standard UI. Use `-Mode Track -DisturbPointer` for the moving camera and add `-Walker` for settler follow. These tours supply a fixed viewport pixel between scripted moves. The disturbance tests recovery from a competing move before hover and click. [Selection evidence](Evidence/Expression-3.1.md#selection-follow-up)

Hover for a gold edge. Left-click to inspect and keep a mint outline. Press **Z** to cycle overlapping targets at the pointer. **F** follows the inspected settler or animal and middle drag releases the camera. In ecology worlds, click revealed ground to inspect it. Press **Esc** to dismiss. Trees, dropped wood, bushes, reeds, the water intake, loose stones, outcrops, fires, surveyed sites, buildings and installed racks use the same picker. Carried containers remain in **Pack**. A depleted loose item loses its selection. A standing tree can still be inspected after its timber is gone.

In **F8 → Rendering**, pick Low (75% resolution with FXAA), Medium (85% with FXAA), High (native resolution with temporal AA, the default) or Ultra (native resolution with temporal AA, finer shadows, bounce light, reflections and fog). Editing an individual control selects **Custom**. Choose a preset to try its defaults, then **Custom** to return to your last mix. Display preferences persist separately from world saves. Use `-Fidelity=0` through `-Fidelity=3` for one run.

- Change resolution scale, texture quality, geometry and animation independently. Textures use mip bias and anisotropic filtering. Animation sets a 24, 40, 60 or 120 Hz budget, with priority for nearby interactions, conversation and tracked subjects.
- Foliage density affects decorative grass and distant crowns. View distance limits secondary scenery to 180, 320, 500 metres (default) or unlimited. Presets retain this distance. Harvestable resources, landmarks, exploration and the real tree population stay with the world.
- Set shadow quality and maximum distance separately. Bounce light, reflections, undergrowth, shadows and volumetric fog each have a switch. Indirect lighting and reflections use the screen, so content outside the frame can disappear from reflections. Hardware ray tracing is disabled.

[Milestone 2 verification and reproduction](Evidence/Graphics-2.md)

### Milestone 4 · Settler construction

If a settler cannot get past the corner of a house and a tree, watch their next steps after pausing and advancing with **period**. They can briefly move away from the destination to get clear. A new lot reserves the doorway, approach and stockpile while keeping recoverable timber accessible. Two helpers can collect an interrupted pole load while standing apart. Use the [30-person replay and rendering study](Evidence/Construction-4.md#construction-completion-on-reviewconstruction-4) for the recorded case.

Start a **new camp** in offline rules mode. Use **3** to advance at 25×, **Space** to pause and **period** for one second. A settler first surveys a candidate. Stakes and cord appear when they commit to an accessible lot. Click the stakes, stockpile or building to see the owner, location tradeoff, phase, stock and condition. Select the settler and open **Home** for the plan. **K** opens Chronicle and **Z** cycles overlapping objects. Follow a builder with **F**. Observe a damaged building over several days to see whether its owner can afford repairs. The historical **D** demo and older homes with progress but no modular project retain their original construction rules.

Click a finished home and choose **Enter** or press **Enter**. Choose **Bay** to visit a completed sleeping bay. **F** follows a selected resident into their room, and a conversation inside one room reveals it automatically. Press **Enter** or **Esc**, choose **Exit**, or pan to return outside. These controls also work while paused.

Run `./Tools/Integration/Gates.ps1 -Checks Interior` after building the Editor. The offline check logs roof positions, registered interior meshes and lights, visible instances and component ticks. It also checks a snapshot reload inside a room and verifies `Saved/Validation/InteriorReplay.txt`. Look for `Interior gate: PASS` and the Interior screenshots under `Saved/Screenshots/WindowsEditor`.

[Construction rules, integration and checks](Evidence/Construction-4.md) · [Workshop sources](Art/Architecture/README.md) · [Local review](Saved/M4/Review.html)

### Movement and expression

In an offline generated world, select a settler or animal and press **F** to follow. Use the wheel for close or village distance, **Space** to pause, **period** for one simulation step and **1**, **2**, **3** for 1×, 5× and 25×. **H** hides the interface. Movement, carrying, work and conversation cues come from the simulation. The low step over timber, cautious gait and running are automatic. No new commands are required. Pack remains the inventory record.

[M3.1 gesture and work review](Evidence/Expression-3.1.md) · [Blender actions](Art/Motion/README.md#milestone-31). Watch ordinary offline camp meetings, follow a worker with **F** and use **Space** to pause. No new gameplay controls. Open `Saved/Lake/Expression.html` for the local comparison. Space controls both players and the arrow keys step at 30 fps.

[Motion review and measurements](Evidence/Motion-3.md) · [Coverage by activity](Evidence/Motion-coverage.csv) · [Editing and regeneration](Art/Motion/README.md). After recording and assembling the local review, open `Saved/Lake/Motion.html`.

### Lakeside graphics review

The [clothed Mara comparison](Evidence/Craft/Stages.md) uses an isolated editor project. Run `./Tools/Lakeside/Stages/Trial.ps1` under the shared lock after building the Editor. Compare the paired summer and winter views under the printed `Views` path.

[Milestone 1 settlers and hare](Evidence/M1-Recovery.md) are the approved visual baseline. Their editable scenes use Blender 5.3.1. The rejected 1.5 character work is archived. The generated camps and review clearing both use the restored cast. **F8 → Rendering** controls quality and draw distance.

New worlds retain the revised hills, forest cover and downhill river. Loading a save written through schema 16 retains its original terrain, including the former repeating geography. Resaving preserves that choice in the current format.

Use `.\Tools\Lakeside\Capture.ps1 -Mode Field` for an offline camp, `-Mode Orbit` for turnarounds or `-Mode Atlas -Seed 731 -Layers` for terrain diagnostics. Add `-M1Light` to reproduce the original lighting for comparisons. Normal play keeps the later woodland and lighting.

Run `.\Play.cmd -FromSource -GameArgs "-Lakeside -OfflineLock -Fidelity=3"` to open the two-person clearing paused at noon. Press **Space** to read the exchange in the dialogue captions and watch the hare leave. **Q/E** orbit, **Page Up/Down** tilt, the wheel zooms and **H** hides the interface. For a full map, tilt to the top and scroll out at any draw distance. The clock reads village time. One 720-second day advances through 24 hours.

Select the listener, stone bank or marked site for the ordinary inspector. Four stones can be picked up by hand. The three exposed shelves then need a stone tool or axe skill. **F5** and **F9** use the separate `Saved/Worlds/Lakeside/Camp` library in this mode. Omit `-Lakeside` for the regular world library and generation. See [the review and verification instructions](Evidence/Lakeside.md) and [editable art](Art/Lakeside/README.md).

## Building the editor

Run PowerShell from the repository root with UE 5.7.4 and Visual Studio 2022 C++ installed. Close any Genisis editor before rebuilding.

```powershell
$engine = (Get-ItemProperty 'HKCU:/Software/Epic Games/Unreal Engine/Builds').'5.7' + '/Engine'
& "$engine/Build/BatchFiles/Build.bat" -ProjectFiles "-Project=$pwd/Genisis.uproject" -Game -Engine
& "$engine/Build/BatchFiles/Build.bat" GenisisEditor Win64 Development "-Project=$pwd/Genisis.uproject" -WaitMutex -NoHotReloadFromIDE
& "$engine/Binaries/Win64/UnrealEditor.exe" "$pwd/Genisis.uproject" -NoLiveCoding
```

Press Alt+P in Clearing. Check Saved/Logs/Genisis.log for UEDPIE_0_Clearing and the world entering play.

For the desktop regression run, add `-game -windowed -ResX=1920 -ResY=1080 -ForceRes -OfflineLock -NoSound -DesktopCheck` to the editor command. Look for `Desktop gate: PASS` in the log. This exercises controller input, preset and world restore, pause restoration, native text editing, dirty draft decisions, a synthetic model inventory and chart navigation. Replace `-DesktopCheck` with `-UIReview` for the 21-screen tour. Both runs use disposable data under `Saved/Worlds/UIReview`. The tour writes PNGs to `Saved/Screenshots/WindowsEditor` and includes Slate in the roster and document captures.

Replace `-DesktopCheck` with `-InspectionCheck` to click a boar, follow its changing position in the panel, inspect a berry patch, a home and dropped timber, then open a settler’s Pack and click all three clothing choices under Body. The Pack check offers water, an oak stick and the last serving in turn. It captures the reserved serving in `Saved/Screenshots/WindowsEditor/PackOffer.png` before releasing it. The final **Body** check captures a six-year-old’s age, generation, parents and unmet needs in `CohortBody.png` in the same folder. The mortality check captures a bereaved partner in `GriefBody.png`. The family check captures stage three, due time, restricted work and a lost bed in `GestationBody.png`. Keep the game focused for controller input. Look for `Inspection gate: PASS` in the log.

## Setup record

The [architectural review](Evidence/Architecture.md) and [remediation and UI verification](Evidence/Interface.md) use the original local commit IDs. In the public history, `784ef7d` corresponds to `16fd6d0`, `a16b0e8` to `9aa0d71` and `568b562` to `d50bd30`. See the [performance and storage report](Evidence/Results.md) and [per-trial results](Evidence/Runs.csv) for measurements and limits.

Axiom Core v2 d15781e31eddd539d9e4401082613640931a6444. Empty master renamed main. UE 5.7.4 CL 51494982, MSVC 14.44.35217 and SDK 10.0.22621.0. Project generation passed. Live Coding blocked the first build. Disabling IDE hot reload for this build passed.
[2026.12.24-10.39.50:283][  2]LogWorld: Bringing World /Game/Maps/UEDPIE_0_Clearing.Clearing up for play (max tick rate 0) at 2026.12.24-12.39.50
[2026.12.24-10.39.50:304][  2]PIE: Server logged in
[2026.12.24-10.39.50:305][  2]PIE: Play in editor total start time 0.137 seconds.

## First Storm

Launch with the editor command above plus -game -windowed -ResX=1280 -ResY=720. Click a person to inspect. Use arrows to pan, scroll to zoom, Space to pause, 1/2/3 for 1x/5x/25x. D immediately resets to seed 731 and R starts random weather and terrain. F3 shows the detailed work and material counts. Six units and 180 work seconds finish a roof. A pole counts for three units.

Run from a VS 2022 x64 developer prompt after building:

    cl /nologo /EHsc /std:c++20 Tools\StormTest.cpp /Fo:Intermediate\StormTest.obj /Fe:Intermediate\StormTest.exe
    Intermediate\StormTest.exe

### Observer regression and demo results

For the in-game check, append -StormCheck -OfflineLock to the standalone game command. Allow the game to control the pointer during this check. It sends key events through the player controller and clicks a helper at 600 seconds. Compare Saved/Screenshots/WindowsEditor/Observer12.png and Observer24.png for the paused pan and zoom. Observer10008.png should show the selected helper and their retained partner and delivery time. Weather180/360/540.png show the weather transitions.

Seed 731, eight autonomous settlers, no overrides. D accepted C's bed offer at 1s, reached the pole at 14s and finished the delivery at 25s. Trust rose from .50 to .65. D then chose berries and ate at 32s. At 600s, after drinking at 575s, D still reported helping C at 25s. C's roof was available, but D was exposed while seeking food. Only five roofs were complete by the end. Guest places can reduce the need for separate roofs.

The camera uses a top-down HUD over passable ground. The observer sees the whole clearing. Each settler discovers nearby sources independently. The helper keeps the latest successful haul, with no long-term event archive. The trace is an editor baseline at accelerated speed.
[2026.12.24-10.52.49:409][ 10]LogTemp: Display: Observer frame=12 t=0 rate=0 focus=0.00 zoom=14.00 selected=A target=-1 helped=-1 at=0 last=
[2026.12.24-10.52.49:504][ 22]LogTemp: Display: Observer frame=24 t=0 rate=0 focus=0.87 zoom=16.80 selected=A target=-1 helped=-1 at=0 last=
[2026.12.24-10.52.53:298][538]LogTemp: Display: Storm t=60 roofs=0 pairs=2 wetA=0.00
[2026.12.24-10.52.57:049][200]LogTemp: Display: Storm t=120 roofs=0 pairs=2 wetA=0.00
[2026.12.24-10.53.00:799][697]LogTemp: Display: Storm t=180 roofs=0 pairs=2 wetA=0.00
[2026.12.24-10.53.04:550][305]LogTemp: Display: Storm t=240 roofs=0 pairs=2 wetA=0.00
[2026.12.24-10.53.08:298][869]LogTemp: Display: Storm t=300 roofs=0 pairs=2 wetA=0.01
[2026.12.24-10.53.12:049][436]LogTemp: Display: Storm t=360 roofs=1 pairs=2 wetA=0.73
[2026.12.24-10.53.15:799][ 30]LogTemp: Display: Storm t=420 roofs=2 pairs=2 wetA=1.00
[2026.12.24-10.53.19:548][588]LogTemp: Display: Storm t=480 roofs=3 pairs=2 wetA=1.00
[2026.12.24-10.53.23:300][194]LogTemp: Display: Storm t=540 roofs=5 pairs=2 wetA=0.91
[2026.12.24-10.53.27:049][837]LogTemp: Display: Storm t=600 roofs=5 pairs=2 wetA=0.67
[2026.12.24-10.53.27:069][846]LogTemp: Display: Observer frame=10008 t=600 rate=0 focus=0.87 zoom=16.80 selected=D target=3 helped=2 at=25 last=drank
[2026.12.24-10.53.30:865][496]LogTemp: Display: Storm t=660 roofs=5 pairs=2 wetA=0.43
[2026.12.24-10.53.34:616][167]LogTemp: Display: Storm t=720 roofs=5 pairs=2 wetA=0.19

## Visual review · Milestone 1.5

Play in the editor or launch from the repository root with the PowerShell engine variable above.

    & "$engine/Binaries/Win64/UnrealEditor.exe" "$pwd/Genisis.uproject" -game -windowed -ResX=1280 -ResY=800 -NoLiveCoding

Use the arrows to pan, Q/E to orbit, Page Up/Down to tilt and the wheel to zoom. Hover or click a person to inspect them. Click open ground to clear the selection. Space pauses. H hides everything, including the inspector. F3 toggles the detailed observer. D and R still restart the world.

### Recreate the visual review

Run `./Tools/Captures.ps1 -Environment` to capture a fresh offline camp in three lighting conditions at all four presets and compare simulation snapshots under `Saved/Environment`. For the Ultra character gallery, run the source game with `-OfflineLock -GroveReview -CharacterGallery -Fidelity=3 -windowed -ForceRes -ResX=1200 -ResY=1440`. The paused review cycles through eight designs and captures front, profile, back and three outfit views under `Saved/Screenshots/WindowsEditor/Design*.png`. After building GenisisEditor, run `./Tools/Captures.ps1 -CompareGraphics` for full-body and shoreline screenshots at all four presets plus 20-second 1080p Low and Ultra route samples in `Saved/Graphics`. For a single capture set, append -GroveReview to the launch command. The game advances a fresh seed 731 simulation to 595 seconds for daylight and 361 seconds for rain, pauses and captures three distances for each, then the HUD and debug views. Look in Saved/Screenshots/WindowsEditor for GroveSun and GroveRain numbered 0 (close), 1 (middle), 2 (wide), plus GroveHUD.png and GroveDebug.png. The two weather states have different shelter progress. Use -StormCheck instead for continuous play with scripted pause, pan, zoom and helper selection.

Grove builds scenery and characters from Facets.h and Tailoring.h. Ultra uses Sculpt.h for the face and hair and Garments.h for fitted clothing and articulated limbs. A carried pole follows the hands, and a settler with an axe displays it during gathering, building or a confrontation. Run Tools/Meadow.py and Tools/Surfaces.py in the Unreal Python editor to regenerate Meadow, Canopy, Smoke, Ember, Satin and Ripple under Content/Art. Keep the material in the cook when packaging. Vegetation uses instanced meshes with distance culling. The eight settlers share a boot mesh and use individual clothing and hair. The pond is visual geometry. Movement still uses the original open-ground simulation, so scenery can intersect travel routes.

### Review notes

The six 1280 × 800 game captures use the same simulation code as regular play. Compare the pale clearing, faceted green crowns, teal water, soft shadows and charcoal/mint controls with the supplied town image. Here there is a small woodland camp with fewer human-made landmarks. Distant shelter silhouettes repeat. Character joints and eye shapes look angular up close. The pond has a stone bank and static highlights. Rain streaks are more legible from above than at face height. Tree crowns automatically clear the central sightline at close zoom and can pop back into view.

The Win64 Development Editor build and standalone StormTest passed. At 1920 × 1080 the eight-settler -StormCheck run selected D at 600s, retained the haul with C at 25s and ended with five roofs and two pairs at 720s. The local CSV profile (13,209 positive frame samples, 100% requested screen percentage, VSync off, 16x play with pauses) averaged 291 FPS, p95 4.21 ms, p99 4.67 ms, maximum 237.47 ms. Frames over 100 ms included screenshot readbacks. This short editor smoke predates close-camera tree clearance. Do not extrapolate these figures to that workload.

Visual review is the gate for Milestone 2.

## Milestone 2 · Village

Use the editor build and standalone game command at the top. The new clearing screen opens before time starts. Pick a biome with B, roll the seed with R or change it with Left/Right. Press 1, 2 or 3 for one, eight or thirty adults. The +/- keys change the count one at a time. E selects identical starting stat ranges. Choose a settler with brackets. Use Up/Down to select a field and comma/period to cycle values. L locks the selected profile, V rerolls it. F6 saves the preset and F7 restores it. Enter launches the current roster. D loads the original eight-person demo with its preserved behavior. Use a new roster to exercise the full village rules.

### Play and inspect

- Space pauses. 1 / 2 / 3 choose 1× / 5× / 25×. N returns to setup. D and R restart immediately. Save an important camp first.
- F2 opens the observer. Brackets change the person. F centers the camera and Tab chooses the second participant. Pause and press F4 in the panel for the personal editor. Edits record an event. Press L to unlock a locked row.
- T calls a storm. C cycles clear, rain, wind and cold. I changes intensity. The observer sees the next change. The experimental context and personal graph remain disabled.
- Select nearby participants with brackets and Tab. Y attempts a lesson with actual trial supplies. J starts joint design if the first knows joinery and the second knows masonry. X interrupts. A offers an apology, O invites, P proposes a site, G offers food. Consent, distance, current activity and materials still matter.
- Shelter parameters are in Config/Shelters.txt. The columns are ID, sticks, stone, fibre, capacity, footprint in metres, protection, comfort and taste tag. Retain the IDs and order. The initial gathering loop assumes six wooden units. Templates affect upgrades. Use safe finite numbers and positive room capacities.

### Saves

F5 saves to `Saved/Worlds/Camp`. F9 restores a paused world. The packaged game uses `Genisis/Saved` inside the Windows directory. Each compressed `world.camp` holds the entire world. Manual/0 and Manual/1 alternate. Auto/0 through Auto/2 rotate daily. The `current` file selects the committed directory. A damaged payload falls back to the previous readable generation and emits a warning. A readable unsupported schema is rejected. An older world.txt remains readable until a manual generation exists.

- Manual generations include an `Exports-<CRC>-<bytes>/roster.txt` manifest and the corresponding settler records. Load uses the packed world. A second manual save during a write queues the latest snapshot. Reload waits for pending writes while the game continues to process frames.
- Each new camp gets its own `World-<GUID>/Settler-NNN/SOUL.md` files, including camps that share a seed. Older seed folders are copied on successful restore. Back up the entire Camp folder to keep multiple worlds.
- Changes made in the paused editor survive reload. A profile field changed on disk since the checkpoint takes precedence for that field. Keep `[offline]`, `[/offline]` and all five lowercase keys. Giving, forgiveness and sociability are in [0,1], colour is in [-1,1], and consent is 0 or 1. The loader reports invalid entries and keeps the running world. Saving preserves existing profiles.

### Reproduce the checks

From the VS 2022 x64 developer prompt at the repo root, after building:

    cl /nologo /EHsc /std:c++20 Tools\VillageTest.cpp /Fo:Intermediate\Village.obj /Fe:Intermediate\Village.exe
    Intermediate\Village.exe

Use -RosterCheck with the standalone editor command to reproduce the new-world screenshot. Use -VillageCheck to repeat the joint-design disk test in Saved/Worlds/Regression, then start a 30-person seed 731 wetland trial in heavy rain at 16×. Read the Village gate and Village totals lines in Saved/Logs/Genisis.log. The game writes VillageCheck.png in Saved/Screenshots/WindowsEditor and quits at 1200 simulated seconds. The disk test intentionally edits and repairs a test personality in the Regression slot.

At second 1,200 the 30-person run finished with 27 roofs and nine joint hauls. The 134 flood diversions include repeat diversions. There were 92 personal technique unlocks, six improvements, 121 recorded interactions or commitments and three active jobs. Three roofs were unfinished. The first resident got soaked, changed course twice, completed a roof and ended at 30% wetness. Event 20 records person 2 carrying with person 1 at second 11. The helper retained that time after other events filled the ring. The scripted test separately proved a blocked route redirected a hungry settler to forage.

Tools/CampTrial.cpp can be compiled with the same command as VillageTest using CampTrial as the output name. It simulates the same weather for 1, 8 and 30 people and checks a checkpoint at second 600. The one-person run had a roof and six personal unlocks at 1200 seconds. The eight-person run had seven roofs, three joint hauls and 17 unlocks. VillageTest separately runs the solo scenario to second 4800, checking cooked food, a dry hut, recovery and an independent path through the six essential discoveries.

Scope of this check: eight-person regression, selected social and save cases, a solo survival run, initial supply access for twelve seeds per biome with thirty adults, and one live wetland run. Travel uses direct local steering with a wetland detour. The wider terrain is available to the camera. Most autonomous trips stay close to the starting area. The inspector displays the observer's social record. This Milestone 2 run used rules. This check is separate from the packaged performance and long-run verification in Milestone 4.

## Milestone 3 · Experiments

Axiom Core v2 d15781e31eddd539d9e4401082613640931a6444. Windows editor and standalone game use the existing launch commands above. On the first screen, Enter starts under offline rules. The command-line flag `-OfflineLock` forces every override to rules and disables discovery. There is no model download step.

### Observe

For an offline example, start eight adults in the forest with seed 4 and standard varied profiles. After 1,221 simulation seconds, inspect the second settler on **Bonds** to see household #12 and food gift #11. At second 1,245, check the first completed delivery. At 1,568 both members share the third resident's roof.

Watch **Pack** during an offer. The offered item shows free and reserved counts. **Offer ends in** shows how long the recipient has to collect it. **Held food expiry** tracks the reserved food’s original shelf life, even for the last serving. When a settler needs time to reply, the giver sets aside one serving. It still weighs the same. The giver can eat or give away the remaining servings. Acceptance moves the food once. A refusal or unanswered offer returns the serving if it is still edible. Saving while the recipient decides preserves the claim.

After a food gift, open **Bonds**, choose the other settler with **Y** and press **B** to ask two nearby offline adults to form a household. Each weighs sociability, trust, generosity, gratitude, anger and fatigue and can refuse. Offline adults can also propose after sharing food on their own. Model settlers can choose `share-home`, then the recipient can accept or decline. Bonds shows the other member and the original gift number after both agree. A household gives no automatic bed, family tie or access to private knowledge.

Open **Bonds** after a household forms to see each partner’s name, resident number and proposals. Nearby adults use offline rules for naming and take up to four turns. Each can suggest keeping separate surnames, sharing either surname, combining both or taking a new one. They may refuse. Both must approve the same proposal before either changes their name. **Pending** keeps existing names and proposals through reload. Only a fresh proposal can reopen a stalled discussion. **Previously** shows an earlier name. Matching names keep separate resident numbers. Use the resident picker for a direct action when a first name is ambiguous.

In offline play, when loose stone runs out at a stocked bank, an adult with two fresh servings can order a stone axe from a hungry neighbour within three metres. A willing adult who knows the recipe and carries a stick, a stone and a length of fibre works for 22 seconds. Open **Pack** to see the held serving and the toolmaker's remaining time. Delivery spends the materials and gives the buyer an axe that can break into the stone shelves. The maker keeps their own tool and the buyer still needs to learn the recipe. Check **Events** for the exchange. If either person withdraws or the need disappears before delivery, fresh payment returns to the buyer and the maker keeps the materials. With the axe supplied, the same neighbours can trade timber again.

Open **Pack** to follow a maker’s copper, tin, bronze and bronze axes. In a new offline forest with seed 97 and eight adults, watch the eastern copper seam and western tin seam after the first homes go up. Skilled workers with Fire and Stone axe can try an alloy once they have samples of both ores. Only the experimenter learns from the trial. Mining takes three work seconds per unit and draws down a finite seam. A 24-second smelt consumes nine copper, one tin and one stick for fuel and yields ten bronze. A 16-second job fits a wooden handle from one stick to five bronze. **Events** records each fresh smelt, axe and timber job. A carried bronze axe speeds up brush clearing, floor and wall fitting, and shaping timber for home upgrades. Check **Pack** for the holder’s completed cuts. Saving during a job preserves the remaining work and materials. The offline disk check runs with `-VillageCheck -OfflineLock` and `-InspectionCheck -OfflineLock` captures `BronzePack.png`.

Open **World status** and choose **Currency**. After a fresh smelt, completed bronze axe work and two settled exchanges, click **Ask for a vote**. A finished timber exchange, paid wood delivery or stone axe order counts once. The camp nominates a consenting adult smith by collective trust. Willing adults weigh their trust and experience with the smith. Supporters with giving of at least 0.5 prefer Oak and the others prefer Ember. Oak wins a tie. Adoption needs the smith and at least one other supporter. A rejection leaves barter open and you can ask again later. The terms require one deposited bronze per unit. The vote creates no units. Save with **F5**, reload with **F9** and reopen **Currency** to see the chosen name, issuer and individual replies. Camps from before format 44 start counting exchanges from reload.

After adoption, open **Payments**. Use the arrows to choose a holder and seller. The holder can **Deposit 1 bronze** with the elected smith, **Redeem 1 unit** for the metal, or **Offer 1 unit for a stick**. Meet within three metres while free, willing and safe. Held stock and busy hands are unavailable. A seller can decline the charter or a particular buyer. A refusal moves neither units nor timber. Settle a late timber delivery before trading with that partner. Offline neighbours can also offer a backed unit when short of sticks. Barter stays available.

The sheet shows bronze on deposit, issuance, retirement and balances. Scroll through recent receipts for both paid and declined offers. **Events** and the seller’s relationship record link each exchange to its agreement. Use **F5** and **F9** to check balances after reloading. Run `-VillageCheck -OfflineLock` for the disk checkpoint or `-InspectionCheck -OfflineLock` for `CurrencyRejected.png`, `CurrencyAdopted.png` and `CurrencyPaid.png`.

In a nearby conversation, `barter-timber` offers one serving for one carried stick. With `hire-wood`, a worker with Branches cuts one stick at a nearby stand and hands it over for the serving. The worker can accept or decline. Check **Pack** for the food on hold and **Events** for delivery. Refusal, interruption or timeout releases fresh payment. Offline rules can trade with a hungry neighbour.

The 21-second timer starts with the offer. Accepting in the last second leaves no time to cut. If a worker misses the deadline on accepted work with fresh food and a usable stand, the buyer disputes the missed delivery and gets the food back. Inspect **Pack** for the unpaid stick and **Bonds** for the agreement and trust change. The buyer pauses paid trade with that worker. Nearby workers can choose `repay-stick` to hand over one free stick from their pack. Generous offline workers do this when they meet the buyer again. Settlement reopens trade and restores part of the lost trust.

On **Bonds**, inspect each member for the current shortage, volunteer, completed handovers and housing. Nearby offline partners can bring water, a meal or repair sticks. A busy or unwilling supplier leaves the job open for the resident. Members can invite one another into a safe spare bed, return to a shared roof or agree to build a sleeping bay when the hut fills. Check **Home** for actual construction progress and **Events** for completed deliveries. Model settlers can choose `home-water`, `home-meal` or `home-repair` to offer one unit. The recipient can decline. Stock moves only at handoff.

- Click a settler to inspect. Click a tab or press Tab to cycle between plan, body, pack, bonds, memory, skills, home, model and inner thought. Brackets change the selected resident. In Bonds, Y cycles the other person. F toggles following. Home focuses once. Panning releases follow.
- Click a visible animal, resource, timber pile, building or campfire to inspect it. A mint outline follows the selected shape. Click open ground or press Esc to dismiss. The Pack tab lists personal supplies, containers, carried timber and timber at the building site. Food and water add weight. Loose servings use 0.2 L each. Settlers can eat gifted food directly.
- Space pauses and resumes. Period while paused advances one simulated second. 1 / 2 / 3 request 1× / 5× / 25×. The HUD measures simulated seconds completed over the most recent second of game time. A waiting count and the oldest queued request explain slow strict runs.
- K opens the chronicle. Choose a day and click a headline to see the records counted there. Click the timestamp for where it happened or the person number for the current settler. Click All for the full history or the personal filter to follow either participant. Consecutive repetitions share a count. Each day spans 720 seconds. The bed and distress categories use one-minute resident observations, so their counts are observations. Open promises are measured at day end or now for the current day.
- F8 opens the decision console in setup or pauses an active clearing. Press F8 again to return. F2 closes the village panel. Model sources, public reasons, queue age, token usage, latency and the fraction of model decisions are visible on the Model tab. An explanation is a public statement and never mutates inventory, memory or knowledge.

### Local decisions

Use an installed Ollama with an installed text-capable GGUF model. For PowerShell, start a loopback-only process in a separate terminal:

    $env:OLLAMA_HOST='127.0.0.1:11434'
    $env:OLLAMA_NO_CLOUD='1'
    $env:OLLAMA_MAX_LOADED_MODELS='1'
    ollama serve

Press F8, L to unlock and M to connect. Wait for discovery. The first installed ID is proposed globally on the first scan. G cycles rules and exact local IDs. Brackets select one person. O changes the override, R resets it, A restores global inheritance across the roster. E toggles the output budget, J changes the person's inherited or explicit budget. A generation budget is not a reasoning-effort capability. Only one local ID may be resident during a run. Mixing rules with that ID is supported. A second ID is rejected and reported. N starts a fresh setup if you need to change the resident ID.

F6 and F7 inside F8 save and load the experiment in Saved/Experiment.txt. The lock takes priority over loaded preferences. Use the separate roster preset for the map seed and personalities. B creates a 30-local setup after discovery. The 3 and 6 presets require the exact matching installed model IDs shown in F8. On this PC both named experiments were unavailable. Selecting one with an absent ID displays a message.

S switches between strict and continuous. Strict holds a simulation tick at a decision boundary and retries failures. Continuous lets everyone else proceed. If the reply is invalid, disconnected or takes more than 12 wall seconds for local inference or 100 for ChatGPT, excluding time in the queue, the rules take over that choice. Unsent work falls back to rules after eight wall seconds in continuous play outside conversations. Urgent needs preempt waiting. Pausing stops simulation changes. Locked mode invalidates prior requests, including those still completing on a worker. For a stalled strict run press F8, then L for offline play or S for continuous fallback.

Thoughts, impressions and dialogue are requested in English. A local check catches malformed text, unsupported scripts and common language switches. It can miss unfamiliar phrases or flag names. While time remains on the original request, the game tries once to remove a pair of enclosing backticks from invalid lines and checks the result again. This runs locally for every provider and requires no second generation. Directions use the verified bearing from the asker's position. The game keeps the chosen action and valid lines, uses a brief English fallback for failed thoughts or speech and drops unsupported impressions. Offline rules use their usual scripted lines.

The provider uses the Ollama status, tags and generate endpoints. Each invocation verifies cloud is disabled and the exact installed model name is local. WinHTTP uses 127.0.0.1:11434 directly with no proxies, redirects, cookies or automatic login. One local worker call at a time, priority followed by round-robin scheduling, maximum 30 pending actors, 8,192 context and an unload request after each generation (keep_alive=0). Requests contain identity, a bounded personal SOUL excerpt on reload, personal observations, qualitative needs, inventory, skills, recent memories, nearby names and personal relationship impressions, available choices and IDs. No global chronicle or resident directories are used as model input. The world validates the actor, serial, current snapshot, target, costs and permissions. Simulation code owns movement, trial outcomes, elapsed work and exchanges. Social opportunities can still be refused or fail a final check.

ChatGPT discovery checks the installed Codex CLI's signed-in account and visible model cache. Each subscription call runs an ephemeral request and consumes account quota. The CLI handles sign-in. Offline lock disables provider requests.

Each decision uses the acting settler's own observations and memories. Nearby contacts can include names and the settler's relationship with each person. Other settlers' private reasons stay out of that list. Council accepts only a listed choice for the current actor and decision. Extra fields requesting web, file or IDE access invalidate the reply. The offline fixtures check prompt contents and reply handling with synthetic data. Provider process isolation requires separate verification.

See the [paired personality experiment](Evidence/Personality.md) for action choices and prompt token counts when a preference falls beyond the first 240 bytes of SOUL.

### Milestone 3 checks

Append one switch per launch to the standalone game command. Use a fresh game process for each run. The screenshot folder is Saved/Screenshots/WindowsEditor.

- `-DecisionCheck -OfflineLock` runs provider fixtures, checks two decisions on the same personal snapshot, tests late, invalid, disconnected, exhausted, wrong actor and obsolete requests and runs 30 locked residents for 720 seconds without transport. Look for Decision fixtures: PASS. The screenshot is Decisions.png.
- `-StormCheck -OfflineLock` runs the classic eight-person scenario to 720 seconds. With the temporary server stopped it finished with five roofs, two joint hauls and 19% wetness for the first settler.
- `-LocalCheck` explicitly enables local discovery and runs one settler in strict mode. Use only with a local model. Inspect the Local validated and Local gate entries. A successful run requires three applied decisions and no failed replies. Decision.png shows the game and Model tab. The warm three-call check used qwen3-vl:4b-instruct with Q4_K_M at 2,048 context, 36.7, 43.3 and 44.1 generated tokens/s. All three choices gathered timber. The first target was tree 45 and the next was tree 0. The game reached second 50. A fresh server repeat also applied all three plans to the same targets, taking 5.93, 6.32 and 2.75 seconds per reply at 68.5, 6.8 and 16.4 generated tokens per second. These are one-person functional checks.
- Build Tools/DecisionTest.cpp as C++20 with assertions enabled in the same x64 developer prompt as VillageTest. It verifies private memory isolation, changed destinations, stale snapshots, offer acceptance and refusal, consent withdrawal, emergency care and journal compatibility. From the project root run the following in the VS 2022 x64 developer prompt.

      cl /nologo /EHsc /std:c++20 Tools\DecisionTest.cpp /Fo:Intermediate\Decision.obj /Fe:Intermediate\Decision.exe
      Intermediate\Decision.exe

- `-ObserverCheck -OfflineLock` runs eight offline settlers for 720 seconds. It pauses, selects resident 3, injects a single step, follows the resident and opens the previous day's decisions and physical inspector. Look for Observer gate: PASS and Chronicle.png. K avoids the editor wireframe shortcut.
- The integration fixtures run offline with synthetic replies. Keep Ollama stopped to check disconnected discovery separately with `-LocalCheck`. Look for a disconnected status and zero generation calls.

Fixture errors exercise the adapter boundary without using cloud quota. A separate live probe with Ollama stopped produced the disconnected status. Loopback and the server cloud lock were checked. Host firewall isolation remains unverified. Mixed model IDs, plan authentication and long-run performance remain outside the verified results. The personal memory experiments remain disabled.
## Milestone 4 procedure

From the repository root in PowerShell, use the same local engine as above. Regenerate the Development Editor before cooking. Keep the Windows package directory intact. The game archive includes /Game/Art and the editable shelter catalogue.

```powershell
$engine = 'C:/Program Files/Epic Games/UE_5.7/Engine'
& "$engine/Build/BatchFiles/Build.bat" GenisisEditor Win64 Development "-Project=$pwd/Genisis.uproject" -WaitMutex -NoHotReloadFromIDE
& "$engine/Build/BatchFiles/RunUAT.bat" BuildCookRun "-project=$pwd/Genisis.uproject" -noP4 -platform=Win64 -clientconfig=Development -unattended -utf8output -map=/Game/Maps/Clearing -build -cook -stage -pak -archive "-archivedirectory=$pwd/Saved/Package" -NoCompileEditor
$game = "$pwd/Saved/Package/Windows/Genisis/Binaries/Win64/Genisis.exe"
$gameSaved = "$pwd/Saved/Package/Windows/Genisis/Saved"
$python = "$engine/Binaries/ThirdParty/Python3/Win64/python.exe"
& ./Tools/Check.ps1
Start-Process $game -ArgumentList '-StorageCheck -OfflineLock -windowed -unattended -NoSound' -Wait
```

Check the game log for `Storage gate: PASS`. StorageCheck writes a dedicated test slot and deliberately damages one of its generations. It verifies all ten daily snapshots, the dirty-write check, fallback and manual restore. The portable tests include 27 ten-day worlds, a separate pair of sharing playtests and the memory fixture. They require the MSVC x64 compiler and use precise floating point to match the game.

### Benchmarks

While a local model is selected, the game limits rendering to 120 FPS to leave GPU time for inference. A lower existing frame limit wins. Rules-only play has no additional ceiling. The local adapter encodes the exact action and target together as a single choice, then checks the response against both the submitted menu and the current world.

Use the loopback server above for local measurements. The harness selects the first eligible installed model and prints its exact ID. Verify that ID in the log. Shut down other demanding workloads. Allow the game to run without input. Wait for one procedure to exit before starting another. The route uses the packaged executable and an isolated save slot. It writes over prior results with the same names under Saved/Routes. Preserve any measurements you want to keep first.

```powershell
& ./Tools/Route.ps1 matrix
& ./Tools/Route.ps1 extra
& $python Tools/Report.py | Set-Content Saved/Results.csv
& ./Tools/Footprint.ps1
```

The matrix starts a new process per trial and stops on launch, viewport or output failures. To resume from trial 7 use `./Tools/Route.ps1 matrix -First 7`. Each trial runs 30 woodland settlers from seed 731. A deterministic rules pre-roll reaches 165 seconds, followed by 60 wall seconds of warm-up at 1×. Five 36-second camera legs cover woodland, forced rain, the construction area, the decision inspector and a distant view. The extra procedure measures one 25× rules stress trial and one 5× strict local trial. The latter can advance much more slowly than requested. The report uses nearest-rank percentiles. Wall times are DrawHUD-to-DrawHUD intervals. The game-thread work counter includes the scheduling loop and the snapshot copy when due. It excludes worker and visual work. The path counter counts bounded local steering requests, including detours. The backlog includes fractions of a pending simulation second. The VRAM column uses the peak whole-device reading sampled by nvidia-smi approximately once per second throughout the launch. This includes other applications and may miss brief spikes. RSS is the game working set sampled once a second during capture. Decoded replies, validated commits and total simulation decisions are distinct. A strict wait or idle provider cannot qualify as a continuous local run.

The two short profile runs use identical driver options and the same camera script with five seconds of warm-up and 20 seconds of measurement. Run `./Tools/Route.ps1 before` on an isolated package from e9995de and `./Tools/Route.ps1 after` on the optimized package. Run `./Tools/Profile.ps1 before` or `./Tools/Profile.ps1 after` on the respective traces to export the timer statistics in Unreal Insights. Do not mix trace or screenshot runs with acceptance runs. `./Tools/Footprint.ps1` is read-only and previews the named generated route files. Add `-CleanRoutes -WhatIf` for PowerShell's preview and `-CleanRoutes` to remove those files when the game and Insights are closed. Nothing in that cleanup touches saves, captures, replay exports, shared caches or models.

### Replay

Use `-RecordRun` for one uninterrupted session and exit normally. The private export includes a starting snapshot, recorded control masks, weather, accepted actions, public explanations and a final checkpoint. Player edits, loading another world and restarting are outside the format. Normal autosaves omit replay data.

Replay version 7 stores control, waiting, fallback and witness flags in groups of 32. The verifier also reads versions 2 through 6. Keep the verifier from commit `a16b0e8` for earlier version 1 recordings. Existing game saves and roster presets have separate compatibility paths.

```powershell
& ./Tools/Route.ps1 localtest
$tape = Get-ChildItem "$gameSaved/Replays/*.txt" | Sort-Object LastWriteTime -Descending | Select-Object -First 1
& ./Tools/Check.ps1 -Replay $tape.FullName
```

The verifier executes the recorded choices through the simulation's normal action checks. It does not contact a provider. Check the applied model count as well as the final MATCH. A seed cannot recover live choices.

To repeat the strict trial with a recorded replay and rerun only the six continuous local trials, use `./Tools/Route.ps1 recheck`. To repeat the in-game checks separately, use `./Tools/Captures.ps1`. The latter runs the packaged launcher and the game target, moves the game pointer during the scripted selection and writes selected images and logs under Saved/Milestone4. It uses dedicated regression slots. Run it outside benchmark trials.
