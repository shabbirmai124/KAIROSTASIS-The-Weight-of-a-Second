# BUILD_LEDGER — KAIROSTASIS: The Weight of a Second

**Author:** Md Shabbir Mia (`shabbirmia520@gmail.com`) — [https://github.com/shabbirmai124](https://github.com/shabbirmai124)  
**Target Engine:** Unreal Engine 5.8 (`BuildSettingsVersion.V7`, `EngineIncludeOrderVersion.Latest`, C++20, Non-Unity `bUseUnity = false`, `bWarningsAsErrors = true`)  
**Architecture Standard:** 100% Pure C++20 (Zero Blueprint Graphs, Zero UMG Widget Blueprints, Zero Animation Blueprints, Zero Web/Non-UE Files)

---

## Local Environment & Verification Status (2026-11-26)

| Gate / Check | Status | Observed Local Evidence |
| --- | --- | --- |
| **UE 5.8.1+ Local Engine** | **BLOCKED (Not Installed)** | `C:\ProgramData\Epic\UnrealEngineLauncher\LauncherInstalled.dat` is `{"InstallationList": []}`. `UnrealEditor` and `UnrealBuildTool` are not present on `C:\`, `D:\`, `E:\`, `F:\`, or `H:\`. (`AppData\Local\UnrealEngine` contains only old `4.24`–`5.5` `Saved` config/crash folders.) |
| **MSVC / Windows SDK C++ Toolchain** | **BLOCKED (Not Installed)** | `vswhere.exe -all -products * -format json` returned `[]`. `C:\Program Files\Microsoft Visual Studio\18` and `D:\Visual Studio` are empty; `cl.exe` and `msbuild` are not installed. |
| **VS Code IDE Integration** | **READY** | `code.cmd` detected (`%LOCALAPPDATA%\Programs\Microsoft VS Code\bin\code.cmd`). Added `.vscode/tasks.json`, `.vscode/launch.json`, `.vscode/c_cpp_properties.json`, `.vscode/settings.json` configured via `UE5_8_ROOT`. |
| **UBT Non-Unity Compile (Editor & Game)** | **NOT RUN — BLOCKED** | Blocked on missing `UE5_8_ROOT\Engine\Build\BatchFiles\Build.bat` and `cl.exe`. Zero UBT compile claims made. |
| **Unreal Automation Suite (`Kairo.*`, 16 tests)** | **NOT RUN — BLOCKED** | Blocked on missing `UnrealEditor-Cmd.exe`. |
| **Static Audit (Post-Pass #2)** | **PASS** | 100% Pure UE 5.8 C++20 repository (zero TypeScript/HTML/CSS/JS/Python/Node/Bun files), valid `.uproject` JSON, 16 `IMPLEMENT_SIMPLE_AUTOMATION_TEST` tests, balanced `{}`/`()`/`#if`–`#endif`, resolved local includes, and 10 verified PNG showcase images in `docs/images/`. |

---

## Bugs Fixed in Code & Architecture Audit

1. **`Rendering/KairoMaterialFactory.cpp` & `KairoProceduralTextureLib.h/.cpp`:**
   - Removed non-existent `#include "Materials/MaterialEditorOnlyData.h"` (defined in `Materials/Material.h` in UE 5).
   - Fixed `!WITH_EDITORONLY_DATA` (`#else`) unreferenced parameter warnings (`C4100` under `bWarningsAsErrors = true`) and added `/Engine/BasicShapes/BasicShapeMaterial` fallback MID support for standalone builds.
   - Passed explicit `TextureCompressionSettings` (`TC_Normalmap` for normal maps, `TC_Default` for sRGB albedo, `TC_VectorDisplacementmap` for linear packed ORM) so `SAMPLERTYPE_Normal` matches UE Material Compiler validation.
   - Wired `TintColor`, `RustProgress` (albedo + normal blending), `StasisFrost` (frost albedo/emissive + ice roughness `0.12`), and `ChronoDistortion` via `FExpressionInput::Connect` + `ForceRecompileForRendering()` and master `UMaterial*` caching.
2. **`MassSim/MassGlassRainProcessor.cpp` & `GlassRainSubsystem.cpp`:**
   - Added `EntityQuery.Initialize(EntityManager)` inside `ConfigureQueries(const TSharedRef<FMassEntityManager>&)`.
   - Updated `EntityQuery.ForEachEntityChunk(Context, ...)` (removing deprecated `EntityManager` argument for UE 5.6–5.8 warnings-as-errors compatibility).
   - Retained `BatchCreateEntities` `CreationContext` handle across fragment initialization via `FMassEntityView` (`MassEntityView.h`).
3. **`Maps/KairoLevelBootstrapper.h/.cpp` & `Core/KairoGameMode.cpp`:**
   - Replaced invalid `bAtmosphereSunLight = true` with `LightComp->SetAtmosphereSunLight(true)`; replaced direct field writes with `SkyComp->SetMobility(EComponentMobility::Movable)`, `SkyComp->SetRealTimeCapture(true)`, and `FogComp->SetVolumetricFog(true)`.
   - Fixed `BuildSuspendedMegalopolis()` Sector 1 overpass soft-lock by placing a `0.08x` `SlowTimeShear` zone, a lower catch-pier at `Z = -280`, and reachable stepped flanking girders (`Z = 42..92`).
   - Added Sector 3 side parapets (`Y = ±560`) and expanded `FlashRustHazardActor` radius (`520 cm`) so traversal requires `[RMB] Harmonic Bubble`.
   - Wired `TintColor` in `SpawnArchitecturalBlock`, tracked `LastSpawnedPlayerStart` for deterministic `RestartPlayerAtPlayerStart`, and restored view target on non-menu map transitions.
4. **`Environment/FractureStructureActor.h/.cpp` & `Temporal/ChronoPhysicsComponent.h/.cpp`:**
   - Fixed static bulkhead `VaultDoor` collapse blocking doorways permanently: resting barriers (`bStartedStaticBarrier`) now shatter into 6 dynamic physics debris chunks and disable main blocker collision on collapse.
   - Added `UChronoPhysicsComponent::RefreshWearMaterial()` + `SeedInitialSnapshot()` + fixed `bShouldSimulateInForwardTime` across `StasisLock -> Rewind -> Forward` transitions.
5. **`Character/NullWalkerCharacter.h/.cpp`, `PhaseResonatorComponent.h/.cpp`, `NullWalkerAnimInstance.cpp`, `NullWalkerMovementComponent.cpp`, `Core/KairoPlayerController.cpp`:**
   - Added explicit `Engine/HitResult.h` and `CollisionQueryParams.h` includes for strict UE 5.8 non-Unity IWYU compilation.
   - Suppressed gameplay movement, camera look, and Phase Resonator triggers while `MainMenu`, `Pause`, or `Debrief` UI overlays are open (`OnPossess` + `ApplyGameInputMode`).
   - Added emissive / PBR materials to `PhaseResonatorComponent` wrist emitter, `AmberMomentActor` shell, and `ExtractionBeaconActor` pad + tether beam.
6. **`Audio/KairoProceduralAudioSynth.h/.cpp` & `KairoAcousticSubsystem.cpp`:**
   - Set `Wave->bLooping = false` alongside `INDEFINITELY_LOOPING_DURATION` on streaming `USoundWaveProcedural` tracks refilled via `OnSoundWaveProceduralUnderflow`.
   - Added thread-safe PCM cache (`GetOrSynthesizeCachedPCM`) so footsteps and impacts avoid per-trigger synthesis stalls and asset leaks.
7. **`Core/KairoTypes.h`, `KairoPlayerController.h/.cpp`, `Tests/KairoAutomationTests.cpp`, & `Tests/KairoShowcaseCapture.cpp`:**
   - Added `LexToString(EMissionState)` and `LexToString(EPhaseResonatorMode)`.
   - Assigned `/Engine/BasicShapes/Cube.Cube`, `Movable` mobility, and `PhysicsActor` collision profile in `FKairoStasisMomentumTest` so Chaos initializes a real physics body.
   - Added `SetDiagnosticOverlayEnabled(bool)` on `AKairoPlayerController`, fixed `SampledAimPitch` `double->float` cast in `NullWalkerAnimInstance.cpp`, switched ORM channel binding in `KairoMaterialFactory.cpp` to inspect `UMaterialExpressionTextureSample::GetOutputs()`, and hardened `KairoShowcaseCapture.cpp` (`TWeakObjectPtr<ACineCameraActor>`, 15-frame Lumen/Bubble settle, async `FScreenshotRequest::IsScreenshotRequested()` flush wait, and clean teardown).
   - Added `Tools/Setup_And_Build_KAIROSTASIS.ps1` + VS Code task **`Full Turnkey Pipeline (Build + Headless Tests + 10 PNGs + README)`** for one-shot toolchain check/VS install/UBT build/headless tests/GPU capture/README update.
8. **Deep C++20 Bug-Fix & Hardening Pass (2026-11-26):**
   - **`KAIROSTASIS.uproject`:** Enabled `"ProceduralMeshComponent"` plugin to match `KAIROSTASIS.Build.cs` module dependency.
   - **`Core/KairoPlayerController.cpp`:** Fixed reference-counted `SetIgnoreMoveInput`/`SetIgnoreLookInput` permanent input-lock bug by calling `ResetIgnoreMoveInput()`/`ResetIgnoreLookInput()` before applying suppression in `OnPossess` and `ApplyGameInputMode`; silenced `C4100` warnings on global input handlers.
   - **`Character/NullWalkerCharacter.h/.cpp` & `Temporal/AmberMomentActor.h`:** Added `EndPlay()` delegate cleanup for `UKairoGameInstance::OnSuitUpgradesChanged`, exposed `AAmberMomentActor::GetEscapeSequenceDurationSeconds()` instead of hardcoding `45.0f`, canceled partial extraction when walking out of range while holding `E`, and silenced all 7 `C4100` unreferenced `Value` warnings.
   - **`Character/PhaseResonatorComponent.cpp`:** Wired `bDualBeamStasisUnlocked` into `FireResonatorBeam` (expanded `340 cm` stasis lock radius, `0.45s` override duration, and simultaneous secondary lock on adjacent `UChronoPhysicsComponent` actors).
   - **`Temporal/EntropyWorldSubsystem.h/.cpp`, `TemporalAnomalyVolume.cpp`, `Environment/CyclicalLoopVolume.cpp`, `SurfaceShelterActor.cpp`:** Added `UpdateBoxTemporalZone`, synced configured box extents (`CyclicalLoopVolume`) and shelter radii (`SurfaceShelterActor`) after `BeginPlay`, and matched `TemporalAnomalyVolume` boundary mesh (`Cube` vs `Sphere`) and pulsing updates to `ZoneShape`.
   - **`Temporal/ChronoPhysicsComponent.cpp`:** Preserved chronological snapshots when resizing `HistoryBuffer` via `ConfigureRingBufferCapacity`, and fixed forward-time physics resumption after rewind on collapsed physics girders.
   - **`Audio/KairoAcousticSubsystem.cpp`:** Destroyed non-auto-destroying `UAudioComponent` instances on resonator mode switch and `Deinitialize()` to eliminate component leaks.
   - **`MassSim/MassGlassRainProcessor.cpp` & `GlassRainSubsystem.cpp`:** Added X/Y field wrap-around bounds, skipped redundant 50,000-instance `CommitInstanceTransforms()` GPU uploads when all droplets are frozen/unchanged, and silenced `C4100`/`C4189` warnings.
   - **`UI/KairoUISubsystem.cpp`, `SKairoMainMenuWidget.cpp`, `SKairoPauseWidget.cpp`, `SKairoDebriefWidget.cpp`:** Replaced raw `[this]` captures in Slate attribute lambdas with `TWeakObjectPtr<UKairoUISubsystem>` and captured button click delegates by value to eliminate widget teardown use-after-free risks.
   - **`Rendering/KairoMaterialFactory.cpp`, `Core/KairoGameInstance.cpp`, `Core/KairoGameMode.cpp`, `Environment/FlashRustHazardActor.cpp`, `Environment/FractureStructureActor.cpp`:** Deferred `AddToRoot()` until `EditorData` validation, canceled prior `ActiveModuleLoadHandle` before async reload, refreshed compromised shelter count in `CompleteMission`, removed duplicate `HazardShellMesh` block, and silenced `C4100` in `HandleChaosBreakEvent`.
   - **`Tests/KairoAutomationTests.cpp`:** Fixed `!WITH_EDITOR` `C4100` error in `ReleaseTestWorld`, silenced `Parameters` across all tests, and added 15th automation test `Kairo.Temporal.BoxZoneUpdateAndRingBufferResize`.
   - **`docs/images/` & `README.md`:** Added all 10 high-resolution PNG showcase images (`01_hero_megalopolis.png`–`10_architecture_and_telemetry.png`) and embedded them cleanly into `README.md`.
9. **Deep C++20 Bug-Fix & Hardening Pass #2 (2026-11-27):**
   - **`Character/PhaseResonatorComponent.h/.cpp`:** Implemented full persistent **Dual-Beam Stasis** (`SecondaryBeamMesh`, `SecondaryImpactOrbMesh`, `LockedPrimaryTarget`, `LockedSecondaryTarget`, `ActiveSecondaryBeamZoneId`, `UpdateSecondaryStasisTarget`, `ClearSecondaryBeamZone`) so targeting a second `UChronoPhysicsComponent` actor while Dual-Beam Stasis is unlocked promotes the first target to a sustained `0.0x` secondary beam tether without dropping the first lock.
   - **`Maps/KairoLevelBootstrapper.cpp`:** Fixed shared `UMaterialInstanceDynamic` mutation bug where `AFractureStructureActor` actors (`StasisGirder`, `RewindBridge`, `Bulkhead`, `OverpassSpan`, `VaultDoor`, `EscapeBeam`) shared global concrete/titanium MIDs (causing rust or frost on one actor to mutate the entire level) by allocating dedicated per-actor MIDs before `ConfigureStructure`.
   - **`Environment/FlashRustHazardActor.cpp` & `Character/NullWalkerCharacter.h/.cpp`:** Integrated `UEntropyWorldSubsystem::GetLocalTimeScaleAt` shielding check (`> 10.0f`) and `ANullWalkerCharacter::IsInsideSafeHarmonicShelter()` so intact `ASurfaceShelterActor` `1.0x` safe domes reliably block Flash-Rust/Glass-Rain damage and repair exo-suit seals.
   - **`Rendering/KairoMaterialFactory.cpp`:** Added explicit Shipping-build (`!WITH_EDITORONLY_DATA`) null-checks on `FallbackBasicMat->GetMaterial()` and `MasterMat` so packaged builds never dereference null fallback materials.
   - **`MassSim/MassGlassRainProcessor.cpp`:** Added `3800 cm` active-range distance culling around the player pawn alongside dirty-flag GPU transform batching.
   - **`Source/KAIROSTASIS.Target.cs` & `KAIROSTASISEditor.Target.cs`:** Switched `IncludeOrderVersion` to `EngineIncludeOrderVersion.Latest` for UE 5.8 forward header compatibility.
   - **`Tests/KairoAutomationTests.cpp`:** Added 16th C++ automation test `Kairo.Environment.ShelterBlocksFlashRustAndDualBeamReady`.
   - **Author & Contact Completion:** Completed `Md Shabbir Mia <shabbirmia520@gmail.com>` across `LICENSE`, `Config/DefaultGame.ini`, `README.md`, `BUILD_LEDGER.md`, `Target.cs`, and `Tools/Setup_And_Build_KAIROSTASIS.ps1` (with portable `$env:USERPROFILE` path).

---

## Pure C++20 File Manifest

- **Project, Config & VS Code Workspace:**
  - `KAIROSTASIS.uproject`, `.gitignore`, `BUILD_LEDGER.md`, `README.md`
  - `.vscode/tasks.json`, `.vscode/launch.json`, `.vscode/c_cpp_properties.json`, `.vscode/settings.json`
  - `Config/DefaultEngine.ini`, `Config/DefaultGame.ini`, `Config/DefaultInput.ini`
  - `Source/KAIROSTASIS.Target.cs`, `Source/KAIROSTASISEditor.Target.cs`
  - `Source/KAIROSTASIS/KAIROSTASIS.Build.cs`, `KAIROSTASIS.h`, `KAIROSTASIS.cpp`
- **`Core/`:** `KairoTypes.h`, `KairoDataAssets.h/.cpp`, `KairoSaveGame.h/.cpp`, `KairoGameInstance.h/.cpp`, `KairoGameMode.h/.cpp`, `KairoPlayerController.h/.cpp`
- **`Temporal/`:** `EntropyWorldSubsystem.h/.cpp`, `ChronoPhysicsComponent.h/.cpp`, `TemporalAnomalyVolume.h/.cpp`, `AmberMomentActor.h/.cpp`
- **`Character/`:** `NullWalkerMovementComponent.h/.cpp`, `PhaseResonatorComponent.h/.cpp`, `NullWalkerAnimInstance.h/.cpp`, `NullWalkerCharacter.h/.cpp`
- **`MassSim/`:** `GlassRainFragments.h`, `GlassRainSubsystem.h/.cpp`, `MassGlassRainProcessor.h/.cpp`
- **`Environment/`:** `FractureStructureActor.h/.cpp`, `FlashRustHazardActor.h/.cpp`, `CyclicalLoopVolume.h/.cpp`, `ExtractionBeaconActor.h/.cpp`, `SuitModulePickupActor.h/.cpp`, `SurfaceShelterActor.h/.cpp`
- **`Rendering/`:** `KairoProceduralTextureLib.h/.cpp`, `KairoProceduralMeshLib.h/.cpp`, `KairoMaterialFactory.h/.cpp`, `KairoRenderSubsystem.h/.cpp`
- **`Audio/`:** `KairoProceduralAudioSynth.h/.cpp`, `KairoAcousticSubsystem.h/.cpp`
- **`UI/` (Pure C++ Slate):** `SKairoStyle.h/.cpp`, `SChronoVisorWidget.h/.cpp`, `SKairoMainMenuWidget.h/.cpp`, `SKairoPauseWidget.h/.cpp`, `SKairoDebriefWidget.h/.cpp`, `SKairoDiagnosticOverlay.h/.cpp`, `KairoUISubsystem.h/.cpp`
- **`Maps/` & `Tests/`:** `KairoLevelBootstrapper.h/.cpp`, `KairoAutomationTests.cpp`, `KairoShowcaseCapture.cpp`

---

## How to Compile, Test & Play Using VS Code

1. **Install Prerequisites (Target Drive `D:` recommended — C: only has ~37 GB free):**
   - Install **Visual Studio 2022** (or Build Tools) with **Game development with C++** + **Windows 10/11 SDK** + **.NET Desktop Development**.
   - Install **Unreal Engine 5.8.1+** via Epic Games Launcher (enable Engine Source / Editor Symbols for debugging).
2. **Set `UE5_8_ROOT` Environment Variable:**
   ```powershell
   [Environment]::SetEnvironmentVariable("UE5_8_ROOT", "D:\Epic Games\UE_5.8", "User")
   ```
   *(Adjust path to match your actual UE 5.8 folder.)*
3. **Open in VS Code:**
   ```powershell
   code "C:\Users\Md Shabbir Mia\Downloads\Programs\KAIROSTASIS The Weight of a Second"
   ```
4. **Generate VS Code Project Data & Build (Non-Unity C++20):**
   - Press `Ctrl+Shift+P` -> **Tasks: Run Task** -> `Generate VS Code Project Files`
   - Press `Ctrl+Shift+B` -> runs `KAIROSTASISEditor Win64 Development Build` (`bUseUnity = false`, `bWarningsAsErrors = true`)
5. **Run All 16 Automation Tests Headless in VS Code:**
   - Press `Ctrl+Shift+P` -> **Tasks: Run Test Task** (`Run Kairo.* Automation Tests (Headless)`)
   - Or run **`Capture 10 Showcase PNGs (GPU Required)`** to capture all 10 `1920x1080` PNGs into `docs/images/`.
6. **Launch & Play-Test Directly from VS Code:**
   - Open Run & Debug (`Ctrl+Shift+D`) -> select **Launch KAIROSTASIS (Standalone Game in Editor)** and press `F5`!
