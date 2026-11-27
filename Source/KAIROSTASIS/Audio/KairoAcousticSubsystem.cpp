// Copyright KAIROSTASIS Studio. All Rights Reserved.

#include "Audio/KairoAcousticSubsystem.h"
#include "Audio/KairoProceduralAudioSynth.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWaveProcedural.h"

void UKairoAcousticSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
}

void UKairoAcousticSubsystem::Deinitialize()
{
	if (IsValid(AmbientAudioComp))
	{
		AmbientAudioComp->Stop();
		AmbientAudioComp->DestroyComponent();
		AmbientAudioComp = nullptr;
	}
	if (IsValid(ResonatorAudioComp))
	{
		ResonatorAudioComp->Stop();
		ResonatorAudioComp->DestroyComponent();
		ResonatorAudioComp = nullptr;
	}
	bResonatorLoopPlaying = false;
	Super::Deinitialize();
}

TStatId UKairoAcousticSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UKairoAcousticSubsystem, STATGROUP_Tickables);
}

void UKairoAcousticSubsystem::ComputeAcousticDilationParameters(float SourceTimeScale, float ListenerTimeScale, float& OutPitchMultiplier, float& OutLowPassHz)
{
	const float SafeListener = FMath::Max(0.05f, FMath::Abs(ListenerTimeScale));
	const float SafeSource = FMath::Max(0.02f, FMath::Abs(SourceTimeScale));
	const float Ratio = SafeSource / SafeListener;

	OutPitchMultiplier = FMath::Clamp(FMath::Pow(Ratio, 0.35f), 0.25f, 3.0f);
	OutLowPassHz = FMath::Clamp(1200.0f * OutPitchMultiplier + 600.0f, 350.0f, 20000.0f);
}

void UKairoAcousticSubsystem::EnsureAmbientChannel()
{
	if (IsValid(AmbientAudioComp))
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World || !World->IsGameWorld())
	{
		return;
	}

	if (USoundWaveProcedural* AmbientWave = FKairoProceduralAudioSynth::CreateSynthesizedSoundWave(this, EKairoSynthSoundKind::AmbientTemporalWind, 1.5f, true))
	{
		AmbientAudioComp = UGameplayStatics::CreateSound2D(World, AmbientWave, 0.35f, 1.0f, 0.0f, nullptr, false, false);
		if (AmbientAudioComp)
		{
			AmbientAudioComp->bAllowSpatialization = false;
			AmbientAudioComp->Play();
		}
	}
}

void UKairoAcousticSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	EnsureAmbientChannel();

	if (IsValid(AmbientAudioComp))
	{
		AmbientAudioComp->SetPitchMultiplier(CurrentPitchMultiplier);
		AmbientAudioComp->SetLowPassFilterEnabled(true);
		AmbientAudioComp->SetLowPassFilterFrequency(CurrentLowPassHz);
		AmbientAudioComp->SetFloatParameter(FName(TEXT("TimeScaleRatio")), CurrentPitchMultiplier);
		AmbientAudioComp->SetFloatParameter(FName(TEXT("DilationLowPassHz")), CurrentLowPassHz);
	}
}

void UKairoAcousticSubsystem::TriggerFootstepImpulse(float IntensityAlpha)
{
	UWorld* World = GetWorld();
	if (!World || !World->IsGameWorld())
	{
		return;
	}

	if (USoundWaveProcedural* StepWave = FKairoProceduralAudioSynth::CreateSynthesizedSoundWave(GetTransientPackage(), EKairoSynthSoundKind::FootstepImpact, 0.14f, false))
	{
		UGameplayStatics::PlaySound2D(World, StepWave, FMath::Clamp(IntensityAlpha * 0.45f, 0.1f, 0.6f), CurrentPitchMultiplier);
	}
}

void UKairoAcousticSubsystem::TriggerGlassNeedleImpact()
{
	UWorld* World = GetWorld();
	if (!World || !World->IsGameWorld())
	{
		return;
	}

	if (USoundWaveProcedural* GlassWave = FKairoProceduralAudioSynth::CreateSynthesizedSoundWave(GetTransientPackage(), EKairoSynthSoundKind::GlassNeedleLaceration, 0.16f, false))
	{
		UGameplayStatics::PlaySound2D(World, GlassWave, 0.55f, 1.0f);
	}
}

void UKairoAcousticSubsystem::TriggerThermalSteamVentImpulse()
{
	UWorld* World = GetWorld();
	if (!World || !World->IsGameWorld())
	{
		return;
	}

	if (USoundWaveProcedural* SteamWave = FKairoProceduralAudioSynth::CreateSynthesizedSoundWave(GetTransientPackage(), EKairoSynthSoundKind::ThermalSteamVent, 0.55f, false))
	{
		UGameplayStatics::PlaySound2D(World, SteamWave, 0.50f, 1.0f);
	}
}

void UKairoAcousticSubsystem::TriggerAmberExtractionChime()
{
	UWorld* World = GetWorld();
	if (!World || !World->IsGameWorld())
	{
		return;
	}

	if (USoundWaveProcedural* AmberWave = FKairoProceduralAudioSynth::CreateSynthesizedSoundWave(GetTransientPackage(), EKairoSynthSoundKind::AmberExtractionHarmonic, 0.85f, false))
	{
		UGameplayStatics::PlaySound2D(World, AmberWave, 0.65f, 1.0f);
	}
}

