// Copyright KAIROSTASIS Studio. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/KairoTypes.h"

class USoundWaveProcedural;

/**
 * Supported procedural PCM sound signatures synthesized without external .wav assets.
 */
enum class EKairoSynthSoundKind : uint8
{
	AmbientTemporalWind = 0,
	FootstepImpact = 1,
	ResonatorStasis = 2,
	ResonatorRewind = 3,
	ResonatorHyperEntropy = 4,
	ResonatorHarmonicBubble = 5,
	ThermalSteamVent = 6,
	GlassNeedleLaceration = 7,
	AmberExtractionHarmonic = 8,
	SuitModuleInstalled = 9,
	ShelterCollapseAlarm = 10,
	VaultShatterBoom = 11
};

/**
 * Pure C++ 16-bit PCM DSP synthesizer generating foley, Phase Resonator beams,
 * steam vents, glass-needle snaps, and temporal ambience natively.
 */
class KAIROSTASIS_API FKairoProceduralAudioSynth
{
public:
	/** Generates a ready-to-play USoundWaveProcedural loaded with synthesized 16-bit mono PCM data. */
	static USoundWaveProcedural* CreateSynthesizedSoundWave(UObject* Outer, EKairoSynthSoundKind Kind, float DurationSeconds = 0.25f, bool bLooping = false);

	/** Generates raw 16-bit signed PCM bytes for direct inspection, queueing, or unit testing. */
	static void SynthesizePCMBuffer(EKairoSynthSoundKind Kind, int32 SampleRate, float DurationSeconds, TArray<uint8>& OutPCMBytes);

	/** Returns cached raw 16-bit PCM bytes for low-overhead one-shot or looping playback. */
	static const TArray<uint8>& GetOrSynthesizeCachedPCM(EKairoSynthSoundKind Kind, int32 SampleRate, float DurationSeconds);
};
