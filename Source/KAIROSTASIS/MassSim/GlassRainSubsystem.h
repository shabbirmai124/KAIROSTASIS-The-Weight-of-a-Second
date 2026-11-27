// Copyright KAIROSTASIS Studio. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "MassArchetypeTypes.h"
#include "MassEntityTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "GlassRainSubsystem.generated.h"

class AActor;
class UInstancedStaticMeshComponent;
class UMaterialInterface;

/**
 * World subsystem managing 50,000+ MassEntity Glass-Rain droplets rendered via
 * zero-allocation InstancedStaticMesh batch updates and deterministic relative-velocity
 * laceration physics.
 */
UCLASS()
class KAIROSTASIS_API UGlassRainSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Spawns a volume of suspended/falling Glass-Rain MassEntity droplets. */
	void SpawnGlassRainField(const FVector& InCenter, const FVector& InHalfExtent, int32 InDropletCount = 50000);

	/** Destroys all spawned Glass-Rain entities and visual ISM instances. */
	void ClearGlassRainField();

	/** Deterministic helper evaluating laceration damage from player vs droplet relative speed. */
	static float EvaluateRelativeImpactDamage(float RelativeSpeedCmPerSec, float DropletTimeScale, float DeltaSeconds, float SafeThresholdCmPerSec = 280.0f);

	int32 GetActiveDropletCount() const { return ActiveEntities.Num(); }
	FVector GetFieldCenter() const { return FieldCenter; }
	FVector GetFieldHalfExtent() const { return FieldHalfExtent; }
	TArray<FTransform>& GetMutableInstanceTransformBuffer() { return CachedInstanceTransforms; }
	void CommitInstanceTransforms();

	static constexpr float DefaultGlassRainSafeSpeedCmPerSec = 280.0f;

private:
	void EnsureVisualHost();

	UPROPERTY()
	TObjectPtr<AActor> RainVisualHost = nullptr;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> DropletISM = nullptr;

	TArray<FMassEntityHandle> ActiveEntities;
	TArray<FTransform> CachedInstanceTransforms;
	FVector FieldCenter = FVector::ZeroVector;
	FVector FieldHalfExtent = FVector(1200.0, 1200.0, 600.0);
};
