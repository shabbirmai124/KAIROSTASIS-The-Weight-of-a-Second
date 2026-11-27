// Copyright KAIROSTASIS Studio. All Rights Reserved.

#include "Rendering/KairoProceduralTextureLib.h"
#include "Engine/Texture2D.h"
#include "TextureResource.h"

namespace
{
	uint32 HashCoords(int32 X, int32 Y, uint32 Seed)
	{
		uint32 H = static_cast<uint32>(X) * 374761393u + static_cast<uint32>(Y) * 668265263u + Seed * 1442695041u;
		H = (H ^ (H >> 13)) * 1274126177u;
		return H ^ (H >> 16);
	}

	float HashFloat01(int32 X, int32 Y, uint32 Seed)
	{
		return static_cast<float>(HashCoords(X, Y, Seed) & 0x00FFFFFFu) / static_cast<float>(0x01000000u);
	}
}

float FKairoProceduralTextureLib::ValueNoiseTileable(float X, float Y, int32 Period, uint32 Seed)
{
	const int32 X0 = FMath::FloorToInt(X);
	const int32 Y0 = FMath::FloorToInt(Y);
	const float Fx = X - static_cast<float>(X0);
	const float Fy = Y - static_cast<float>(Y0);

	const int32 IX0 = ((X0 % Period) + Period) % Period;
	const int32 IY0 = ((Y0 % Period) + Period) % Period;
	const int32 IX1 = (IX0 + 1) % Period;
	const int32 IY1 = (IY0 + 1) % Period;

	const float U = Fx * Fx * (3.0f - 2.0f * Fx);
	const float V = Fy * Fy * (3.0f - 2.0f * Fy);

	const float N00 = HashFloat01(IX0, IY0, Seed);
	const float N10 = HashFloat01(IX1, IY0, Seed);
	const float N01 = HashFloat01(IX0, IY1, Seed);
	const float N11 = HashFloat01(IX1, IY1, Seed);

	return FMath::Lerp(FMath::Lerp(N00, N10, U), FMath::Lerp(N01, N11, U), V);
}

float FKairoProceduralTextureLib::EvaluateTileableFBM(float U, float V, int32 Period, int32 Octaves, uint32 Seed)
{
	float Sum = 0.0f;
	float Amplitude = 0.5f;
	float Norm = 0.0f;
	int32 Freq = FMath::Max(2, Period);

	for (int32 Oct = 0; Oct < Octaves; ++Oct)
	{
		Sum += Amplitude * ValueNoiseTileable(U * static_cast<float>(Freq), V * static_cast<float>(Freq), Freq, Seed + static_cast<uint32>(Oct * 97));
		Norm += Amplitude;
		Amplitude *= 0.5f;
		Freq *= 2;
	}

	return (Norm > KINDA_SMALL_NUMBER) ? (Sum / Norm) : 0.0f;
}

UTexture2D* FKairoProceduralTextureLib::CreateTextureFromPixels(UObject* Outer, int32 Size, const TArray<FColor>& Pixels, bool bSRGB, TextureCompressionSettings Compression)
{
	if (Size <= 0 || Pixels.Num() != Size * Size)
	{
		return nullptr;
	}

	UTexture2D* Tex = UTexture2D::CreateTransient(Size, Size, PF_B8G8R8A8);
	if (!Tex)
	{
		return nullptr;
	}

	if (Outer)
	{
		Tex->Rename(nullptr, Outer);
	}
	else
	{
		Tex->AddToRoot();
	}

	Tex->SRGB = bSRGB;
	Tex->CompressionSettings = Compression;
	Tex->NeverStream = true;
	Tex->AddressX = TextureAddress::TA_Wrap;
	Tex->AddressY = TextureAddress::TA_Wrap;

	if (FTexturePlatformData* PlatformData = Tex->GetPlatformData())
	{
		if (PlatformData->Mips.Num() > 0)
		{
			void* Dest = PlatformData->Mips[0].BulkData.Lock(LOCK_READ_WRITE);
			if (Dest)
			{
				FMemory::Memcpy(Dest, Pixels.GetData(), static_cast<SIZE_T>(Pixels.Num()) * sizeof(FColor));
			}
			PlatformData->Mips[0].BulkData.Unlock();
		}
	}

	Tex->UpdateResource();
	return Tex;
}

