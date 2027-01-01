# Play Genisis on Windows

## Watch your first settlement

1. Install **Unreal Engine 5.9.0** through the Epic Games Launcher. In Visual Studio Installer, choose **Visual Studio 2022** and **Game development with C++**. Include the MSVC v143 x64/x86 tools and a Windows 10 or 11 SDK.
2. Open PowerShell in the folder containing [Genisis.uproject](../Genisis.uproject). Run the following command. The first build and shader compilation can take several minutes.

   ```powershell
   .\Play.cmd -FromSource -GameArgs "-OfflineLock"
   ```

3. In **New clearing**, press **2** for eight settlers. Leave **Offline rules** selected and press **Enter** or click **Start simulation**. **D** starts the separate **Classic demo**.
4. Watch the settlers discuss jobs around the fire. Click a settler to see their plan. Press **F** to follow them as they head out and open **Pack** to see what they bring back. If the clock stays still during a conversation, watch the dialogue or open **Chronicle** with **K**.

Offline rules work without a model, server, subscription or account quota. The [launcher](../Tools/Play.ps1) still checks Ollama on this PC at `127.0.0.1:11434`. You can ignore “Local Ollama unavailable” here. `-OfflineLock` skips in-game discovery and keeps everyone on rules.

In **New clearing**, press **K** to cycle **Camps** from one (the default) to two or three, up to the number of settlers. The seed divides the roster as evenly as possible. All camps share the 30-person limit.

The camera follows each camp's opening meeting. Groups away from the original fire meet outdoors. Click a settler to see their camp. Each camp chooses its own leader and jobs. Only its members can reserve its stock offers, exchange goods or settle payments there.

### Watch a timber journey

Select a wood gatherer and open **Plan**. Press **F** to follow, then **[** or **]** to check on another settler. The camp number identifies whose trip you are watching. A nearby tree can lose out to a more productive stand if the settler knows a faster way there or can bring more wood home in one load. Camps can keep working locally.

Compare the round-trip estimate with **Time away**. The first number under **Carrying** is the actual load. The second is what the settler planned to bring back. After the trip, check **Trip duration** and **Delivered**. A trip can end early if conditions change.

## Choose a launch path

Run commands from the repository root. Both Windows launchers use Windows PowerShell.

- **Source.** `.\Play.cmd -FromSource` builds the Win64 Development target `GenisisEditor` and starts Unreal Editor in standalone game mode. Use this after pulling changes. If the launcher cannot find the engine, check the 5.9.0 installation in the Epic Games Launcher. [Engine.ps1](../Tools/Engine.ps1) checks registered installs and standard Epic Games folders on C: and D:. Set GENISIS_UE_ROOT to the folder containing Engine for a custom path.
- **Package.** Double-click [Play.cmd](../Play.cmd) or use `.\Play.cmd -GameArgs "-OfflineLock"`. The launcher prefers `Saved/Package/Windows/Genisis.exe` even if it predates the checkout. Keep the whole Windows folder together, including `Genisis/Binaries/Win64/Genisis.exe`. A complete package runs without the editor. If the outer executable is missing, the launcher selects source. A missing inner executable with the outer one present stops launch. Restore the package or use `-FromSource`.
- **Git Bash on Windows.** Run `./start.sh -FromSource -GameArgs "-OfflineLock"` for source or `./start.sh` for normal selection. [start.sh](../start.sh) calls `powershell.exe` on Windows. It offers no native Linux build.
- **Check the choice.** Run `.\Play.cmd -CheckOnly` or `.\Play.cmd -CheckOnly -FromSource`. Read the package or engine path. This probes loopback and checks paths without compiling, validating the toolchain or starting the game.

