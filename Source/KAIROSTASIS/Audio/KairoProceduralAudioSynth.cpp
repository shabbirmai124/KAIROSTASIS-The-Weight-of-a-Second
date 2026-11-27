// Copyright KAIROSTASIS Studio. All Rights Reserved.

#include "Audio/KairoProceduralAudioSynth.h"
#include "HAL/CriticalSection.h"
#include "Misc/ScopeLock.h"
#include "Sound/SoundWaveProcedural.h"

namespace
{
	constexpr int32 DefaultSynthSampleRate = 24000;
	FCriticalSection GAudioCacheLock;
	TMap<uint64, TArray<uint8>> GCachedPCMBuffers;

	uint64 MakeAudioCacheKey(EKairoSynthSoundKind Kind, int32 SampleRate, float DurationSeconds)
	{
		const uint32 DurMs = static_cast<uint32>(FMath::RoundToInt(FMath::Max(0.05f, DurationSeconds) * 1000.0f));
		return (static_cast<uint64>(Kind) << 48) | (static_cast<uint64>(FMath::Clamp(SampleRate, 8000, 48000)) << 24) | static_cast<uint64>(DurMs & 0xFFFFFFu);
	}
}

void FKairoProceduralAudioSynth::SynthesizePCMBuffer(EKairoSynthSoundKind Kind, int32 SampleRate, float DurationSeconds, TArray<uint8>& OutPCMBytes)
{
	const int32 ClampedRate = FMath::Clamp(SampleRate, 8000, 48000);
	const int32 SampleCount = FMath::Max(128, FMath::RoundToInt(static_cast<float>(ClampedRate) * FMath::Max(0.05f, DurationSeconds)));
	OutPCMBytes.SetNumUninitialized(SampleCount * static_cast<int32>(sizeof(int16)));
	int16* Samples = reinterpret_cast<int16*>(OutPCMBytes.GetData());

	FRandomStream NoiseRng(static_cast<int32>(Kind) * 4099 + 17);
	float PrevFilter = 0.0f;

	for (int32 i = 0; i < SampleCount; ++i)
	{
		const float T = static_cast<float>(i) / static_cast<float>(ClampedRate);
		const float NormT = static_cast<float>(i) / static_cast<float>(SampleCount);
		float Sample = 0.0f;

		switch (Kind)
		{
		case EKairoSynthSoundKind::AmbientTemporalWind:
		{
			const float White = NoiseRng.FRandRange(-1.0f, 1.0f);
			PrevFilter = FMath::Lerp(PrevFilter, White, 0.025f);
			const float SubDrone = 0.45f * FMath::Sin(2.0f * PI * 54.0f * T) + 0.25f * FMath::Sin(2.0f * PI * 81.0f * T);
			Sample = (PrevFilter * 0.55f + SubDrone * 0.45f) * 0.35f;
			break;
		}
		case EKairoSynthSoundKind::FootstepImpact:
		{
			const float Env = FMath::Exp(-NormT * 14.0f);
			const float Thud = FMath::Sin(2.0f * PI * FMath::Lerp(115.0f, 45.0f, NormT) * T);
			const float Grit = NoiseRng.FRandRange(-0.4f, 0.4f);
			Sample = (Thud * 0.7f + Grit * 0.3f) * Env * 0.65f;
			break;
		}
		case EKairoSynthSoundKind::ResonatorStasis:
		{
			const float Tone = FMath::Sin(2.0f * PI * 320.0f * T) + 0.5f * FMath::Sin(2.0f * PI * 640.0f * T);
			Sample = Tone * 0.25f;
			break;
		}
		case EKairoSynthSoundKind::ResonatorRewind:
		{
			const float SweepFreq = FMath::Lerp(520.0f, 140.0f, FMath::Fmod(T * 2.0f, 1.0f));
			Sample = FMath::Sin(2.0f * PI * SweepFreq * T) * 0.30f;
			break;
		}
		case EKairoSynthSoundKind::ResonatorHyperEntropy:
		{
			const float Crackle = (NoiseRng.FRand() > 0.88f) ? NoiseRng.FRandRange(-0.9f, 0.9f) : 0.0f;
			const float Buzz = 0.3f * FMath::Sin(2.0f * PI * 185.0f * T);
			Sample = (Crackle * 0.65f + Buzz) * 0.45f;
			break;
		}
		case EKairoSynthSoundKind::ResonatorHarmonicBubble:
		{
			const float Chord = FMath::Sin(2.0f * PI * 110.0f * T) + 0.5f * FMath::Sin(2.0f * PI * 220.0f * T) + 0.35f * FMath::Sin(2.0f * PI * 330.0f * T);
			Sample = Chord * 0.22f;
			break;
		}
		case EKairoSynthSoundKind::ThermalSteamVent:
		{
			const float Env = FMath::Exp(-NormT * 3.5f);
			const float White = NoiseRng.FRandRange(-1.0f, 1.0f);
			Sample = White * Env * 0.55f;
			break;
		}
		case EKairoSynthSoundKind::GlassNeedleLaceration:
		{
			const float Env = FMath::Exp(-NormT * 18.0f);
			const float Ping = FMath::Sin(2.0f * PI * 2650.0f * T) + 0.5f * FMath::Sin(2.0f * PI * 4120.0f * T);
			Sample = (Ping * 0.6f + NoiseRng.FRandRange(-0.5f, 0.5f) * 0.4f) * Env * 0.7f;
			break;
		}
		case EKairoSynthSoundKind::AmberExtractionHarmonic:
		{
			const float Swell = FMath::Sin(NormT * PI);
			const float Crystalline = FMath::Sin(2.0f * PI * 220.0f * T) + 0.6f * FMath::Sin(2.0f * PI * 330.0f * T) + 0.45f * FMath::Sin(2.0f * PI * 523.25f * T);
			Sample = Crystalline * Swell * 0.28f;
			break;
		}
		case EKairoSynthSoundKind::SuitModuleInstalled:
		{
			const float Freq = (NormT < 0.5f) ? 440.0f : 660.0f;
			const float Env = FMath::Sin(FMath::Fmod(NormT * 2.0f, 1.0f) * PI);
			Sample = (FMath::Sin(2.0f * PI * Freq * T) + 0.4f * FMath::Sin(2.0f * PI * Freq * 1.5f * T)) * Env * 0.35f;
			break;
		}
		case EKairoSynthSoundKind::ShelterCollapseAlarm:
		{
			const float Pulse = (FMath::Fmod(T * 4.0f, 1.0f) < 0.55f) ? 1.0f : 0.15f;
			const float Env = FMath::Exp(-NormT * 1.6f);
			const float Dual = FMath::Sin(2.0f * PI * 580.0f * T) + 0.7f * FMath::Sin(2.0f * PI * 435.0f * T);
			Sample = Dual * Pulse * Env * 0.45f;
			break;
		}
		case EKairoSynthSoundKind::VaultShatterBoom:
		{
			const float Env = FMath::Exp(-NormT * 6.5f);
			const float SubBass = FMath::Sin(2.0f * PI * FMath::Lerp(95.0f, 32.0f, NormT) * T);
			const float ShardNoise = NoiseRng.FRandRange(-1.0f, 1.0f) * FMath::Exp(-NormT * 12.0f);
			Sample = (SubBass * 0.75f + ShardNoise * 0.45f) * Env * 0.75f;
			break;
		}
		}

		// Crossfade edges smoothly on looping beds so underflow stream concatenation stays click-free
		const bool bLoopCandidate = (Kind == EKairoSynthSoundKind::AmbientTemporalWind ||
			Kind == EKairoSynthSoundKind::ResonatorStasis ||
			Kind == EKairoSynthSoundKind::ResonatorRewind ||
			Kind == EKairoSynthSoundKind::ResonatorHyperEntropy ||
			Kind == EKairoSynthSoundKind::ResonatorHarmonicBubble);
		if (bLoopCandidate)
		{
			const float FadeWindow = FMath::Min(NormT / 0.03f, (1.0f - NormT) / 0.03f);
			Sample *= FMath::Clamp(FadeWindow, 0.0f, 1.0f);
		}

		const float ClampedSample = FMath::Clamp(Sample, -1.0f, 1.0f);
		Samples[i] = static_cast<int16>(ClampedSample * 32767.0f);
	}
}

