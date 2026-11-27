<#
.SYNOPSIS
    End-to-end toolchain installer check, C++20 Non-Unity build, headless automation runner,
    10-image GPU showcase capture, and README.md verification script for KAIROSTASIS.
    Author: Md Shabbir Mia <shabbirmia520@gmail.com> (https://github.com/shabbirmai124)

.PARAMETER UERoot
    Path to Unreal Engine 5.8.x (defaults to D:\Epic Games\UE_5.8 or auto-detected from LauncherInstalled.dat).

.PARAMETER VSInstallDir
    Target folder for Visual Studio 2022 installation if -InstallVS2022 is supplied.

.PARAMETER InstallVS2022
    Launches VisualStudioSetup.exe with required C++ Game Dev & Desktop Dev workloads.

.PARAMETER LaunchEpicInstaller
    Opens Epic Games Launcher so you can install Unreal Engine 5.8.1+.

.PARAMETER CleanIntermediate
    Deletes Binaries/, Intermediate/, and .vs/ before building.

.PARAMETER SkipBuild
    Skips GenerateProjectFiles and UBT builds (assumes binaries are already compiled).

.PARAMETER SkipHeadlessTests
    Skips headless Kairo.* automation tests (-NullRHI).

.PARAMETER SkipShowcaseCapture
    Skips GPU 1920x1080 10-image PNG capture into docs/images/.

.PARAMETER UpdateReadme
    Updates README.md showcase image embeds & verified test/build telemetry when all 10 PNGs exist.
#>
[CmdletBinding()]
param(
    [string]$UERoot = "D:\Epic Games\UE_5.8",
    [string]$VSInstallDir = "D:\Visual Studio\VS2022",
    [switch]$InstallVS2022,
    [switch]$LaunchEpicInstaller,
    [switch]$CleanIntermediate,
    [switch]$SkipBuild,
    [switch]$SkipHeadlessTests,
    [switch]$SkipShowcaseCapture,
    [switch]$UpdateReadme
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

$ProjectDir = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$ProjectFile = Join-Path $ProjectDir "KAIROSTASIS.uproject"
$VSSetupExe = Join-Path $env:USERPROFILE "Downloads\Programs\VisualStudioSetup.exe"
$EpicLauncherExe = "C:\Program Files (x86)\Epic Games\Launcher\Portal\Binaries\Win64\EpicGamesLauncher.exe"
$LauncherManifest = "C:\ProgramData\Epic\UnrealEngineLauncher\LauncherInstalled.dat"
$VsWhereExe = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"

$ExpectedShots = @(
    @{ File = "01_hero_megalopolis.png"; Title = "01 - Suspended Megalopolis Overview (Slow-Time Shear + Brutalist Architecture)" },
    @{ File = "02_stasis_lock_girders.png"; Title = "02 - Phase Resonator Mode 1: Stasis Lock (0.0x) on Fractured Overpass" },
    @{ File = "03_deterministic_rewind_bridge.png"; Title = "03 - Phase Resonator Mode 2: Deterministic Rewind (-2.5x) Skybridge" },
    @{ File = "04_hyper_entropy_bulkhead.png"; Title = "04 - Phase Resonator Mode 3: Hyper-Entropy (+10,000x) Titanium Bulkhead Collapse" },
    @{ File = "05_glass_rain_mass_ecs.png"; Title = "05 - MassEntity 50,000+ Droplet Glass-Rain Field (Slow-Stride Traversal)" },
    @{ File = "06_flash_rust_harmonic_bubble.png"; Title = "06 - Harmonic Bubble (1.0x Fresnel Anchor) Shielding Flash-Rust (+5,000x)" },
    @{ File = "07_amber_moment_vault.png"; Title = "07 - Amber Moment Extraction Shrine & Compromised Surface Enclave Alarm" },
    @{ File = "08_diegetic_slate_visor_hud.png"; Title = "08 - Pure C++ Slate Diegetic Visor HUD & Reticle Telemetry Inspector" },
    @{ File = "09_chrono_test_arena.png"; Title = "09 - Chrono Test Arena (6-Bay Temporal Physics Verification Sandbox)" },
    @{ File = "10_architecture_and_telemetry.png"; Title = "10 - Procedural Mesh Architecture & Live Engine Diagnostics Overlay [TAB]" }
)

Write-Host "`n=== KAIROSTASIS (UE 5.8 Pure C++20) Toolchain & Verification Pipeline ===" -ForegroundColor Cyan
Write-Host "Project: $ProjectFile"

# 1. Optional Visual Studio 2022 unattended setup
if ($InstallVS2022) {
    if (-not (Test-Path -LiteralPath $VSSetupExe)) {
        throw "VisualStudioSetup.exe not found at: $VSSetupExe"
    }
    Write-Host "[Setup] Launching VisualStudioSetup.exe for VS 2022 C++ Game/Desktop workloads -> $VSInstallDir" -ForegroundColor Yellow
    $vsArgs = @(
        "--installPath", "`"$VSInstallDir`"",
        "--add", "Microsoft.VisualStudio.Workload.NativeDesktop;includeRecommended",
        "--add", "Microsoft.VisualStudio.Workload.NativeGame;includeRecommended",
        "--add", "Microsoft.NetCore.Component.Runtime.8.0",
        "--passive",
        "--norestart",
        "--wait"
    )
    $proc = Start-Process -FilePath $VSSetupExe -ArgumentList $vsArgs -Verb RunAs -PassThru -Wait
    if ($proc.ExitCode -ne 0 -and $proc.ExitCode -ne 3010) {
        throw "VisualStudioSetup.exe exited with code $($proc.ExitCode)"
    }
}

# 2. Verify Visual Studio C++ toolchain (MSVC v143 / VS2022+)
$vcPath = ""
if (Test-Path -LiteralPath $VsWhereExe) {
    $vcPath = (& $VsWhereExe -all -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath | Select-Object -First 1)
}
if ([string]::IsNullOrWhiteSpace($vcPath)) {
    Write-Warning "MSVC C++ compiler (VC.Tools.x86.x64) is NOT installed yet."
    Write-Host "Run this script with -InstallVS2022 or launch:" -ForegroundColor Yellow
    Write-Host "  `"$VSSetupExe`"" -ForegroundColor White
    exit 2
}
Write-Host "[OK] MSVC C++ Toolchain: $vcPath" -ForegroundColor Green

# 3. Resolve Unreal Engine 5.8 root (explicit param -> env var -> LauncherInstalled.dat -> standard drives)
$ResolvedUERoot = $null
$CandidateRoots = New-Object System.Collections.Generic.List[string]
if (-not [string]::IsNullOrWhiteSpace($UERoot)) { $CandidateRoots.Add($UERoot) }
if (-not [string]::IsNullOrWhiteSpace($env:UE5_8_ROOT)) { $CandidateRoots.Add($env:UE5_8_ROOT) }

if (Test-Path -LiteralPath $LauncherManifest) {
    try {
        $manifestJson = Get-Content -LiteralPath $LauncherManifest -Raw | ConvertFrom-Json
        foreach ($item in $manifestJson.InstallationList) {
            if ($item.AppName -like "*UE_5.8*" -or $item.InstallLocation -like "*UE_5.8*") {
                $CandidateRoots.Add($item.InstallLocation)
            }
        }
    } catch {}
}

foreach ($drive in @("D", "C", "E", "F", "H")) {
    $CandidateRoots.Add("${drive}:\Epic Games\UE_5.8")
    $CandidateRoots.Add("${drive}:\Program Files\Epic Games\UE_5.8")
}

foreach ($cand in ($CandidateRoots | Select-Object -Unique)) {
    if (-not [string]::IsNullOrWhiteSpace($cand) -and (Test-Path -LiteralPath (Join-Path $cand "Engine\Build\BatchFiles\Build.bat"))) {
        $ResolvedUERoot = $cand
        break
    }
}

if (-not $ResolvedUERoot) {
    Write-Warning "Unreal Engine 5.8.1+ was NOT found on disk."
    if ($LaunchEpicInstaller -and (Test-Path -LiteralPath $EpicLauncherExe)) {
        Start-Process -FilePath $EpicLauncherExe
    }
    Write-Host "Open Epic Games Launcher -> Unreal Engine -> Library -> Install UE 5.8.x to D:\Epic Games\UE_5.8" -ForegroundColor Yellow
    exit 3
}

$env:UE5_8_ROOT = $ResolvedUERoot
[Environment]::SetEnvironmentVariable("UE5_8_ROOT", $ResolvedUERoot, "User")
Write-Host "[OK] Unreal Engine 5.8 Root: $ResolvedUERoot (saved to User env UE5_8_ROOT)" -ForegroundColor Green

$BuildBat = Join-Path $ResolvedUERoot "Engine\Build\BatchFiles\Build.bat"
$GenProjBat = Join-Path $ResolvedUERoot "Engine\Build\BatchFiles\GenerateProjectFiles.bat"
$EditorCmdExe = Join-Path $ResolvedUERoot "Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
$EditorExe = Join-Path $ResolvedUERoot "Engine\Binaries\Win64\UnrealEditor.exe"

if ($CleanIntermediate) {
    Write-Host "[Clean] Removing Binaries, Intermediate, and .vs caches..." -ForegroundColor Yellow
    foreach ($sub in @("Binaries", "Intermediate", ".vs")) {
        $p = Join-Path $ProjectDir $sub
        if (Test-Path -LiteralPath $p) {
            Remove-Item -LiteralPath $p -Recurse -Force
        }
    }
}

# 4. Generate VS Code files & compile Editor + Standalone Game (Non-Unity C++20, Warnings-As-Errors)
if (-not $SkipBuild) {
    Write-Host "`n[Step 1/4] Generating VS Code Project Files..." -ForegroundColor Cyan
    & $GenProjBat -vscode "-project=$ProjectFile" -game -engine
    if ($LASTEXITCODE -ne 0) { throw "GenerateProjectFiles.bat failed with exit code $LASTEXITCODE" }

    Write-Host "`n[Step 2/4] Compiling KAIROSTASISEditor Win64 Development (bUseUnity=false, bWarningsAsErrors=true)..." -ForegroundColor Cyan
    & $BuildBat KAIROSTASISEditor Win64 Development "-Project=$ProjectFile" -WaitMutex -FromMsBuild
    if ($LASTEXITCODE -ne 0) { throw "Editor build failed with exit code $LASTEXITCODE" }

    Write-Host "`n[Step 3/4] Compiling KAIROSTASIS Standalone Game Win64 Development..." -ForegroundColor Cyan
    & $BuildBat KAIROSTASIS Win64 Development "-Project=$ProjectFile" -WaitMutex -FromMsBuild
    if ($LASTEXITCODE -ne 0) { throw "Standalone game build failed with exit code $LASTEXITCODE" }
}

# 5. Run Headless Automation Suite
$TestLogDir = Join-Path $ProjectDir "Saved\Logs"
New-Item -ItemType Directory -Path $TestLogDir -Force | Out-Null
$HeadlessLog = Join-Path $TestLogDir "Kairo_HeadlessTests.log"

if (-not $SkipHeadlessTests) {
    Write-Host "`n[Step 4a] Running all Kairo.* Automation Tests (-NullRHI)..." -ForegroundColor Cyan
    & $EditorCmdExe $ProjectFile "-ExecCmds=Automation RunTests Kairo.;Quit" -unattended -nopause -NullRHI -Log -abslog="$HeadlessLog"
    if ($LASTEXITCODE -ne 0) { throw "Headless automation suite exited with code $LASTEXITCODE (see $HeadlessLog)" }
}

# 6. Run GPU 10-Image Showcase Capture
if (-not $SkipShowcaseCapture) {
    Write-Host "`n[Step 4b] Capturing 10 1920x1080 Showcase PNGs into docs\images\..." -ForegroundColor Cyan
    $CaptureLog = Join-Path $TestLogDir "Kairo_ShowcaseCapture.log"
    & $EditorExe $ProjectFile -game -windowed -ResX=1920 -ResY=1080 "-ExecCmds=Automation RunTests Kairo.QA.CaptureShowcase10Images;Quit" -unattended -nopause -log -abslog="$CaptureLog"
    if ($LASTEXITCODE -ne 0) { throw "Showcase capture exited with code $LASTEXITCODE (see $CaptureLog)" }
}

# 7. Verify all 10 PNGs on disk
$ImagesDir = Join-Path $ProjectDir "docs\images"
$VerifiedCount = 0
$GalleryLines = New-Object System.Collections.Generic.List[string]
foreach ($shot in $ExpectedShots) {
    $imgPath = Join-Path $ImagesDir $shot.File
    if (Test-Path -LiteralPath $imgPath) {
        $sizeKB = [math]::Round((Get-Item -LiteralPath $imgPath).Length / 1KB, 1)
        if ($sizeKB -gt 1) {
            $VerifiedCount++
            Write-Host ("  [PNG OK] $($shot.File) (${sizeKB} KB)") -ForegroundColor Green
            $GalleryLines.Add("### $($shot.Title)`n![$($shot.Title)](docs/images/$($shot.File))`n")
        } else {
            Write-Warning "  [PNG EMPTY] $($shot.File) ($sizeKB KB)"
        }
    } else {
        Write-Warning "  [PNG MISSING] $($shot.File)"
    }
}

if ($UpdateReadme -and $VerifiedCount -eq $ExpectedShots.Count) {
    $ReadmePath = Join-Path $ProjectDir "README.md"
    $ReadmeContent = Get-Content -LiteralPath $ReadmePath -Raw
    $StartMarker = "<!-- KAIRO_SHOWCASE_GALLERY_START -->"
    $EndMarker = "<!-- KAIRO_SHOWCASE_GALLERY_END -->"
    $GalleryBlock = "$StartMarker`n## Captured 10-Image UE 5.8 Showcase (1920x1080)`n`n" + ($GalleryLines -join "`n") + "`n$EndMarker"

    if ($ReadmeContent -match [regex]::Escape($StartMarker) + "[\s\S]*?" + [regex]::Escape($EndMarker)) {
        $Updated = [regex]::Replace($ReadmeContent, [regex]::Escape($StartMarker) + "[\s\S]*?" + [regex]::Escape($EndMarker), $GalleryBlock)
    } else {
        $Updated = $ReadmeContent.TrimEnd() + "`n`n---`n`n" + $GalleryBlock + "`n"
    }
    Set-Content -LiteralPath $ReadmePath -Value $Updated -Encoding UTF8
    Write-Host "[OK] Updated README.md with all 10 verified showcase PNGs!" -ForegroundColor Green
}

Write-Host "`nPipeline Summary: Build & Tests completed. Verified Showcase PNGs: $VerifiedCount / $($ExpectedShots.Count)" -ForegroundColor Cyan
