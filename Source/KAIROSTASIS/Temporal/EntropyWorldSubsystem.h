// Copyright KAIROSTASIS Studio. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Core/KairoTypes.h"
#include "EntropyWorldSubsystem.generated.h"

/**
 * Spatial temporal field descriptor tracked by UEntropyWorldSubsystem.
 */
USTRUCT()
struct KAIROSTASIS_API FTemporalZone
{
	GENERATED_BODY()

	UPROPERTY()
	int32 ZoneId = INDEX_NONE;

	UPROPERTY()
	ETemporalZoneShape Shape = ETemporalZoneShape::Sphere;

	UPROPERTY()
	FVector Center = FVector::ZeroVector;

	UPROPERTY()
	FVector BoxExtent = FVector(300.0, 300.0, 300.0);

	UPROPERTY()
	float Radius = 300.0f;

	UPROPERTY()
	float FalloffDistance = 60.0f;

	UPROPERTY()
	float TimeScale = 1.0f; // 0.0 = Stasis, <0 = Rewind, >1 = Hyper-Decay

	UPROPERTY()
	int32 Priority = 0;

	UPROPERTY()
	float RemainingLifetime = -1.0f; // < 0 means persistent
};

DECLARE_MULTICAST_DELEGATE_ThreeParams(FOnTemporalFieldChanged, int32 /*ZoneId*/, FVector /*Center*/, float /*TimeScale*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnTemporalDestabilizationWave, FVector /*Origin*/, float /*RadiusCm*/);

/**
 * Thread-safe global spatial registry managing overlapping temporal micro-climates.
 * Evaluates net time flow and spatial gradients for any 3D world position.
 */
UCLASS()
class KAIROSTASIS_API UEntropyWorldSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	/** Registers a spherical temporal zone and returns its unique ZoneId. */
	int32 RegisterTemporalZone(const FVector& InCenter, float InRadius, float InTimeScale, int32 InPriority = 0, float InFalloffDistance = 60.0f, float InLifetimeSeconds = -1.0f);

	/** Registers a box-shaped temporal zone and returns its unique ZoneId. */
	int32 RegisterBoxTemporalZone(const FVector& InCenter, const FVector& InBoxExtent, float InTimeScale, int32 InPriority = 0, float InFalloffDistance = 60.0f, float InLifetimeSeconds = -1.0f);

	/** Updates an existing spherical zone's center, radius, and time scale in place. */
	bool UpdateTemporalZone(int32 InZoneId, const FVector& InCenter, float InRadius, float InTimeScale);

	/** Updates an existing box zone's center, half-extents, and time scale in place. */
	bool UpdateBoxTemporalZone(int32 InZoneId, const FVector& InCenter, const FVector& InBoxExtent, float InTimeScale);

	/** Removes a registered zone by ID. */
	void RemoveTemporalZone(int32 InZoneId);

	/** Removes all registered zones (used when resetting procedural arenas). */
	void ClearAllTemporalZones();

	/** Thread-safe evaluation of net time scale at WorldPos using priority-ordered edge blending. */
	float GetLocalTimeScaleAt(const FVector& WorldPos) const;

	/** Computes spatial gradient vector of local time dilation around WorldPos. */
	FVector GetTemporalGradientAt(const FVector& WorldPos, float SampleStepCm = 25.0f) const;

	/** Triggers a destabilizing temporal wave (e.g. upon Amber Moment extraction). */
	void TriggerDestabilizationWave(const FVector& InOrigin, float InRadiusCm, float InChaosTimeScale = 4500.0f, float InDurationSeconds = 25.0f);

	/** Returns the count of currently active temporal zones. */
	int32 GetActiveZoneCount() const;

	FOnTemporalFieldChanged OnTemporalFieldChanged;
	FOnTemporalDestabilizationWave OnTemporalDestabilizationWave;

private:
	static float ComputeZoneWeight(const FTemporalZone& Zone, const FVector& WorldPos);

	mutable FRWLock ZonesLock;
	TArray<FTemporalZone> ActiveZones;
	int32 NextZoneId = 1;
};
