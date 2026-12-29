# Exterior rack migration reference (#219)

The reference is a synthetic, offline one-resident camp. The [writer](../Tools/Construction/RackCustody.cpp) uses the historical headers at acd13f39c44989cf473c1cc7b593c63bf30816f9, like [Legacy.ps1](../Tools/Integration/Legacy.ps1). The reader uses the checkout under review. No user slot, screenshots, service or model are involved.

## Reproduce

From the repository root in an x64 MSVC developer PowerShell, run `./Tools/Construction/RackCustody.ps1`. The standalone script needs Git history, tar.exe and C++20 with assertions enabled. It writes the opening save to `Intermediate/Rack219.camp` and the withdrawal and return replay to `Intermediate/Rack219.txt`. Retain both SHA-256 values with the run log. Stop on any compiler error, failed assertion or changed exterior source check. This fixture runs separately from Tools/Check.ps1.

The schema 45 writer starts resident 1 at the finished hut with an empty rack. It moves one stone, two fibre, two sticks and a final stone in that order through moveStock. The reader fills in another order and checks the same historical bytes. The full rack contains two stone, two fibre and two sticks (oak and willow). The resident keeps one fibre. Withdrawal takes willow first. The replay validates the choice, four offline ticks and return against the final snapshot. A second submission of the stale choice must preserve the world. The one-unit move is atomic. Walking away or becoming unavailable before execution blocks it. There is no partially delivered rack load or pending transfer to resume.

[Exterior rendering](../Source/Genisis/Grove.cpp) checks the furniture bit. Both empty and full show two uprights and three horizontal boards or beams at local x = 155 cm. Stock changes the [inspector](../Source/Genisis/UI/WorldInspection.inl) and the [decision menu](../Source/Genisis/Choices.inl). The script checks the exterior builder for direct stock dependencies and uses an explicit stick read as a detection control. This is source evidence. For live comparison, inspect resident 1's rack in the reference camp, then withdraw all six units at the same camera and detail. Record the inspector values and exterior separately. No fresh rendering or pixel comparison is claimed here.

## Offline exterior comparison

From the checkout root under the machine lock, use an x64 MSVC developer PowerShell. Generate the camp first, rebuild the editor from this checkout, then capture with the editor closed.

```powershell
./Tools/Construction/RackCustody.ps1
./Tools/Construction/Exclusive.ps1 Rack219 { Build-Editor }
./Tools/Construction/Exclusive.ps1 Rack219Shots { ./Tools/Construction/RackCapture.ps1 }
```

[Capture](../Tools/Construction/RackCapture.ps1) launches the Development editor hidden with offscreen rendering and isolated user and log directories. Each invocation creates a distinct Saved/Validation/Rack219 run. The editor-only branch requires `-InteriorCheck -OfflineLock -Rack219` and an absolute `-RackOutput=` directory. It restores the generated binary camp, pauses and aims at the legacy rack, then refreshes the geometry after six successful withdrawals. The pack holds 15 volume units and the final two stone, three fibre and two sticks occupy 4.8. Each withdrawal also checks carrying room at execution.

Inspect Observations/Full.png and Empty.png beside Loads.csv. Match the three empty-looking horizontal boards to the measured two units of each kind, then zero of each. The CSV records the actual camera, submitted rack instance and quantities at each request. The script checks the two states in both directions and rejects a camera change. A human must still review both images for occlusion and comparable framing. Run `./Tools/Construction/RackEvidence.ps1 -Folder <observations-directory>` to review retained counts. For the adverse control, `./Tools/Construction/RackEvidence.ps1 -Adverse` must fail when one willow stays in the rack and disappears from the expected pack balance. Either complementary mismatch can appear first.

## Expected balances

| Checkpoint | Person | Rack | Project and ground |
| --- | --- | --- | --- |
| Full historical camp | 1 fibre | 2 stone, 2 fibre, oak, willow | Six house boards |
| First withdrawal | 1 fibre, willow | 2 stone, 2 fibre, oak | Six house boards |
| Round trip | 2 stone, 3 fibre, oak, willow | Empty | Original snapshot |
| Separate lodge before retirement | No free stone, fibre or sticks | 2 stone, 2 fibre, oak, willow | 6 fitted boards, 6 loose bay boards, 3 kit sticks, 2 cords |
| Lodge retired after unsafe footing | 2 stone, 3 fibre | Cleared | Pile of 1 oak, 1 willow, 4 spruce and 8 unsorted |
| Lodge retired after ignition | 2 stone, 3 fibre | Cleared | Same pile minus 1 willow |

[Retirement](../Source/Genisis/Construction/Inventory.inl) returns all loose deliveries and rack contents. The lodge's 72% salvage truncates each installed group independently. Two birch boards, one unsorted fitting and one cord are lost. [Ignition](../Source/Genisis/Construction/Fire.inl) separately spends one rack stick. The probe invokes the ignition boundary, while Tools/FireTest.cpp covers the actual cooking trigger. The fixture starts after furnishing. Furniture construction inputs have already been spent and supply no extra salvage batch. The project fixture follows the retirement boundary directly. It does not time the weather, repair or collapse sequence.

## Migration boundaries

| Destination or action | Single stock owner and boundary |
| --- | --- |
| Indoor shelf, visible bundles, covered outdoor timber | Project the existing resident rack once across views. Schema 26 onward stores counts and species on the resident. No position split is recorded. Keep unsorted units unsorted. |
| Withdrawal, carried basket or pack (#117) | Resident's carried stock after capacity check. Held offers remain with the contributor. |
| Private or shared container (#118) | Existing rack until an authorized handoff exists. #82 title and #35 planning supply context. Guest beds and site access grant no withdrawal. |
| Aging and preservation (#119 and #120) | Current batch holder until a real job consumes it. The rack has no food batch, deadline, cellar or processing slot. |
| Granary (#121), cold storage study (#122) | Contributor retains custody pending an agreed deposit. The study has no inventory. No sharing, spoilage or cooling rule is inferred. |
| Construction and recovery | Project deliveries and fittings stay separate. Collapse returns minerals and fibre to the person and timber to the site pile. Unclaimed legacy sites have no retirement operation here. |

[Journal](../Source/Genisis/Journal.inl) writes only the three rack counts and timber species. Unsupported stock kinds have no rack field on disk. A synthetic unsupported in-memory field cannot be encoded for rejection through this writer. Pre-26 saves have no recorded contents. The existing [furnishing checks](../Tools/FurnishingTest.cpp) cover the empty migration. No evidence here measures editor frame time, longer world advancement, inference load, peak memory or storage scaling.