FKairoPBRTextureSet FKairoProceduralTextureLib::GenerateSurfaceTextureSet(UObject* Outer, EKairoSurfaceKind SurfaceKind, int32 Resolution)
{
	const int32 Size = FMath::Clamp(Resolution, 32, 1024);
	TArray<float> HeightField;
	HeightField.SetNumUninitialized(Size * Size);

	TArray<FColor> AlbedoPixels;
	TArray<FColor> NormalPixels;
	TArray<FColor> ORMPixels;
	AlbedoPixels.SetNumUninitialized(Size * Size);
	NormalPixels.SetNumUninitialized(Size * Size);
	ORMPixels.SetNumUninitialized(Size * Size);

	const uint32 Seed = static_cast<uint32>(SurfaceKind) * 1337u + 42u;

	for (int32 Y = 0; Y < Size; ++Y)
	{
		const float V = static_cast<float>(Y) / static_cast<float>(Size);
		for (int32 X = 0; X < Size; ++X)
		{
			const float U = static_cast<float>(X) / static_cast<float>(Size);
			const int32 Idx = Y * Size + X;

			const float Macro = EvaluateTileableFBM(U, V, 6, 4, Seed);
			const float Micro = EvaluateTileableFBM(U, V, 24, 3, Seed + 512u);

			float Height = Macro * 0.65f + Micro * 0.35f;
			FLinearColor ColorLinear(0.2f, 0.2f, 0.2f, 1.0f);
			float AO = 0.85f;
			float Roughness = 0.7f;
			float Metallic = 0.0f;

			if (SurfaceKind == EKairoSurfaceKind::BrutalistConcrete)
			{
				const float Pits = (Micro < 0.28f) ? 0.12f : 0.0f;
				const float Seam = (FMath::Abs(FMath::Fmod(U * 4.0f, 1.0f) - 0.5f) > 0.485f) ? 0.15f : 0.0f;
				Height = FMath::Clamp(Height - Pits - Seam, 0.0f, 1.0f);
				const float Shade = FMath::Lerp(0.11f, 0.26f, Height);
				ColorLinear = FLinearColor(Shade * 0.96f, Shade * 0.98f, Shade * 1.02f, 1.0f);
				AO = FMath::Clamp(0.65f + Height * 0.35f, 0.0f, 1.0f);
				Roughness = FMath::Lerp(0.76f, 0.94f, 1.0f - Macro);
				Metallic = 0.02f;
			}
			else if (SurfaceKind == EKairoSurfaceKind::BrushedTitanium)
			{
				const float AnisoStreak = EvaluateTileableFBM(U * 0.25f, V * 2.5f, 16, 3, Seed + 99u);
				const float PanelGap = (FMath::Abs(FMath::Fmod(U * 2.0f, 1.0f) - 0.5f) > 0.49f || FMath::Abs(FMath::Fmod(V * 2.0f, 1.0f) - 0.5f) > 0.49f) ? 0.25f : 0.0f;
				Height = FMath::Clamp(AnisoStreak - PanelGap, 0.0f, 1.0f);
				const float Tone = FMath::Lerp(0.32f, 0.55f, Height);
				ColorLinear = FLinearColor(Tone * 0.92f, Tone * 0.96f, Tone * 1.05f, 1.0f);
				AO = (PanelGap > 0.0f) ? 0.45f : 0.95f;
				Roughness = FMath::Lerp(0.24f, 0.42f, 1.0f - AnisoStreak);
				Metallic = 0.92f;
			}
			else if (SurfaceKind == EKairoSurfaceKind::OxidizedRust)
			{
				Height = FMath::Clamp(Macro * 0.5f + Micro * 0.5f, 0.0f, 1.0f);
				ColorLinear = FLinearColor::LerpUsingHSV(FLinearColor(0.24f, 0.07f, 0.02f, 1.0f), FLinearColor(0.54f, 0.19f, 0.05f, 1.0f), Height);
				AO = FMath::Lerp(0.4f, 0.9f, Height);
				Roughness = FMath::Lerp(0.78f, 0.98f, 1.0f - Micro);
				Metallic = FMath::Lerp(0.15f, 0.04f, Height);
			}
			else // StasisFrost
			{
				const float Crystal = FMath::Abs(Macro - Micro);
				Height = FMath::Clamp(Crystal * 1.8f, 0.0f, 1.0f);
				ColorLinear = FLinearColor::LerpUsingHSV(FLinearColor(0.18f, 0.72f, 0.92f, 1.0f), FLinearColor(0.78f, 0.95f, 1.0f, 1.0f), Height);
				AO = 0.95f;
				Roughness = FMath::Lerp(0.08f, 0.26f, 1.0f - Height);
				Metallic = 0.35f;
			}

			HeightField[Idx] = Height;
			AlbedoPixels[Idx] = ColorLinear.ToFColor(true);
			ORMPixels[Idx] = FColor(
				static_cast<uint8>(FMath::Clamp(AO * 255.0f, 0.0f, 255.0f)),
				static_cast<uint8>(FMath::Clamp(Roughness * 255.0f, 0.0f, 255.0f)),
				static_cast<uint8>(FMath::Clamp(Metallic * 255.0f, 0.0f, 255.0f)),
				255);
		}
	}

	// Sobel height-to-normal pass with wrap-around sampling for seamless tiling
	const float NormalStrength = (SurfaceKind == EKairoSurfaceKind::BrushedTitanium) ? 2.2f : 3.8f;
	for (int32 Y = 0; Y < Size; ++Y)
	{
		const int32 Ym = (Y - 1 + Size) % Size;
		const int32 Yp = (Y + 1) % Size;
		for (int32 X = 0; X < Size; ++X)
		{
			const int32 Xm = (X - 1 + Size) % Size;
			const int32 Xp = (X + 1) % Size;

			const float Tl = HeightField[Ym * Size + Xm];
			const float T  = HeightField[Ym * Size + X];
			const float Tr = HeightField[Ym * Size + Xp];
			const float L  = HeightField[Y * Size + Xm];
			const float R  = HeightField[Y * Size + Xp];
			const float Bl = HeightField[Yp * Size + Xm];
			const float B  = HeightField[Yp * Size + X];
			const float Br = HeightField[Yp * Size + Xp];

			const float Dx = (Tr + 2.0f * R + Br) - (Tl + 2.0f * L + Bl);
			const float Dy = (Bl + 2.0f * B + Br) - (Tl + 2.0f * T + Tr);

			FVector N(-Dx * NormalStrength, -Dy * NormalStrength, 1.0f);
			N.Normalize();

			NormalPixels[Y * Size + X] = FColor(
				static_cast<uint8>(FMath::Clamp((N.X * 0.5 + 0.5) * 255.0, 0.0, 255.0)),
				static_cast<uint8>(FMath::Clamp((N.Y * 0.5 + 0.5) * 255.0, 0.0, 255.0)),
				static_cast<uint8>(FMath::Clamp((N.Z * 0.5 + 0.5) * 255.0, 0.0, 255.0)),
				255);
		}
	}

	FKairoPBRTextureSet OutSet;
	OutSet.BaseColor = CreateTextureFromPixels(Outer, Size, AlbedoPixels, true, TextureCompressionSettings::TC_Default);
	OutSet.NormalMap = CreateTextureFromPixels(Outer, Size, NormalPixels, false, TextureCompressionSettings::TC_Normalmap);
	OutSet.PackedORM = CreateTextureFromPixels(Outer, Size, ORMPixels, false, TextureCompressionSettings::TC_VectorDisplacementmap);
	return OutSet;
}
