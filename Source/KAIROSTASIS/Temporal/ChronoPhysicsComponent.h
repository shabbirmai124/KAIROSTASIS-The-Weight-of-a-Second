// Copyright KAIROSTASIS Studio. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ChronoPhysicsComponent.generated.h"

class UPrimitiveComponent;
class UMaterialInstanceDynamic;

/**
 * Deterministic physics and thermodynamic snapshot stored in the fixed ring-buffer.
 */
struct KAIROSTASIS_API FPhysicsSnapshot
{
	FTransform Transform = FTransform::Identity;
	FVector LinearVelocity = FVector::ZeroVector;
	FVector AngularVelocity = FVector::ZeroVector;
	float DecayLevel = 0.0f;
	float TemperatureKelvin = 293.15f;
};

DECLARE_MULTICAST_DELEGATE_OneParam(FOnStructuralCollapse, AActor* /*CollapsedOwner*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnChronoStateUpdated, float /*LocalTimeScale*/, float /*DecayProgress*/);

/**
 * Attachable C++ component granting any physical mesh or Chaos Geometry Collection
 * zero-allocation deterministic rewind, momentum-preserving Stasis Lock, and
 * Hyper-Entropy corrosion/collapse driven via Substrate material scalar hooks.
 */
UCLASS()
class KAIROSTASIS_API UChronoPhysicsComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UChronoPhysicsComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Overrides target primitive manually (useful for procedural actors or tests). */
	void SetTargetPrimitive(UPrimitiveComponent* InPrimitive);

	/** Rebinds dynamic wear material from TargetPrim slot 0 after runtime material replacement. */
	void RefreshWearMaterial();

	/** Records an immediate baseline snapshot (e.g. after programmatic spawn configuration). */
	void SeedInitialSnapshot();

	/** Resizes the pre-allocated ring-buffer safely before active play (e.g. suit upgrades). */
	void ConfigureRingBufferCapacity(int32 InNewCapacity);

	/** Applies a temporary local time-scale override from the Phase Resonator. */
	void ApplyResonatorOverride(float InOverrideScale, float InDurationSeconds);

	/** Clears any active Phase Resonator override immediately. */
	void ClearResonatorOverride();

	/** Deterministic tick entry point callable directly from world simulation or unit tests. */
	void EvaluateChronoStep(float DeltaTime, float EffectiveTimeScale);

	/** Advances corrosion decay directly and triggers collapse if integrity hits zero. */
	void ApplyHyperDecay(float EffectiveDeltaSeconds);

	/** Records the current primitive transform, velocities, decay, and thermal state without heap allocation. */
	void RecordSnapshot();

	/** Steps backwards smoothly through the ring-buffer according to RewindSpeedMultiplier (> 0). */
	void StepRewind(float DeltaTime, float RewindSpeedMultiplier);

	float GetCurrentDecay() const { return CurrentDecay; }
	float GetCurrentTemperatureKelvin() const { return CurrentTemperatureKelvin; }
	bool HasCollapsed() const { return bHasCollapsed; }
	bool IsInStasisLock() const { return bIsStasisLocked; }
	int32 GetStoredSnapshotCount() const { return StoredCount; }
	int32 GetMaxSnapshotCapacity() const { return MaxSnapshots; }
	SIZE_T GetRingBufferMemoryBytes() const { return HistoryBuffer.GetAllocatedSize(); }
	FVector GetSavedStasisLinearVelocity() const { return SavedStasisLinearVelocity; }
	float GetLastEvaluatedTimeScale() const { return LastEvaluatedTimeScale; }

	FOnStructuralCollapse OnStructuralCollapse;
	FOnChronoStateUpdated OnChronoStateUpdated;

	UPROPERTY(EditAnywhere, Category = "KAIROSTASIS|Chrono")
	float DecayRatePerSecondAtHyperTime = 0.0000333f; // ~3s at +10,000x reaches 1.0

	UPROPERTY(EditAnywhere, Category = "KAIROSTASIS|Chrono")
	bool bAllowRewindRestorationAfterCollapse = true;

private:
	void EnterStasisLock();
	void ExitStasisLock();
	void PushMaterialParameters();

	static constexpr int32 DefaultMaxSnapshots = 600; // 10s at 60Hz
	int32 MaxSnapshots = DefaultMaxSnapshots;
	TArray<FPhysicsSnapshot> HistoryBuffer;
	int32 WriteIndex = 0;
	int32 StoredCount = 0;

	float RewindAccumulator = 0.0f;
	float CurrentDecay = 0.0f;
	float CurrentTemperatureKelvin = 293.15f;
	float LastEvaluatedTimeScale = 1.0f;

	bool bHasCollapsed = false;
	bool bIsStasisLocked = false;
	bool bShouldSimulateInForwardTime = false;

	FVector SavedStasisLinearVelocity = FVector::ZeroVector;
	FVector SavedStasisAngularVelocity = FVector::ZeroVector;

	bool bHasResonatorOverride = false;
	float ResonatorOverrideScale = 1.0f;
	float ResonatorOverrideRemaining = 0.0f;

	UPROPERTY()
	TObjectPtr<UPrimitiveComponent> TargetPrim = nullptr;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> WearMaterial = nullptr;
};
