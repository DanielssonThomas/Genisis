# Windows engine qualification for #253

Use stock **UE 5.9.0 CL 61469031**. Epic uses the series ID 5.9 in Genisis.uproject. [Engine.ps1](../Tools/Engine.ps1) validates the patch and changelist in Engine/Build/Build.version. Set GENISIS_UE_ROOT to the installation directory for a custom location. Build from a clean checkout with Visual Studio 2022 17.14, Game development with C++, MSVC 14.44.35207 and SDK 10.0.26100.0. Run the [validation commands](validation.md) before packaging. Keep local saves and previous archives separate.

| Epic promoted build | Install root | CL / compatible CL |
|---|---|---|
| ++UE5+Release-5.7 (5.7.4) | C:\Program Files\Epic Games\UE_5.7 | 51494982 / 47537391 |
| ++UE5+Release-5.9 (5.9.0) | D:\Epic Games\UE_5.9 | 61469031 / 0 |

Both report IsLicenseeVersion 0. Free before installation was 35,136,401,408 bytes on C and 194,470,346,752 on D. Epic quoted approximately 9,500,000,000 download and 31,300,000,000 installed bytes (rounded GB). Allow separate staging, caches, packages and comparison copies. During final checks 30.55 GB and 145.26 GB remained.

## Compatibility

* Both targets use V8 build settings. Explicit JSON key views resolve overloads. The older include order still emits an upgrade advisory. Keep deprecated editor utility calls under review when changing map generation.
* PythonScriptPlugin stays editor-only, AndroidFileServer disabled. Use bundled Python 3.13.17 under Python3/3.13/Win64 instead of 3.11.8. Voice dependencies target their own runtime. No simulation, schema, rendering or network defaults changed.
* Run material import offscreen with commandlet rendering enabled only on disposable copies. Both inventories had 43 outputs and ten bind-pose warnings each. Reopening passed. The engine Niagara wireframe shader retry did not block cook. The 291-file accepted inventory matched. Preserve hashed scripts and source assets even where comments describe older tools.
* The log reader recognizes only three complete frame-zero UnifiedErrorTest samples. Real errors and missing pass records still fail. The non-realtime audio factory was inspected against the new stock build. Live mixer timing needs its own authorized capture.

## Offline population comparison

Run ./Tools/Route.ps1 population -Label Matched253 -Policy offline -Speed 1 -MatchWindow with a fresh label per checkout. Control 280e683 and candidate cadbf7b used seed 731, 30 adults, 165 s pre-roll, at least 60 s warm-up, steps 226 through 406, 1920x1080 Medium 100%, VSync off. Same i7-14700K, RTX 4070 SUPER 610.88 and 32 GB host.

| Metric | 5.7.4 | 5.9.0 |
|---|---:|---:|
| FPS |254.30|250.33|
| Frame p50 / p95 / p99 ms |3.833 / 5.189 / 5.830|3.931 / 5.526 / 6.372|
| CPU simulation p95 ms |0.0029|0.0036|
| GPU mean / p95 ms |3.688 / 4.768|3.668 / 4.504|
| Peak RSS / VRAM MiB |2761 / 4423|3187 / 5085|
| World s/s / peak backlog |0.999984 / 1|0.999980 / 1|
| Hitches / model calls / errors |0 / 0 / 0|0 / 0 / 0|
| Decisions in window / replay bytes |389 / 246259|389 / 246259|

Each cell below gives approximate FPS, frame p50/p95/p99 ms, GPU p95 ms and peak RSS MiB per 36 s leg. VRAM samples cover the whole process.

| Steps | 5.7.4 | 5.9.0 |
|---|---|---|
|226-262|254.7, 3.91/4.74/5.26, 4.11, 2739|255.5, 3.89/5.24/5.94, 4.13, 3150|
|262-298|254.9, 3.90/4.65/5.05, 4.01, 2761|251.2, 3.95/5.30/6.00, 4.17, 3187|
|298-334|278.5, 3.57/4.30/4.63, 3.70, 2744|262.1, 3.76/5.21/6.09, 4.30, 3152|
|334-370|278.9, 3.56/4.29/4.64, 3.70, 2741|265.3, 3.71/5.24/6.19, 4.29, 3129|
|370-406|204.6, 4.84/5.88/6.46, 5.22, 2735|217.7, 4.56/6.20/7.06, 5.15, 3141|

One paired profile showed 1.6% lower FPS and 426/662 MiB more RAM/VRAM with stable world advancement. Keep the 1–30 range and existing gates. Continuous, strict, paid inference and unrelated historical routes have no new paired result.

Both replay checks matched through 406 steps and 1,099 decisions. SHA256 was 552D3DA678E848873090A741E54981E698A1BE1FAFD11DE695235F7E9D60CB98. Both editor suites passed nine gates, as did the candidate package. Legacy coverage included 18 historical saves. Offline journey reload delivered three with actor 6 at step 356 on both packages. Retain Saved/Routes/Matched253, Saved/Qualification253 and Saved/Validation locally with their builds.

## Experimental tools

Codex used a local MCP client against loopback 127.0.0.1 port 18753 with read access to GetCameraTransform. This verifies viewport pose only. Insights MCP 1.7.6 over stdio read nine frames from a 6.08 s trace. Invalid calls and a missing trace returned isError. See Viewport.json and Insights.json in Qualification253. No permanent Codex server registration. Keep remote access blocked including editor trace port 1985. Allow only named reads, check transport and tool errors, and treat arbitrary Python as write-capable. Use isolated copies and explicit approval for edits.

Future experiments can measure Mass animation at distance against individual readability, Nanite vegetation culling against visibility and GPU cost, and Lumen Lite against indoor lighting quality and frame budget. Keep authoritative simulation and accepted art fixed for comparisons.

## Rollback

Keep the pre-upgrade revision bd1f1a3 (#252), original saves, packages and assets. After removal, restore exact 5.7.4 from a trusted distribution before rebuilding. Use git worktree add --detach D:/GenisisRollback bd1f1a3 with an unused path. Clear any engine override in that shell, use separate user data and rebuild per that revision. Never load resaved 5.9 content into 5.7. Rehearsed on the isolated old checkout with Play.cmd -FromSource -CheckOnly and the old package with -OfflineLock -CampPartitionCheck -JourneyCheck and a fresh -UserDir. Delivery matched at 356 and CampPartition passed. Reinstallation itself was not tested.
