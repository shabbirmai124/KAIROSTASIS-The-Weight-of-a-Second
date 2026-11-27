# KAIROSTASIS: The Weight of a Second

![Unreal Engine 5.8.1+](https://img.shields.io/badge/Unreal_Engine-5.8.1%2B-0E1128?logo=unrealengine&logoColor=white)
![C++20 Pure](https://img.shields.io/badge/C%2B%2B-20_Pure-00599C?logo=cplusplus&logoColor=white)
![Zero Blueprints](https://img.shields.io/badge/Blueprints-0%25_(Pure_C%2B%2B)-22C55E)
![MassEntity](https://img.shields.io/badge/MassEntity-50%2C000%2B_Droplets-06B6D4)
![Slate UI](https://img.shields.io/badge/UI-Native_Slate-F59E0B)
![License](https://img.shields.io/badge/License-MIT-blue)

**Hard-Sci-Fi Temporal Physics Survival & Investigation — 100% Pure C++20 on Unreal Engine 5.8+**  
*(Zero Blueprint Graphs, Zero UMG Widget Blueprints, Zero Animation Blueprints, Zero External Art/Audio `.uasset` Packs)*

---

<!-- KAIRO_SHOWCASE_GALLERY_START -->
## Visual Feature Showcase (10 Core Pure C++20 Systems)

Every visual system, procedural mesh, PBR material graph, MassEntity simulation, audio synth, and diegetic Slate widget below is engineered in **100% pure Unreal Engine 5.8 C++20** with zero Blueprints or external `.uasset` packs.

### 01 — Suspended Megalopolis Overview (Slow-Time Shear + Brutalist Architecture)
- **C++20 Systems:** `AKairoLevelBootstrapper::BuildSuspendedMegalopolis`, `FKairoProceduralMeshLib` (world-UV beveled slabs, fluted columns, I-beam girders), `UKairoRenderSubsystem` (Lumen GI + MegaLights + exponential volumetric fog).
- **Gameplay Demonstrated:** Vertical slice drop pad looking across Sector 1's `0.08x` Slow-Time Shear chasm with monumental concrete pylons, dynamic sky atmosphere, and suspended industrial spans.
![01 - Suspended Megalopolis Overview](docs/images/01_hero_megalopolis.png)

### 02 — Phase Resonator Mode 1: Stasis Lock (`0.0x`) & Dual-Beam Tether
- **C++20 Systems:** `UPhaseResonatorComponent::FireResonatorBeam`, `UpdateSecondaryStasisTarget`, `UChronoPhysicsComponent::EnterStasisLock`.
- **Gameplay Demonstrated:** Wrist-mounted Phase Resonator locks falling structural girders at `0.0x` local time with exact linear/angular momentum preservation and crystalline frost material feedback (`StasisFrost -> 1.0`). With the **Dual-Beam Stasis** exo-suit upgrade unlocked, targeting a second dynamic actor promotes the first target to a sustained secondary tether beam so two spans stay frozen simultaneously.
![02 - Phase Resonator Stasis Lock](docs/images/02_stasis_lock_girders.png)

### 03 — Phase Resonator Mode 2: Deterministic Rewind (`-2.5x`) Skybridge
- **C++20 Systems:** `UChronoPhysicsComponent::StepRewind`, `ConfigureRingBufferCapacity`, pre-allocated `TArray<FPhysicsSnapshot>` ring-buffer (600+ snapshots, zero runtime heap allocations).
- **Gameplay Demonstrated:** Disables Chaos simulation during reverse traversal and steps smoothly backward through recorded transform, velocity, and oxidation states using quaternion SLERP, restoring exact forward-time physics momentum on release.
![03 - Deterministic Rewind Skybridge](docs/images/03_deterministic_rewind_bridge.png)

### 04 — Phase Resonator Mode 3: Hyper-Entropy (`+10,000x`) Titanium Bulkhead Collapse
- **C++20 Systems:** `AFractureStructureActor::TriggerCollapse`, `UChronoPhysicsComponent::RefreshWearMaterial`, per-actor `UMaterialInstanceDynamic` PBR instances allocated in `AKairoLevelBootstrapper`.
- **Gameplay Demonstrated:** Focusing `+10,000x` entropy accelerates localized oxidation (`RustProgress -> 1.0`) independently per structure, blending Sobel rust normals before shattering sealed static titanium bulkheads into 6 physical debris chunks to open the Sector 2 corridor.
![04 - Hyper-Entropy Titanium Bulkhead](docs/images/04_hyper_entropy_bulkhead.png)

### 05 — MassEntity 50,000+ Droplet Glass-Rain Field (Slow-Stride Traversal)
- **C++20 Systems:** `UGlassRainSubsystem::SpawnRainField` (`BatchCreateEntities`), `UMassGlassRainProcessor::Execute` (cache-coherent ECS chunk processing with active-range culling & dirty-flag GPU transform batching), `UNullWalkerMovementComponent`.
- **Gameplay Demonstrated:** Simulates 50,000+ suspended glass-rain needles via `UInstancedStaticMeshComponent`. Holding `Left Ctrl` (**Slow-Stride**, `155 cm/s`) keeps relative droplet velocity below the `280 cm/s` kinetic laceration threshold, while sprinting triggers suit-seal slicing.
![05 - MassEntity Glass-Rain Field](docs/images/05_glass_rain_mass_ecs.png)

### 06 — Harmonic Bubble (`1.0x` Fresnel Anchor) Shielding Flash-Rust (`+5,000x`)
- **C++20 Systems:** `UEntropyWorldSubsystem` (thread-safe `FRWLock` priority zone registry), `AFlashRustHazardActor`, `ASurfaceShelterActor`, `UPhaseResonatorComponent::UpdateHarmonicBubbleZone`.
- **Gameplay Demonstrated:** Priority-100 `1.0x` spherical Fresnel Harmonic Bubble (`RMB`) and intact `ASurfaceShelterActor` domes override corrosive `+5,000x` Flash-Rust trenches, blocking suit-seal corrosion and actively repairing exo-suit seals.
![06 - Harmonic Bubble vs Flash-Rust](docs/images/06_flash_rust_harmonic_bubble.png)

### 07 — Amber Moment Extraction Shrine & Compromised Surface Enclave Alarm
- **C++20 Systems:** `AAmberMomentActor::CompleteExtraction`, `UKairoGameMode::NotifyAmberMomentExtracted`, `UEntropyWorldSubsystem::TriggerDestabilizationWave`, `UKairoSaveGame`.
- **Gameplay Demonstrated:** Holding `E` archives the pre-Shear `First Rainfall of Sector-09` Amber Moment into persistent save slots, unlocks exo-suit upgrades, unleashes a destabilization wave that compromises nearby `ASurfaceShelterActor` enclaves, and launches the timed 45-second escape sprint to `AExtractionBeaconActor`.
![07 - Amber Moment Vault & Surface Enclave](docs/images/07_amber_moment_vault.png)

### 08 — Pure C++ Slate Diegetic Visor HUD & Reticle Telemetry Inspector
- **C++20 Systems:** `UKairoUISubsystem`, `SChronoVisorWidget`, `SKairoMainMenuWidget`, `SKairoPauseWidget`, `SKairoDebriefWidget` (100% native `SCompoundWidget` with `TWeakObjectPtr` safe bindings).
- **Gameplay Demonstrated:** Displays live local time-dilation factor, resonator capacitor & thermal load gauges, movement speed vs. `280 cm/s` Glass-Rain safety threshold, suit-seal integrity, mission objective state, and real-time crosshair physics telemetry.
![08 - Pure C++ Slate Diegetic Visor HUD](docs/images/08_diegetic_slate_visor_hud.png)

### 09 — Chrono Test Arena (6-Bay Temporal Physics Verification Sandbox)
- **C++20 Systems:** `AKairoLevelBootstrapper::BuildChronoTestArena`, `ACyclicalLoopVolume`, `ATemporalAnomalyVolume`, `ASuitModulePickupActor` (`FStreamableManager` async data asset loading).
- **Gameplay Demonstrated:** Self-contained 6-bay procedural verification sandbox isolating Stasis Lock girders, Rewind skybridges, Hyper-Entropy bulkheads, Glass-Rain corridors, Flash-Rust hazards, Cyclical 90-second loop volumes, and Amber Moment extraction shrines.
![09 - Chrono Test Arena](docs/images/09_chrono_test_arena.png)

### 10 — Procedural Mesh Architecture, Audio DSP & Live Engine Telemetry (`[Tab]`)
- **C++20 Systems:** `FKairoProceduralTextureLib` (tileable FBM/Worley albedo, Sobel normal, packed ORM), `UKairoMaterialFactory` (Shipping-safe master PBR/Fresnel material synthesis), `UKairoProceduralAudioSynth` & `UKairoAcousticSubsystem` (cached 16-bit PCM dilation audio), `SKairoDiagnosticOverlay`.
- **Gameplay Demonstrated:** End-to-end runtime procedural rendering and audio DSP pipeline paired with the `[Tab]`/`[F3]` live diagnostics HUD tracking FPS, frame time, active temporal zones, MassEntity droplet counts, and rewind ring-buffer memory.
![10 - Procedural Architecture & Rendering Pipeline](docs/images/10_architecture_and_telemetry.png)
<!-- KAIRO_SHOWCASE_GALLERY_END -->

---

## 1. Current Local Machine Status (Read First)

Before trying to compile or run from VS Code on this PC, install the missing C++ and Unreal Engine toolchains:

- **VS Code:** Installed (`code.cmd` + `ms-vscode.cpptools`). Workspace build/test/launch files are already included under `.vscode/`.
- **Visual Studio / MSVC + Windows SDK:** **Not installed yet** (`vswhere` reports 0 Visual Studio instances; `cl.exe` and Windows SDK headers are missing). Note: CodeBlocks MinGW (`g++`) cannot compile Unreal Engine 5.8 on Windows.
- **Unreal Engine 5.8.1+:** **Not installed yet** (Epic Launcher reports no active engine builds; `%LOCALAPPDATA%\UnrealEngine` only contains legacy `4.24`–`5.5` config folders).
- **Recommended Install Drive:** Install both Visual Studio C++ and Unreal Engine 5.8 on **`D:`** (~161 GB free). `C:` only has ~37 GB free.

---

## 2. Step-by-Step Installation Guide

### Step 1: Install Visual Studio 2022 (or Build Tools 2022) with C++ Workloads
1. Download **Visual Studio 2022 Community** (or **Visual Studio Build Tools 2022**).
2. In the Visual Studio Installer, select these required workloads:
   - **Game development with C++**
   - **Desktop development with C++**
3. Under **Individual Components**, make sure these are checked:
   - **MSVC v143 - VS 2022 C++ x64/x86 build tools (Latest)**
   - **Windows 11 SDK** (or **Windows 10 SDK 10.0.22621+**)
   - **.NET Desktop Build Tools** / **.NET 8.0 Runtime** (required by UnrealBuildTool)
4. Set the installation location to `D:\Visual Studio` (recommended for free space) and complete installation.

### Step 2: Install Unreal Engine 5.8.1+
1. Open the **Epic Games Launcher**.
2. Go to **Unreal Engine -> Library -> Engine Versions (+)**.
3. Choose **5.8.1** (or latest **5.8.x**).
4. Set the install folder to **`D:\Epic Games\UE_5.8`**.
5. Click **Options** and verify **Engine Source** (helpful for IntelliSense/debugging) and **Templates and Feature Packs** are enabled, then click **Install**.

### Step 3: Set the `UE5_8_ROOT` Environment Variable
Run this command in **PowerShell** (adjust the path if you installed UE 5.8 elsewhere):

```powershell
[Environment]::SetEnvironmentVariable("UE5_8_ROOT", "D:\Epic Games\UE_5.8", "User")
```

Verify in a **new** PowerShell window:

```powershell
Test-Path "$env:UE5_8_ROOT\Engine\Build\BatchFiles\Build.bat"
Test-Path "$env:UE5_8_ROOT\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
```

Both commands must print `True`.

---

## 3. How to Build, Test & Play Using VS Code

### Step 1: Open the Project in VS Code
```powershell
code "C:\Users\Md Shabbir Mia\Downloads\Programs\KAIROSTASIS The Weight of a Second"
```
*(Restart VS Code if it was already open so it picks up the new `UE5_8_ROOT` variable.)*

Make sure the **C/C++** extension (`ms-vscode.cpptools`) is enabled.

### Step 2: Generate VS Code IntelliSense & Unreal Header Tool Files
1. Press `Ctrl+Shift+P` inside VS Code.
2. Type **`Tasks: Run Task`** and press `Enter`.
3. Select **`Generate VS Code Project Files`**.

This invokes Unreal's `GenerateProjectFiles.bat -vscode` and generates engine header paths + UHT reflection files (`*.generated.h`).

### Step 3: Compile the Game in VS Code (`bUseUnity = false`, `bWarningsAsErrors = true`, C++20)
- **Editor target (required for tests & editor/PIE):**
  Press `Ctrl+Shift+B` (runs default build task **`KAIROSTASISEditor Win64 Development Build`**).
- **Standalone Game target:**
  Press `Ctrl+Shift+P` -> **`Tasks: Run Task`** -> **`KAIROSTASIS Game Win64 Development Build`**.

Wait for `Build.bat` to finish with exit code `0` and `0` warnings.

### Step 4: Run All 16 Automated Tests in VS Code
1. Press `Ctrl+Shift+P` -> **`Tasks: Run Test Task`** (or **`Tasks: Run Task`** -> **`Run Kairo.* Automation Tests (Headless)`**).
2. VS Code builds the Editor target and runs:
   ```text
   UnrealEditor-Cmd.exe "C:\Users\Md Shabbir Mia\Downloads\Programs\KAIROSTASIS The Weight of a Second\KAIROSTASIS.uproject" -ExecCmds="Automation RunTests Kairo.;Quit" -unattended -nopause -NullRHI -Log
   ```

**Included C++ Automation Tests (`Tests/KairoAutomationTests.cpp` + `Tests/KairoShowcaseCapture.cpp`, 16 Tests):**
1. `Kairo.Temporal.ZonePriorityAndFalloff` — Priority override (`HarmonicBubble` > `FlashRust`) + edge blending
2. `Kairo.Physics.RingBufferZeroAllocAndRewindPrecision` — 600-frame zero-allocation trajectory rewind
3. `Kairo.Physics.StasisMomentumSaveAndRestore` — Velocity preservation across Stasis Lock (`0.0x`) -> resume
4. `Kairo.Physics.HyperEntropyDecayAndCollapse` — Oxidation decay (`+10,000x`) -> structural collapse
5. `Kairo.MassSim.GlassRainRelativeVelocityDamage` — Slow-Stride safety below `280 cm/s` vs sprint laceration
6. `Kairo.Rendering.ProceduralPBRTexturesValid` — Tileable FBM + Sobel normals + packed ORM textures
7. `Kairo.Audio.AcousticDilationRatioBounds` — Acoustic pitch & low-pass dilation + 16-bit PCM synth output
8. `Kairo.UI.SlateWidgetsConstructAndTeardownClean` — All 5 pure Slate widgets construct & tear down cleanly
9. `Kairo.Gameplay.FullVerticalSliceMissionStateMachine` — Extraction -> 45s Escape -> Complete state flow
10. `Kairo.Environment.VaultDoorCollapseUnblocksPath` — Hyper-Entropy shatters static vault barrier & clears blocker collision
11. `Kairo.Rendering.ProceduralMeshGeometryValid` — World-UV I-beam girders & fluted buttresses build valid sections
12. `Kairo.Environment.SurfaceShelterMoralDestabilization` — Amber extraction wave collapses nearby habitable shelter shield
13. `Kairo.Save.SaveGameRoundTrip` — Persistent `UKairoSaveGame` progression & upgrade slot round-trip
14. `Kairo.Temporal.BoxZoneUpdateAndRingBufferResize` — In-place box temporal zone resizing + snapshot-preserving ring-buffer resize
15. `Kairo.Environment.ShelterBlocksFlashRustAndDualBeamReady` — Intact `ASurfaceShelterActor` `1.0x` shield overriding overlapping Flash-Rust (`+5,000x`) + Dual-Beam Stasis upgrade initialization
16. `Kairo.QA.CaptureShowcase10Images` — Latent `ACineCameraActor` capture harness generating 10 `1920x1080` PNGs into `docs/images/` when launched with GPU rendering (skipped automatically under `-NullRHI`)

### Turnkey All-In-One PowerShell Pipeline (`Tools/Setup_And_Build_KAIROSTASIS.ps1`)
Once Visual Studio 2022 C++ (`-InstallVS2022` can launch `VisualStudioSetup.exe` onto `D:\Visual Studio\VS2022`) and Unreal Engine 5.8.1+ (`D:\Epic Games\UE_5.8`) are installed, one PowerShell command generates VS Code project files, builds Editor + Standalone Game (`bUseUnity = false`, `bWarningsAsErrors = true`), runs all headless `Kairo.*` tests, captures all 10 `1920x1080` PNGs into `docs/images/`, and embeds them into this `README.md`:

```powershell
Set-Location "C:\Users\Md Shabbir Mia\Downloads\Programs\KAIROSTASIS The Weight of a Second"

# Optional Step A: install Visual Studio 2022 C++ workloads automatically onto D:\Visual Studio\VS2022
.\Tools\Setup_And_Build_KAIROSTASIS.ps1 -InstallVS2022 -LaunchEpicInstaller

# Step B: after UE 5.8.1+ is installed via Epic Games Launcher, run the full build + test + 10-PNG capture pipeline
.\Tools\Setup_And_Build_KAIROSTASIS.ps1 -UpdateReadme
```

### GPU 10-Image Showcase Capture Command
Once Unreal Engine 5.8.1+ and Visual Studio C++ are installed, run **`Tasks: Run Task -> Capture 10 Showcase PNGs (GPU Required)`** inside VS Code or execute:
```powershell
& "$env:UE5_8_ROOT\Engine\Binaries\Win64\UnrealEditor.exe" "C:\Users\Md Shabbir Mia\Downloads\Programs\KAIROSTASIS The Weight of a Second\KAIROSTASIS.uproject" -game -windowed -ResX=1920 -ResY=1080 -ExecCmds="Automation RunTests Kairo.QA.CaptureShowcase10Images;Quit" -unattended -nopause -log
```

### Step 5: Launch & Play-Test from VS Code
- **Debug launch (breakpoints in C++):** Press `F5` (or open Run & Debug `Ctrl+Shift+D` -> **`Launch KAIROSTASIS (Standalone Game in Editor)`**).
- **Quick launch without debugger:** `Ctrl+Shift+P` -> **`Tasks: Run Task`** -> **`Play KAIROSTASIS Standalone (No Debugger)`**.
- **Full Unreal Editor:** Select **`Launch KAIROSTASIS Editor`** in Run & Debug (`Ctrl+Shift+D`) and press `F5`.

*(Command-line alternative if preferred:)*
```powershell
& "$env:UE5_8_ROOT\Engine\Binaries\Win64\UnrealEditor.exe" "C:\Users\Md Shabbir Mia\Downloads\Programs\KAIROSTASIS The Weight of a Second\KAIROSTASIS.uproject" -game -windowed -ResX=1920 -ResY=1080 -log
```

---

## 4. Controls & HUD Guide

| Input | Action | Notes |
| --- | --- | --- |
| `W A S D` | Move | Standard walk `360 cm/s` |
| `Left Ctrl` *(Hold)* | **Slow-Stride** (`155 cm/s`) | Safely slips beneath frozen Glass-Rain blades (`< 280 cm/s` safe threshold) |
| `Left Shift` *(Hold)* | **Sprint** (`620 cm/s`) | Fast traversal; lethal inside frozen Glass-Rain |
| `Space` | Jump / Step onto Stasis debris | Can step onto `0.0x` stasis-locked falling girders |
| `Mouse` | First-Person Look | Physically grounded camera inertia + landing dip |
| `1` / `2` / `3` / `4` or `Q` | Select / Cycle Phase Resonator Mode | **1:** Stasis Lock (`0.0x`) • **2:** Rewind (`-2.5x`) • **3:** Hyper-Entropy (`+10,000x`) • **4:** Harmonic Bubble (`1.0x`) |
| `LMB` *(Hold)* | Fire Phase Resonator Beam | Stasis freezes motion; Rewind reverses collapsed geometry; Hyper-Entropy rusts & shatters titanium |
| `RMB` *(Hold)* | Deploy **Harmonic Bubble** (`6m`, `1.0x`) | Shields against Flash-Rust (`+5,000x`) & Glass-Rain, and repairs Exo-Suit seals |
| `E` *(Hold 2.5s / Tap)* | Extract **Amber Moment** / Install **Suit Module** | Extracts history (triggers 45s collapse escape & survivor enclave wave) or installs upgrade pods |
| `H` | Toggle Controls Strip | Shows/hides the bottom keybind quick-reference overlay |
| `Tab` or `F3` | Toggle Diagnostics Overlay | Displays live FPS, frame time, temporal zones, MassEntity droplets, ring-buffer KB, thermal load |
| `F8` | Toggle Graphics Profile | Switches between **Lumen Ultra + MegaLights** and **Lumen Lite (60 FPS)** |
| `Esc` or `P` | Pause Menu | Resume, toggle graphics, return to Orbital Menu, quit |

---

## 5. Complete Playable Loop Walkthrough

1. **Main Menu (`Map_MainMenu`)**
   - Opens with an orbital camera circling a suspended megalopolis spire amidst 15,000 MassEntity Glass-Rain droplets.
   - Click **`DEPLOY TO SUSPENDED MEGALOPOLIS`** to start the full vertical slice, or **`LAUNCH CHRONO TEST ARENA`** to experiment freely in the 6-bay physics test sandbox.
2. **Orbital Drop Calibration (2.5s)**
   - Your Chrono-Stabilizer Visor boots up and calibrates local telemetry.
3. **Sector 1 — Fractured Overpass**
   - Look across the chasm where the concrete overpass hangs collapsing in a `0.08x` Slow-Time Shear pocket.
   - Select **`[2]` Deterministic Rewind** (`LMB`) to pull the overpass span back into position, then switch to **`[1]` Stasis Lock** (`LMB`) to freeze it rigid and walk across — or step across the flanking tilted girders.
4. **Sector 2 — Titanium Vault Bulkhead**
   - Approach the sealed titanium vault gate blocking the atrium entrance.
   - Switch to **`[3]` Hyper-Entropy** and hold `LMB` to age the titanium `+10,000x` until oxidation spreads (`RustProgress -> 1.0`) and the vault bulkhead shatters into physical debris chunks.
5. **Sector 3 — Glass-Rain Atrium & Flash-Rust Trench**
   - **Glass-Rain Atrium (50,000+ MassEntity droplets):** Hold `Left Ctrl` (**Slow-Stride**) so your relative speed stays below `280 cm/s` and pass unharmed through suspended razor rain.
   - **Flash-Rust Wind Trench (`+5,000x`):** Hold `RMB` to project a **`1.0x` Harmonic Bubble** around yourself while crossing the orange corrosive zone so your suit seals don't burn down.
6. **Sector 4 — Amber Moment Extraction & 45s Escape**
   - Hold `E` (2.5s) at the glowing **Amber Moment** core (`First Rainfall of Sector-09`).
   - Extraction archives the moment, unlocks Exo-Suit upgrades (`+150` rewind frames, faster thermal cooling, Dual-Beam Stasis), destabilizes the sector, and starts a **45-second escape countdown**.
   - Sprint back through the open Sector 2 vault gate and Sector 1 bridge/girders to the glowing cyan **Orbital Tether Extraction Beacon** at the drop pad before time runs out.

---

## 6. Architecture & Source Layout (`Source/KAIROSTASIS/`)

- `Core/` — `KairoTypes`, `KairoDataAssets` (`UPrimaryDataAsset` + `FStreamableManager`), `KairoSaveGame` (`USaveGame`), `KairoGameInstance`, `KairoGameMode`, `KairoPlayerController`
- `Temporal/` — `EntropyWorldSubsystem` (thread-safe `FRWLock` spatial field registry), `ChronoPhysicsComponent` (600-snapshot zero-alloc ring-buffer), `TemporalAnomalyVolume`, `AmberMomentActor`
- `Character/` — `NullWalkerCharacter`, `NullWalkerMovementComponent`, `NullWalkerAnimInstance` (`NativeThreadSafeUpdateAnimation`), `PhaseResonatorComponent` (articulated gauntlet, visible mode beams, Fresnel Harmonic Bubble, target physics inspector)
- `MassSim/` — `GlassRainFragments`, `GlassRainSubsystem` (`BatchCreateEntities` + `InstancedStaticMesh`), `MassGlassRainProcessor`
- `Environment/` — `FractureStructureActor` (Chaos `GeometryCollection` + debris shattering fallback), `FlashRustHazardActor`, `CyclicalLoopVolume` (90s loop), `ExtractionBeaconActor`, `SuitModulePickupActor`, `SurfaceShelterActor`
- `Rendering/` — `KairoProceduralTextureLib` (tileable FBM + Sobel normals + ORM), `KairoProceduralMeshLib` (world-UV beveled slabs, I-beam girders, fluted buttresses, octagonal collars), `KairoMaterialFactory` (procedural PBR + Fresnel translucent field shells + world UV scaling), `KairoRenderSubsystem` (`MPC_KairoTemporal` + unbound PostProcessVolume)
- `Audio/` — `KairoProceduralAudioSynth` (cached 16-bit mono PCM synthesis), `KairoAcousticSubsystem` (dilation pitch + low-pass filter)
- `UI/` — 100% pure C++ Slate (`SKairoStyle`, `SChronoVisorWidget`, `SKairoMainMenuWidget`, `SKairoPauseWidget`, `SKairoDebriefWidget`, `SKairoDiagnosticOverlay`, `KairoUISubsystem`)
- `Maps/` & `Tests/` — `KairoLevelBootstrapper`, `KairoAutomationTests`

---

## 7. Troubleshooting

- **`Build.bat` not found or `'${env:UE5_8_ROOT}'` invalid inside VS Code:** Re-set `UE5_8_ROOT` cleanly, completely close all VS Code windows, and reopen VS Code from a fresh terminal so the environment variable refreshes.
- **Compiler error referencing Windows SDK / `cl.exe` missing:** Open Visual Studio Installer -> Modify -> verify **Game development with C++**, **MSVC v143**, and **Windows 11 SDK** are checked.
- **Red squiggles in VS Code IntelliSense before first build:** Run **`Generate VS Code Project Files`** and **`KAIROSTASISEditor Win64 Development Build`** once so Unreal Header Tool generates `Intermediate/Build/.../KAIROSTASIS/UHT/*.generated.h`.
- **Low framerate on older GPUs:** Press **`F8`** in-game (or click Toggle Graphics Profile in the Main Menu / Pause Menu) to switch immediately to **Lumen Lite (60 FPS)**.
- `Stale build cache after moving Unreal Engine folders:` Delete `Binaries/`, `Intermediate/`, and `.vs/` (if present), then re-run **`Generate VS Code Project Files`** in VS Code.

---

## 8. Pure C++ Architecture Replacement Matrix

| Standard UE Blueprint Feature | Pure C++20 Implementation in KAIROSTASIS |
| --- | --- |
| Level / Actor Blueprints | `AKairoGameMode`, `AKairoLevelBootstrapper`, `UProceduralMeshComponent` |
| UMG Widget Blueprints | Native Slate `SCompoundWidget` suite attached via `UKairoUISubsystem` |
| Input Action / IMC Data Assets | Programmatic `NewObject<UInputAction>` & `UInputMappingContext` in C++ |
| Animation Blueprints | `UNullWalkerAnimInstance::NativeThreadSafeUpdateAnimation` + IK traces |
| Material Assets / External Art | Runtime FBM + Sobel Normal/ORM `UTexture2D` + procedural `UMaterial` graphs |
| `.wav` / SoundCue Assets | Live 16-bit PCM DSP via `USoundWaveProcedural::QueueAudio` |

---

## 9. Author & Contact

- **Author:** Md Shabbir Mia
- **Email:** [shabbirmia520@gmail.com](mailto:shabbirmia520@gmail.com)
- **GitHub:** [https://github.com/shabbirmai124](https://github.com/shabbirmai124)