void UKairoAcousticSubsystem::TriggerSuitUpgradeChime()
{
	UWorld* World = GetWorld();
	if (!World || !World->IsGameWorld())
	{
		return;
	}

	if (USoundWaveProcedural* UpgradeWave = FKairoProceduralAudioSynth::CreateSynthesizedSoundWave(GetTransientPackage(), EKairoSynthSoundKind::SuitModuleInstalled, 0.45f, false))
	{
		UGameplayStatics::PlaySound2D(World, UpgradeWave, 0.60f, 1.0f);
	}
}

void UKairoAcousticSubsystem::TriggerShelterCollapseAlarm()
{
	UWorld* World = GetWorld();
	if (!World || !World->IsGameWorld())
	{
		return;
	}

	if (USoundWaveProcedural* AlarmWave = FKairoProceduralAudioSynth::CreateSynthesizedSoundWave(GetTransientPackage(), EKairoSynthSoundKind::ShelterCollapseAlarm, 1.15f, false))
	{
		UGameplayStatics::PlaySound2D(World, AlarmWave, 0.65f, 1.0f);
	}
}

void UKairoAcousticSubsystem::TriggerVaultShatterBoom()
{
	UWorld* World = GetWorld();
	if (!World || !World->IsGameWorld())
	{
		return;
	}

	if (USoundWaveProcedural* BoomWave = FKairoProceduralAudioSynth::CreateSynthesizedSoundWave(GetTransientPackage(), EKairoSynthSoundKind::VaultShatterBoom, 0.65f, false))
	{
		UGameplayStatics::PlaySound2D(World, BoomWave, 0.72f, 1.0f);
	}
}

void UKairoAcousticSubsystem::UpdateResonatorChannelState(EPhaseResonatorMode Mode, bool bPrimaryFiring, bool bHarmonicBubbleActive, float ListenerTimeScale, float ThermalLoadAlpha)
{
	ComputeAcousticDilationParameters(1.0f, ListenerTimeScale, CurrentPitchMultiplier, CurrentLowPassHz);

	UWorld* World = GetWorld();
	if (!World || !World->IsGameWorld())
	{
		return;
	}

	const bool bShouldPlay = bPrimaryFiring || bHarmonicBubbleActive;
	const EPhaseResonatorMode EffectiveMode = bHarmonicBubbleActive ? EPhaseResonatorMode::HarmonicBubble : Mode;

	if (!bShouldPlay)
	{
		if (bResonatorLoopPlaying && IsValid(ResonatorAudioComp))
		{
			ResonatorAudioComp->Stop();
			bResonatorLoopPlaying = false;
		}
		return;
	}

	if (bResonatorLoopPlaying && IsValid(ResonatorAudioComp))
	{
		const float ThermalPitchBoost = 1.0f + FMath::Clamp(ThermalLoadAlpha, 0.0f, 1.0f) * 0.42f;
		ResonatorAudioComp->SetPitchMultiplier(FMath::Clamp(CurrentPitchMultiplier * ThermalPitchBoost, 0.35f, 2.6f));
		ResonatorAudioComp->SetLowPassFilterEnabled(true);
		ResonatorAudioComp->SetLowPassFilterFrequency(CurrentLowPassHz);
	}

	if (!bResonatorLoopPlaying || EffectiveMode != LastResonatorMode)
	{
		if (IsValid(ResonatorAudioComp))
		{
			ResonatorAudioComp->Stop();
			ResonatorAudioComp->DestroyComponent();
			ResonatorAudioComp = nullptr;
		}
		bResonatorLoopPlaying = false;

		EKairoSynthSoundKind SoundKind = EKairoSynthSoundKind::ResonatorStasis;
		switch (EffectiveMode)
		{
		case EPhaseResonatorMode::StasisLock:
			SoundKind = EKairoSynthSoundKind::ResonatorStasis;
			break;
		case EPhaseResonatorMode::DeterministicRewind:
			SoundKind = EKairoSynthSoundKind::ResonatorRewind;
			break;
		case EPhaseResonatorMode::HyperEntropy:
			SoundKind = EKairoSynthSoundKind::ResonatorHyperEntropy;
			break;
		case EPhaseResonatorMode::HarmonicBubble:
			SoundKind = EKairoSynthSoundKind::ResonatorHarmonicBubble;
			break;
		}

		if (USoundWaveProcedural* BeamWave = FKairoProceduralAudioSynth::CreateSynthesizedSoundWave(this, SoundKind, 0.6f, true))
		{
			ResonatorAudioComp = UGameplayStatics::CreateSound2D(World, BeamWave, 0.30f, 1.0f, 0.0f, nullptr, false, false);
			if (ResonatorAudioComp)
			{
				ResonatorAudioComp->bAllowSpatialization = false;
				ResonatorAudioComp->Play();
				bResonatorLoopPlaying = true;
				LastResonatorMode = EffectiveMode;
			}
		}
	}
}