To make a package after a successful editor build, run `.\Tools\Package.ps1` from a clean checkout in PowerShell. Use `-Archive MyBuild` for a new folder under `Saved`. The launcher looks in the default `Package` folder. See the [package procedure](../Evidence/Integration.md#reproduce).

## Meeting visitors

Start two or three camps. Click a settler, press **F** to follow and open **Memory**. Two residents who pass the same stranger can give different answers about them. Check the visitor’s name, claimed camp, response, confirmation and any promise the resident saw kept or broken. Switch to a campmate who stayed behind to compare accounts.

Under offline rules, an outgoing host may welcome a traveller. Others ask questions. Hosts with a charter ask for confirmation before offering a welcome. A first conversation establishes a name and a claim. A visitor can falsely claim to belong to the host’s camp with **claim-local**. No greeting or claim changes membership, title or grants.

**check-membership** requires the visitor and a second willing member of the visitor’s camp whom the host has met. Watch for all three within speaking range. The host can then correct a mistaken claim. **report-visitor** passes one account to a nearby campmate. The listener remembers the source. A correction reaches that person only at another meeting. Settlers can do this offline. **F5** and **F9** preserve the different versions.

## Settlement charters

Select an adult, open **Plan** and scroll to **Shared duties**. Accepting tasks or following a guide, keeping agreements, contributing to a household or completing group jobs counts toward the two duties needed in that camp, at least 60 seconds apart. The opening title only coordinates voluntary plans.

Use **G** to cycle questions, **J** to choose council majority or unanimity and whether challenges pause the disputed power or let it continue, and **V** to put the question. Wait for conversation and combat to finish. Try an assembly, elected council, nominated leader or crown. The last tally shows support among all local adults. Consent, trust and willingness to share affect each ballot. Ties fail. Settlers can continue without a charter.

An assembly votes directly. For other forms, select each candidate with **[** or **]** and request **Confirm office**. A council has up to three seats. A leader or crown needs a new majority for every replacement. Request **Grant work** and **Grant stock** separately. Any member can challenge a grant or request recall. Select the challenger and press **J** on **Recall officer** to choose the officer. Use **Resolve challenge** to ask the adult majority to revoke it. **K** shows the result.

## Shared authority

Start with two or three camps. Each needs a charter and an active **Work** grant. Wait for willing delegates to meet within three metres and [confirm each other](#meeting-visitors). Pause while both are free. Select the host on **Plan**, scroll to the civic questions and press **G** to choose one. Use **J** to choose a nearby confirmed visitor and **V** to ask. These questions work offline.

If the host owns an occupied home in this 64 m cell, first ask **Recognize host claim**. The visitor decides whether to acknowledge local evidence. A subsequent federation or union can use that home as its hall while the owners consent and the claim remains supported. Shift-click the ground to inspect the existing signature and shared hall. A town can associate without a hall.

| Question | Authority if both towns agree |
| --- | --- |
| **Cooperate once** | Either signer may request one joint survey. They share no citizenship. |
| **Federate** | Either signer may call joint surveys. Only the two consenting delegates take shared citizenship. |
| **Unite under chair** | The selected host becomes the common chair for survey requests. The same personal citizenship terms apply. |

Each town applies its own voting rule. An assembly votes locally, an elected council uses its confirmed seats and a single officer speaks for their town. A delegate can decline even with local support. Check the Chronicle for both ballots and **Memory** for the agreement. To invite a third town, select the same chair and ask for the same terms with its delegate. A refusal leaves the first agreement intact.

Select an authorized signer beside the other delegate and ask **Joint survey**. Each town still votes on its own [trail survey](#trail-surveys) and recruits its own volunteers. Suspended or expired work grants can block a joint request. The agreement preserves town names, local rules, beds, ownership and supplies. Passage and extraction need separate permission.

## Silver treaties

Look for a silver pocket at the distant tropical copper seam on continental maps. Compact maps use the western tin seam. A resident must personally discover the seam. Inspect the ground at the vein for the remaining ore. The pocket starts with twelve units.

1. Establish an occupied home in the 64 m resource cell containing the vein. A satellite home can serve as the meeting site. Its builder must still hold title and any other holders must agree.
2. Each delegate meets the other and a companion from the other camp. Use **check-membership** in both directions. Each camp must vote to grant its delegate **Work** authority. The opening spokesperson alone cannot sign.
3. Meet at the vein. The host can propose **offer-crossing**. Acceptance gives the named guest passage for one charter term. **cross-silver** walks back to the surveyed vein. Neither refusal nor a crossing consumes ore.
4. Both camps must separately grant **Stock** authority. The holder can then propose **offer-silver**. Acceptance authorizes one shift. The visitor needs an axe and both need room for ore. With both present, **mine-silver** takes two units, puts one into each pack and closes the promise. Keep both parties beside the seam through delivery. A refusal leaves the passage in effect.

Select either participant and look in **Memory** for their deadline, terms and receipt. **Pack** shows the ore. A visitor who takes a unit without terms risks a challenge from a holder who saw the work or heard a witness. **Tolerate-use** closes that incident. **Make-amends** settles a challenged claim with one stick in person.

Under offline rules the delegates can negotiate and work by themselves when they meet. Either may refuse or leave to attend to more urgent needs.

## Trail surveys

The work and stock grants last one camp day (720 simulation seconds). The Plan page shows how long each has left. The assembly can authorize an adult planner directly. For a council, nominated leader or crown, confirm the planner in office first.

1. For a marked survey, choose a consenting neighbour with at least two sticks and a willingness to share. Select **Pledge marker** with **G**, select the authorized planner with **J**, then press **V**. The donor sets aside one stick for 60 seconds. Asking again withdraws it before installation. Other gifts, barter and private packs stay outside the allocation.
2. Select the planner near other idle adults. Ask **Survey trails** with **V** after choosing a cap of two to five people with **J**. Wait until conversation, urgent needs and the previous party have cleared. Nearby workers choose to accept, delay or refuse. One group plan schedules the volunteers for separate scouting routes.
3. Check both tallies on **Plan**. Work and markers need separate support. An elected council uses the routine threshold in its charter. The assembly uses an adult majority. A single confirmed officer can decide within the grants. Routine approval keeps its original denominator if an officer departs. A new officer cannot stand in for a missing yes vote. Stock approval covers at most one marker. The crew can leave without it.
4. Work starts after five seconds. Keep the donor close to the planner for handover. During the 30-second approval window, a paused challenge to stock can hold the marker while the crew walks. A paused work challenge stops scouting. Request **Resolve challenge** to settle it. Check the volunteer count, remaining seconds and **Markers used** before and after **F5** and **F9**. The owner recovers any unspent reservation when the plan ends. A contributor outside the crew may leave for other work before handover. **All markers** includes earlier surveys, even after a recall or a failed vote.

## Dissent and game reports

A resident treating a collapsed patient can turn down an invitation to survey. Read the resident's explanation on **Plan** or in their recent memories. A worker who distrusts the planner may also refuse.

Check **K** when an officer or grant is challenged. The first entry describes the temporary effect on scouting or a marker. **Resolve challenge** records the final count. Look at nearby listeners' memories and trust in the planner or recalled officer. Someone outside hearing range can keep a different opinion even after the survey closes.

* On **Plan**, use **G** to select **Report poor hunting returns** and **V** to ask an adult to speak. Look for **Poor returns** in the inspector. Two witnessed misses can prompt a warning. A settler who accepted a report in conversation can also speak. Nearby campmates remember the warning for 120 simulation seconds. They may leave a hare alone even without a charter.
* Choose a coordinator who heard the report and has work authority. Select **Rest hare snares**. **J** switches between 120 and 60 seconds. **V** asks the usual authorized voters. A hungry councillor may turn down a long rest and accept a shorter one. Check **Snare support** and propose a revision after a rejection.
* Watch a settler with Snaring, a stick and fibre meet a hare. A hungry hunter who heard the result may still snare it and explain why. Someone who missed the vote can follow a private warning. **Challenge work** applies the charter's interim rule. Revocation or loss of the voting mandate ends the limit. The limit also expires at the end of the grant.

## Observer controls

Close menus with **Esc** before using world shortcuts. During setup **1**, **2** and **3** select 1, 8 and 30 settlers. **B** cycles landscapes. Click the seed, type a number and press **Enter** to finish editing it.

Fresh camps use terrain generation 3. Keep the biome, roster and tree density fixed and change the seed with **Left** or **Right** to compare the shoreline, timber stands and walk to berries. **F7** rebuilds the preview from the roster preset. During play **R** starts a new seed with the current biome and tree density. **F9** and **F10** restore the saved layout.

| Goal | During play |
| --- | --- |
| Control time | **Space** pauses or resumes at 1×. While paused, **.** advances one step. **1**, **2**, **3** request 1×, 5× and 25×. Dialogue can slow play to 1×. Hover over the clock to check progress. |
| Move the camera | Drag with the middle button over the world or use the arrow keys to pan. Roll the wheel to zoom. **Q** and **E** orbit. **Page Up** and **Page Down** tilt. |
| Inspect | Left-click a settler, animal, resource or structure. **Z** cycles overlapping targets. Click a settler and press **Tab** to cycle inspector pages. **[** and **]** change settlers. |
| Track movement | **F** toggles follow for the selected settler or animal. Pan to release. **Home** centres once and ends follow. |
| Read the village record | **F2** toggles the village panel. **K** opens the Chronicle. Switch between **Events**, **Meetings** and **Group chats**. |
| Edit a settler | Pause play and select a settler. Press **F4** to start editing and **F4** again to finish. |
| Save and return | **F5** saves the camp manually. **F9** loads a manual save. **F10** loads a daily autosave once one exists. In **Saves**, select the world and checkpoint before loading. Save before **N** opens fresh setup. |
| Change the view | **F1** shows help. **F8** opens settings. **F3** toggles debug information. **H** hides or restores the interface. **Esc** closes the current view, then opens the pause menu. |

In **Pack**, **Equipped** shows which carrying space the settler uses (pockets, basket or pack). Compare litres used with capacity, carried mass and fatigue. **Overloaded** warns of slower travel and higher injury risk. **Owned gear** counts equipped items and gear the settler has put down. Use **Next** and **Previous** to browse the contents. Settlers who know Rope can spend one fibre and 12 seconds trying to weave a basket. Settlers decide whether to change gear, accept an overload or put goods down. Settlers can retrieve their own goods when they return to the spot.

## Follow a home from stakes to shelter

Click the stakes to see a reserved lot. Watch the builder bring wood to the pile, then compare stored timber with boards already fitted. Inspect the finished building for beds and check the resident’s **Home** page for a sleeping place. After rain, compare **Damp** on the building with damp clothing and warmth on **Body**.

Open **Home** to see who holds the site title and when a proposal expires. The builder starts as the sole holder. **Invite** offers a guest a bed if the shelter is safe and has room. Holders can offer each permission separately using **grant-passage**, **grant-use**, **grant-alteration** and **grant-extraction**. A visitor with use rights can cook at the hearth with their own food and sticks. The rack stays under its custodian’s control.

Nearby settlers using local rules can propose **share-title** to add a holder or **transfer-title** to replace all holders. The number in **share-title-1** identifies the original builder by person number. The first request starts one 20-second window for the recipient to accept and every holder to approve the same change. All parties must still be present in the community and willing when the change takes effect. A refusal clears the proposal. If time runs out, holders can start again.

After a transfer, the original builder needs **grant-alteration** to resume construction or repairs. Interrupted fittings return reserved materials to the builder’s pack. The transfer leaves pack contents and bed assignments intact. See [camp compatibility](saves.md#camp-compatibility) for the local save format.

Use **Bonds** to see who shares supplies, **Inner thought** to read a settler’s decisions and **Tech tree** to see what they know.

Select a settler and open **World → Currency** to see their home camp’s bronze work, completed exchanges and charter. **Ask for a vote** invites willing adults in that camp to vote. **Payments** shows its holders, reserve and receipts.

Open **World status** to compare the village’s goals and age history. Each settler can accept a job, suggest another or refuse. The Chronicle records how the work unfolds.

## Watch an encounter

When a boar defends its territory, a hungry bear charges or two settlers fight, watch the encounter panel for each turn and the outcome. A defender can guard, strike or withdraw. A rival can also try to calm the fight. A nearby helper can cover the defender, distract the animal or stand clear.

In continuous play, the defender, opponent and any helper hold their positions while the current actor considers a reply. Hunger, thirst and fatigue still change. Watch a scout keep walking or a builder continue work. When several settlers spot the same predator, one witness considers whether to stop. The others keep their own choices about work and requests.

A change in range, visibility or readiness can invalidate a reply. Loading a checkpoint discards the old request and resumes the saved turn. Offline rules choose actions when models are disabled or a continuous request falls back. In strict mode, the game holds the clock for a reply. Press **Space** to pause or resume play.

## Read a settler’s posture

Press **F** to follow a settler and **H** to hide the interface. A tired settler lowers their head and shoulders. A rust-coloured cuff marks a wound. Watch the helper crouch during first aid. A linen wrap appears when the wound is dressed and disappears when it clears. The settler may still limp until the injury heals. When relatives learn of a loss, look for a bowed head and a hand drawn toward the chest.

## Work away from home

Follow an adult with a household partner, a stone axe and a visible ore vein. In offline play a short route favours an extra sleeping bay at a crowded home or a daily commute. A temporary camp lets the miner work up to three loads before walking home. Watch the original bed stay assigned. If the water or meal supply runs short, the worker can stay based at home.

At a rich distant seam, a volunteer with building knowledge and enough visible timber can survey a nearby lot. The volunteer gives up their guest bed only when the lot passes the normal construction checks. Watch them walk to the new site and collect and fit timber. Their partner keeps their own place and can decline work or moving. The household agreement continues across the two sites.

On **Plan**, read the village name and founder number. Founders can choose **name-for-family** or **name-for-copper** near their own lot. A second willing household builder can join after meeting a resident. At finished homes the miners can invite one nearby willing village neighbour to work the vein. Each uses their own pack. The camp roster, council, votes and site permissions still follow their original records.

Ordinary play keeps population growth off. In the [controlled family review](validation.md#family-motion), the tunic changes gradually through pregnancy and eases back during recovery. Moving house or changing caregivers preserves that progress. **Body** shows the stage and due time from the simulation clock.

### Watch the household choose an entrance

Homes from older saves start with an open entrance. Settlers can keep it open for free to save time and supplies. Later, the builder of a finished home can choose one fitting. Click the building and use **Next** if needed to find **flap** or **door** under **Installed**.

| Fitting | What the builder must know | Supplies from the builder’s pack | Fitting time |
| --- | --- | --- | --- |
| Woven flap | Cordage | 1 fibre from reeds | 12 seconds |
| Lashed wooden door on wooden pivots | Cordage and Joinery | 2 sticks and 1 fibre | 20 seconds, or 16 with a bronze axe |

Under **Offline rules**, builders use spare supplies they already carry and put urgent needs first. If they have a clue to a new skill, they save the sticks and fibre needed to try it, even while gathering the rest or waiting to study. The builder needs alteration rights and both adults in a household must agree throughout the work. If permission lapses, either withdraws consent or the site becomes unsafe, the builder gets the reserved materials back.

The fitting stays through repairs. When settlers dismantle the home, they recover a share of the building’s combined materials.

## Scout for ore

In an ecology camp, try seed 97 and follow a settler beyond the opening bank. Compare access to water, plants, animals and rock in mountain passes, valleys, deserts and swamps.

Each settler learns a seam’s location by seeing it and remembers it after walking away. **Pack** shows how much ore remains only while that settler can see the seam. If another miner takes the last unit, the mining option can disappear even while the settler is away. Loading a save preserves who found each seam and how much ore remains.

## Optional models and speech

Launch again without `-OfflineLock` to allow discovery. Setup can try to start Ollama locally. Select **Offline rules** to keep scripted decisions or click **World model** to choose an available provider. Use **Refresh** to scan again.

- **Ollama** needs an installed local model. To start a cloud-disabled server in a separate PowerShell window, use the commands below. **Hermes** uses a local GGUF file, Node.js and llama-server.
- **ChatGPT via Codex** uses a connected account and plan quota. Selecting it sends character details, observations and conversation context online.
- **M** toggles spoken dialogue during play. Local speech uses [the optional voice installer](../Tools/InstallVoice.ps1).

```powershell
$env:OLLAMA_HOST = '127.0.0.1:11434'
$env:OLLAMA_NO_CLOUD = '1'
$env:OLLAMA_MAX_LOADED_MODELS = '1'
ollama serve
```

### Daily calls

Open **F8 → Activity** in setup to switch between unlimited calls and 124 calls per 720 world seconds. You can also launch a new clearing with **-CallsPerDay=12** to try twelve calls. The game starts with the limit off. The choice applies to continuous play. Strict mode always waits for the provider. Offline play uses rules and spends zero calls.

Camps share the same limit. Each model request counts when sent. A correction costs another call, a shared sighting costs one, and an interrupted request keeps its charge. Dispatch order follows danger and personal needs. Equal priorities favour the camp with fewer calls today and rotate through residents. Each resident retains a private prompt. A call means one attempted decision, regardless of tokens, price or success.

Once the allowance runs out, new decisions use the local rules immediately. A provider can still finish a request it already received. The next 720-second boundary restores the allowance. Open **F8 → Activity** during play to see each camp’s calls and choices deferred to rules for the current day. **F5** and **F9** preserve the allowance and camp totals.

In continuous mode, while the clock runs, a queued local request can start between simulation steps. The queue waits at least 150 ms after each local reply, including one that returns after cancellation. The simulation checks and applies replies only at the next decision update.

Other settlers keep working while a request stalls. If everyone is waiting for routine decisions, the clock holds after eight simulation seconds. Encounter turns use the existing queue and provider timeouts while the world keeps moving. Strict mode waits immediately and keeps individual choices.

For a stalled strict session, open **F8** and choose the offline lock or continuous mode to let rules take over. Check a settler’s **Model** page to see how they made a choice.

Each settler’s model uses their own observations and memories. Nearby contacts can include names and relationships, while other settlers’ reasons stay private. Only when rest is available does the prompt describe the settler’s **Rest conditions** before listing choices. It reports whether hunger or thirst interrupts recovery. Otherwise, it describes any remaining fatigue and need for warmth.

In the [earlier comparison](../Evidence/Population.md#local-recovery-information--202), strict mode missed the speed target and both model modes recorded waits over eight seconds. The current wording has yet to be measured.
