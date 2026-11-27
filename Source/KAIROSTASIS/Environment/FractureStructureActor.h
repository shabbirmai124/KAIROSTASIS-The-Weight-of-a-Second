// Copyright KAIROSTASIS Studio. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FractureStructureActor.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class UGeometryCollectionComponent;
class UGeometryCollection;
class UChronoPhysicsComponent;
struct FChaosBreakEvent;

/**
 * Temporal destructible structure integrating Chaos Geometry Collections
 * (or procedural fallback static mesh geometry) with UChronoPhysicsComponent
 * so bridges, pillars, and titanium vault doors rust, fracture, and rewind cleanly.
 */
UCLASS()
class KAIROSTASIS_API AFractureStructureActor : public AActor
{
	GENERATED_BODY()

public:
	AFractureStructureActor();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Configures structural dimensions and optional Geometry Collection asset purely in C++. */
	void ConfigureStructure(const FVector& InExtentScale, bool bStartSimulatingPhysics, float InDecayRateMultiplier = 1.0f, UGeometryCollection* InRestCollection = nullptr);

	UChronoPhysicsComponent* GetChronoPhysicsComponent() const { return ChronoPhysicsComp; }
	UStaticMeshComponent* GetFallbackMeshComponent() const { return FallbackMeshComp; }
	UGeometryCollectionComponent* GetGeometryCollectionComponent() const { return GeometryCollectionComp; }

private:
	UFUNCTION()
	void HandleStructuralCollapse(AActor* CollapsedActor);

	UFUNCTION()
	void HandleChaosBreakEvent(const FChaosBreakEvent& BreakEvent);

	void ApplyChaosCollapseStrainField();

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Environment")
	TObjectPtr<USceneComponent> StructureRoot = nullptr;

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Environment")
	TObjectPtr<UStaticMeshComponent> FallbackMeshComp = nullptr;

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Environment")
	TObjectPtr<UGeometryCollectionComponent> GeometryCollectionComp = nullptr;

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Environment")
	TObjectPtr<UChronoPhysicsComponent> ChronoPhysicsComp = nullptr;

	UPROPERTY(EditAnywhere, Category = "KAIROSTASIS|Environment")
	TObjectPtr<UGeometryCollection> RestCollectionAsset = nullptr;

	UPROPERTY(EditAnywhere, Category = "KAIROSTASIS|Environment")
	float CollapseStrainMagnitude = 500000.0f;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> SpawnedDebrisChunks;

	bool bStartedStaticBarrier = false;
	FVector ConfiguredExtentScale = FVector::OneVector;
};