const TArray<uint8>& FKairoProceduralAudioSynth::GetOrSynthesizeCachedPCM(EKairoSynthSoundKind Kind, int32 SampleRate, float DurationSeconds)
{
	FScopeLock Lock(&GAudioCacheLock);
	const uint64 Key = MakeAudioCacheKey(Kind, SampleRate, DurationSeconds);
	if (const TArray<uint8>* Existing = GCachedPCMBuffers.Find(Key))
	{
		return *Existing;
	}

	TArray<uint8>& NewBuffer = GCachedPCMBuffers.Add(Key);
	SynthesizePCMBuffer(Kind, SampleRate, DurationSeconds, NewBuffer);
	return NewBuffer;
}

USoundWaveProcedural* FKairoProceduralAudioSynth::CreateSynthesizedSoundWave(UObject* Outer, EKairoSynthSoundKind Kind, float DurationSeconds, bool bLooping)
{
	USoundWaveProcedural* Wave = NewObject<USoundWaveProcedural>(Outer ? Outer : GetTransientPackage());
	if (!Wave)
	{
		return nullptr;
	}

	Wave->SetSampleRate(DefaultSynthSampleRate);
	Wave->NumChannels = 1;
	Wave->Duration = bLooping ? INDEFINITELY_LOOPING_DURATION : DurationSeconds;
	// Streaming USoundWaveProcedural refills via OnSoundWaveProceduralUnderflow; native bLooping stays false
	Wave->bLooping = false;
	Wave->VirtualizationMode = EVirtualizationMode::PlayWhenSilent;

	const TArray<uint8>& InitialPCM = GetOrSynthesizeCachedPCM(Kind, DefaultSynthSampleRate, DurationSeconds);
	Wave->QueueAudio(InitialPCM.GetData(), InitialPCM.Num());

	if (bLooping)
	{
		Wave->OnSoundWaveProceduralUnderflow.BindLambda([Kind, DurationSeconds](USoundWaveProcedural* InWave, int32 SamplesRequired)
		{
			(void)SamplesRequired;
			if (!InWave)
			{
				return;
			}
			const TArray<uint8>& LoopBytes = GetOrSynthesizeCachedPCM(Kind, DefaultSynthSampleRate, DurationSeconds);
			InWave->QueueAudio(LoopBytes.GetData(), LoopBytes.Num());
		});
	}

	return Wave;
}
