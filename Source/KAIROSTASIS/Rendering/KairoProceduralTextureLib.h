// Copyright KAIROSTASIS Studio. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/TextureDefines.h"

class UTexture2D;

/**
 * Supported procedural PBR material families synthesized at runtime in pure C++.
 */
enum class EKairoSurfaceKind : uint8
{
	BrutalistConcrete = 0,
	BrushedTitanium = 1,
	OxidizedRust = 2,
	StasisFrost = 3
};

/**
 * Packaged deterministic PBR texture set (Albedo, Sobel Normal, packed ORM).
 */
struct KAIROSTASIS_API FKairoPBRTextureSet
{
	UTexture2D* BaseColor = nullptr;
	UTexture2D* NormalMap = nullptr;
	UTexture2D* PackedORM = nullptr; // R=AO, G=Roughness, B=Metallic
};

/**
 * Pure C++ procedural PBR texture generator using tileable multi-octave FBM/Worley noise
 * and Sobel height-to-normal derivation with zero external art dependencies.
 */
class KAIROSTASIS_API FKairoProceduralTextureLib
{
public:
	/** Generates a complete tileable PBR texture triplet for the specified surface family. */
	static FKairoPBRTextureSet GenerateSurfaceTextureSet(UObject* Outer, EKairoSurfaceKind SurfaceKind, int32 Resolution = 256);

	/** Evaluates deterministic tileable Fractional Brownian Motion in [0, 1]. */
	static float EvaluateTileableFBM(float U, float V, int32 Period, int32 Octaves, uint32 Seed);

private:
	static UTexture2D* CreateTextureFromPixels(UObject* Outer, int32 Size, const TArray<FColor>& Pixels, bool bSRGB, TextureCompressionSettings Compression);
	static float ValueNoiseTileable(float X, float Y, int32 Period, uint32 Seed);
};
