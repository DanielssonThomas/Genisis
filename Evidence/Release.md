# Release review on Windows

This is a local review branch from the integrated M5.5 foundation at `67a139d`. Only the foundation has been promoted. The private review folder next to the checkout contains the captures, raw measurements, tested commits, manifests and machine-specific results. The commands below reproduce the work from source. Use a fresh checkout, new labels and an isolated user directory. Keep only one heavy process running under the shared machine lock. All supported scenarios use the same portable rules and at most 30 settlers.

## Build and verify

Use PowerShell 7 from the project root, UE 5.7.4, Visual Studio 2022 C++ tools, Blender 5.3.1 for source checks, FFmpeg and NVIDIA's `nvidia-smi` for telemetry. The PowerShell tools default to the installed UE Python. Start with a clean index and working tree. A fresh archive path is required.

```powershell
$engine='C:/Program Files/Epic Games/UE_5.7/Engine'
$python="$engine/Binaries/ThirdParty/Python3/Win64/python.exe"
& "$engine/Build/BatchFiles/Build.bat" GenisisEditor Win64 Development "-Project=$pwd/Genisis.uproject" -WaitMutex -NoHotReloadFromIDE
./Tools/Check.ps1 -DistanceMeshes
./Tools/Integration/Gates.ps1 -Label SourceAudit
./Tools/Package.ps1 -Configuration Development -Archive Package
./Tools/Package.ps1 -Configuration Shipping -Archive Shipping
$dev="$pwd/Saved/Package/Windows/Genisis/Binaries/Win64/Genisis.exe"
$ship="$pwd/Saved/Shipping/Windows/Genisis/Binaries/Win64/Genisis-Win64-Shipping.exe"
./Tools/Integration/Gates.ps1 -Label PackagedAudit -Game $dev
./Tools/Release/Display.ps1 -Label MenuProof -Game $dev -Scale 135
./Tools/Release/Display.ps1 -Label ShippingMenu -Game $ship
./Tools/Release/Receipts.ps1 -Label ShippingAudit -Game $ship
./Tools/Release/Playback.ps1 -Label FastDialogue -Game $dev
```

The Editor and Development gates still require their original log assertions. The receipt test additionally exercises the same storage, library, queued write and load, follow, inspector, chronicle, pause and speed assertions without depending on Shipping logs. Private profiles prevent cross-run contamination. Keep both Windows folders intact. Use their top-level Genisis.exe to play and the actual binaries above for diagnostics. Online inference, speech synthesis and signed distribution are separate from these checks.

## Reproduce the population study

```powershell
./Tools/Release/Population.ps1 -Calls 86400
```

The 8- and 30-person scenarios run seeds 44 and 473. The default long interval is 1,600 calls. Each interval checks an actual save, restore and forward comparison. Read the CSV headers in Intermediate for timing units. The duplicate trajectory, checkpoint checks and rendering are excluded from the step timer. Requests above 30 check only the constructor guard, with no simulation or timing. The constructor and journal cap, fixed renderer and decision arrays, and 32-bit participant masks rule out raising a single UI number.

## Time the running game

```powershell
./Tools/Release/Capture.ps1 -Game $dev -Label Morning -Scene Day -Camera Overview -Tier 2 -Rate 1 -Seconds 30 -Board
& $python -B Tools/Release/FrameReport.py Saved/Release/Morning/frames.csv
./Tools/Release/Capture.ps1 -Game $dev -Label Sustained -Scene Town -Camera Travel -Tier 2 -Rate 25 -PaceDialogue -Seconds 1800 -Board
./Tools/Release/Capture.ps1 -Game $dev -Label Daylight -Scene Day -Tier 2 -Album
./Tools/Lakeside/Capture.ps1 -Game $dev -Label Return -Mode Zoom -Offscreen -Mature -Population 30 -CampZoom -Range 2 -Tier 2
& $python -B Tools/Lakeside/Continuity.py Saved/Lake/ReturnZoom.mp4
./Tools/Check.ps1 -DistanceMeshes -ReleaseFrames Saved/Release/FastDialogue/frames.csv -Overview Saved/Lake/ReturnZoom/Frame0180.png -ReceiptGame $ship
```

Choose Early (473, eight, 260 calls), Building (44, thirty, 929), Town (44, thirty, 6,400) or Day (44, thirty, 7,650). Each uses the production settlement and construction definitions and steps the world offline before the measurement. The owner is [FieldTrial](../Source/Genisis/Release/FieldTrial.inl). No staged buildings or forced weather. Use Close, Village, Overview or Travel and a tier from 0 to 3. Use a fresh label per capture. The 1080p window renders offscreen with VSync and frame limiting disabled. Keep screenshots, Insights and video encoding out of timed runs. Album mode freezes the same scenario and checks save equality after seven screenshots. Compare Street to Overview at the same seed and time.

The first rows include world creation and warmup. Timing starts at the base row, after the entire warmup. Frame times use wall time between HUD samples. CPU, render and GPU counters may describe adjacent pipeline frames and overlap. Never add them together. The draw and primitive counters can omit indirect instance work. Video budget data comes from DXGI on the game adapter. NVIDIA board memory covers all clients. Use each stream separately. Inspect the worst frame windows and synchronous package events alongside the distributions. One load event alone does not establish a stall.

Request rates 1, 5 and 25. Compare both completed simulation steps and advancing world seconds to elapsed wall time. Reading dialogue at 1× remains the default. Use `-PaceDialogue` to opt in to accelerated reading. Concurrent voice playback, tactical turns and pending decisions can hold the world. The fast offline check requires 25 steps/s within 2%, no synchronous package signals after warmup and at least one conversation. The proposed interactive budgets are 16.7 ms at High 1× and 33.3 ms for a user-selected fallback.

## Local model cases

Start offline without an inference server. For a resident comparison use the same game command with a verified local model kept in memory using Ollama's loopback API, then repeat with continuous generation alongside the offline game. Record residency at both ends and overlapping generation intervals. Only add `-Local` for actual decisions. This mode requires installed local `qwen3-vl:4b-instruct`, a loopback-only server with cloud disabled and a positive game request count. It does not substitute a remote model. Provider replies can change the trajectory. Run model trials on an idle machine, preserving unrelated services and configuration. Exact local run scripts and receipts are included with the private review.

## Recovery

Reopen the clean M6 branch or make a separate worktree from the tested SHA in Build.json. To recover the accepted foundation independently use `git worktree add --detach ../Genisis-Foundation 67a139d` with an unused path. Preserve existing worlds and test only on copies. No save schema change was made for M6. Display and dialogue timing live in GameUserSettings.ini. The previous display keys continue to work. Return to a named preset in F8 to replace a custom mix, or choose Custom to restore it. See [integration evidence](Integration.md) for historical layouts.
