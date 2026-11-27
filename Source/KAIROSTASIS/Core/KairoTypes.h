// Copyright KAIROSTASIS Studio. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "KairoTypes.generated.h"

/**
 * Available wrist-mounted Phase Resonator operation modes.
 */
UENUM()
enum class EPhaseResonatorMode : uint8
{
	StasisLock = 0,          // 0.0x localized temporal freeze
	DeterministicRewind = 1, // -2.5x ring-buffer trajectory reversal
	HyperEntropy = 2,        // +10,000x accelerated oxidation & fracture
	HarmonicBubble = 3       // 1.0x protective spherical anchor
};

/**
 * Runtime graphics scalability presets exposed via C++ Slate menu.
 */
UENUM()
enum class EKairoGraphicsProfile : uint8
{
	LumenHigh = 0, // Full hardware ray-traced Lumen + MegaLights + High Accumulation DoF
	LumenLite = 1  // Tuned 60 FPS software/hybrid Lumen profile
};

/**
 * Spatial volume shape used by UEntropyWorldSubsystem zones.
 */
UENUM()
enum class ETemporalZoneShape : uint8
{
	Sphere = 0,
	Box = 1
};

/**
 * Biome and hazard temporal anomaly classification.
 */
UENUM()
enum class ETemporalAnomalyKind : uint8
{
	SlowTimeShear = 0,    // e.g., 0.001x Suspended Megalopolis pocket
	FlashRustWind = 1,    // e.g., +5,000x accelerated suit/metal decay
	CyclicalLoop = 2,     // 90s repeating forward/rewind biodome
	RewindCurrent = 3,    // Negative time flow pocket
	HarmonicAnchor = 4    // 1.0x safe normal-time bubble
};

/**
 * Built-in playable level archetypes constructed by AKairoLevelBootstrapper.
 */
UENUM()
enum class EKairoMapId : uint8
{
	MainMenu = 0,
	ChronoTestArena = 1,
	SuspendedMegalopolis = 2
};

/**
 * Vertical slice mission progression state machine.
 */
UENUM()
enum class EMissionState : uint8
{
	OrbitalDropCalibration = 0, // 2.5s visor boot sequence
	ActiveInvestigation = 1,    // Traversing fractured sectors toward Amber Moment
	ExtractionEscape = 2,       // 45s timed collapse escape back to Orbital Beacon
	MissionComplete = 3,        // Extracted Amber Moment and reached beacon
	MissionFailed = 4           // Exo-suit seal failure or collapse timeout
};

inline const TCHAR* LexToString(EMissionState State)
{
	switch (State)
	{
	case EMissionState::OrbitalDropCalibration: return TEXT("OrbitalDropCalibration");
	case EMissionState::ActiveInvestigation: return TEXT("ActiveInvestigation");
	case EMissionState::ExtractionEscape: return TEXT("ExtractionEscape");
	case EMissionState::MissionComplete: return TEXT("MissionComplete");
	case EMissionState::MissionFailed: return TEXT("MissionFailed");
	default: return TEXT("Unknown");
	}
}

inline const TCHAR* LexToString(EPhaseResonatorMode Mode)
{
	switch (Mode)
	{
	case EPhaseResonatorMode::StasisLock: return TEXT("StasisLock");
	case EPhaseResonatorMode::DeterministicRewind: return TEXT("DeterministicRewind");
	case EPhaseResonatorMode::HyperEntropy: return TEXT("HyperEntropy");
	case EPhaseResonatorMode::HarmonicBubble: return TEXT("HarmonicBubble");
	default: return TEXT("Unknown");
	}
}

/**
 * Exo-suit hardware module upgrades unlocked across orbital drops.
 */
USTRUCT()
struct FExoSuitUpgradeState
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Upgrades")
	int32 RewindBufferCapacitySnapshots = 600; // Base 10s at 60Hz; upgradable to 1200+

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Upgrades")
	bool bDualBeamStasisUnlocked = false;

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Upgrades")
	float ThermalSinkDissipationMultiplier = 1.0f;

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Upgrades")
	float HarmonicBubbleRadiusCm = 600.0f; // 6 meters
};

/**
 * Metadata record for an extracted Amber Moment preserved for the orbital arks.
 */
USTRUCT()
struct FAmberMomentRecord
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Narrative")
	FName MomentId = NAME_None;

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Narrative")
	FText Title;

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Narrative")
	FText HistoricalLog;

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Narrative")
	float DestabilizationIntensity = 1.0f;

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Narrative")
	FVector ExtractionLocation = FVector::ZeroVector;
};

/**
 * End-of-run telemetry summary shown on the Slate mission debrief screen.
 */
struct FMissionDebriefStats
{
	bool bMissionSucceeded = false;
	float ExtractionTimeSeconds = 0.0f;
	float SuitSealIntegrityRemaining = 100.0f;
	float RewindSecondsManipulated = 0.0f;
	float PeakGlassRainSpeedCmPerSec = 0.0f;
	int32 SheltersCompromisedThisRun = 0;
	int32 TotalAmberMomentsArchived = 0;
	float BestExtractionTimeSeconds = 0.0f;
	FString FailureOrCompletionReason;
};

/**
 * Live telemetry snapshot read by diegetic Slate visor and diagnostic overlays.
 */
struct FKairoVisorTelemetry
{
	EMissionState MissionState = EMissionState::ActiveInvestigation;
	float LocalTimeScale = 1.0f;
	float SuitSealIntegrity = 100.0f;
	float CapacitorCharge = 100.0f;
	float ThermalLoad = 0.0f;
	bool bIsOverheated = false;
	bool bInsideHarmonicBubble = false;
	bool bGlassRainSpeedHazard = false;
	bool bControlsGuideVisible = false;
	float PlayerSpeedCmPerSec = 0.0f;
	float GlassRainDangerThresholdCmPerSec = 280.0f;
	EPhaseResonatorMode ActiveMode = EPhaseResonatorMode::StasisLock;
	bool bResonatorFiring = false;
	bool bHasBeamTargetLock = false;
	bool bEscapeCountdownActive = false;
	float EscapeRemainingSeconds = 0.0f;
	float CalibrationProgressAlpha = 1.0f;
	bool bHasTargetInfo = false;
	float TargetTimeScale = 1.0f;
	float TargetDecayPercent = 0.0f;
	float TargetBufferSeconds = 0.0f;
	FString TargetLabel;
	FString ObjectivePrompt;
	FString StatusBanner;
};
