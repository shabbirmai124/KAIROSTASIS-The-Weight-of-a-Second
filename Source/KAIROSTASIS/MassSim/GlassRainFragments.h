// Copyright KAIROSTASIS Studio. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "MassEntityTypes.h"
#include "GlassRainFragments.generated.h"

/**
 * Spatial position and wrap-around bounds index for a simulated Glass-Rain droplet.
 */
USTRUCT()
struct KAIROSTASIS_API FGlassRainPositionFragment : public FMassFragment
{
	GENERATED_BODY()

	UPROPERTY()
	FVector WorldPosition = FVector::ZeroVector;

	UPROPERTY()
	float DropletScale = 1.0f;

	UPROPERTY()
	int32 InstanceIndex = INDEX_NONE;
};

/**
 * Base raindrop velocity before local temporal dilation scaling.
 */
USTRUCT()
struct KAIROSTASIS_API FGlassRainVelocityFragment : public FMassFragment
{
	GENERATED_BODY()

	UPROPERTY()
	FVector BaseVelocity = FVector(0.0, 0.0, -1350.0);
};

/**
 * Cached local time-dilation factor and frozen state for the droplet.
 */
USTRUCT()
struct KAIROSTASIS_API FGlassRainTimeScaleFragment : public FMassFragment
{
	GENERATED_BODY()

	UPROPERTY()
	float LocalTimeScale = 1.0f;

	UPROPERTY()
	bool bIsFrozenNeedle = false;
};

/**
 * MassEntity tag applied conceptually when tracking stasis droplets.
 */
USTRUCT()
struct KAIROSTASIS_API FGlassRainFrozenTag : public FMassTag
{
	GENERATED_BODY()
};
