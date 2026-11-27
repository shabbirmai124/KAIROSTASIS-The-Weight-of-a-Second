// Copyright KAIROSTASIS Studio. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Rendering/KairoProceduralTextureLib.h"

class UMaterialInterface;
class UMaterialInstanceDynamic;

/**
 * Pure C++ material builder generating PBR Dynamic Material Instances driven by
 * procedural textures and temporal shader scalars (RustProgress, StasisFrost, ChronoDistortion).
 */
class KAIROSTASIS_API FKairoMaterialFactory
{
public:
	static UMaterialInstanceDynamic* CreatePBRTemporalSurface(UObject* Outer, EKairoSurfaceKind SurfaceKind, const FLinearColor& TintColor = FLinearColor::White, const FVector2D& UVTiling = FVector2D(1.0, 1.0));
	static UMaterialInstanceDynamic* CreateGlassRainMaterial(UObject* Outer);
	static UMaterialInstanceDynamic* CreateEmissiveAccentMaterial(UObject* Outer, const FLinearColor& EmissiveColor);
	static UMaterialInstanceDynamic* CreateTemporalFieldShellMaterial(UObject* Outer, const FLinearColor& FieldColor, float OpacityScale = 0.45f, float FresnelExponent = 2.4f);
};
