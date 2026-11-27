// Copyright KAIROSTASIS Studio. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Core/KairoTypes.h"
#include "KairoAcousticSubsystem.generated.h"

class UAudioComponent;

/**
 * Pure C++ acoustic engine calculating real-time time-dilation pitch/filter
 * modulation (Ratio = SourceTimeScale / ListenerTimeScale) and driving
 * procedural PCM audio channels without external .wav assets.
 */
UCLASS()
class KAIROSTASIS_API UKairoAcousticSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	/** Deterministic calculation of pitch multiplier & low-pass Hz from temporal ratio. */
	static void ComputeAcousticDilationParameters(float SourceTimeScale, float ListenerTimeScale, float& OutPitchMultiplier, float& OutLowPassHz);

	void TriggerFootstepImpulse(float IntensityAlpha);
	void TriggerGlassNeedleImpact();
	void TriggerThermalSteamVentImpulse();
	void TriggerAmberExtractionChime();
	void TriggerSuitUpgradeChime();
	void TriggerShelterCollapseAlarm();
	void TriggerVaultShatterBoom();
	void UpdateResonatorChannelState(EPhaseResonatorMode Mode, bool bPrimaryFiring, bool bHarmonicBubbleActive, float ListenerTimeScale, float ThermalLoadAlpha = 0.0f);

	float GetCurrentAcousticPitch() const { return CurrentPitchMultiplier; }
	float GetCurrentLowPassHz() const { return CurrentLowPassHz; }

private:
	void EnsureAmbientChannel();

	UPROPERTY()
	TObjectPtr<UAudioComponent> AmbientAudioComp = nullptr;

	UPROPERTY()
	TObjectPtr<UAudioComponent> ResonatorAudioComp = nullptr;

	float CurrentPitchMultiplier = 1.0f;
	float CurrentLowPassHz = 20000.0f;
	bool bResonatorLoopPlaying = false;
	EPhaseResonatorMode LastResonatorMode = EPhaseResonatorMode::StasisLock;
};
