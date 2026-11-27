// Copyright KAIROSTASIS Studio. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/KairoTypes.h"
#include "TemporalAnomalyVolume.generated.h"

class UStaticMeshComponent;
class UMaterialInstanceDynamic;

/**
 * World-placed temporal anomaly emitter registering spherical or box micro-climates
 * with UEntropyWorldSubsystem and driving diegetic Substrate boundary shaders.
 */
UCLASS()
class KAIROSTASIS_API ATemporalAnomalyVolume : public AActor
{
	GENERATED_BODY()

public:
	ATemporalAnomalyVolume();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaTime) override;

	void ConfigureAnomaly(ETemporalAnomalyKind InKind, ETemporalZoneShape InShape, float InRadiusCm, const FVector& InBoxExtentCm, float InTimeScale, int32 InPriority = 0);

	ETemporalAnomalyKind GetAnomalyKind() const { return AnomalyKind; }
	float GetConfiguredTimeScale() const { return TimeScale; }
	float GetAnomalyRadiusCm() const { return RadiusCm; }

private:
	void RegisterZoneWithSubsystem();
	void RefreshVisualBoundary();

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Temporal")
	TObjectPtr<UStaticMeshComponent> BoundaryMesh;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> BoundaryMaterial;

	UPROPERTY(EditAnywhere, Category = "KAIROSTASIS|Temporal")
	ETemporalAnomalyKind AnomalyKind = ETemporalAnomalyKind::SlowTimeShear;

	UPROPERTY(EditAnywhere, Category = "KAIROSTASIS|Temporal")
	ETemporalZoneShape ZoneShape = ETemporalZoneShape::Sphere;

	UPROPERTY(EditAnywhere, Category = "KAIROSTASIS|Temporal")
	float RadiusCm = 450.0f;

	UPROPERTY(EditAnywhere, Category = "KAIROSTASIS|Temporal")
	FVector BoxExtentCm = FVector(450.0, 450.0, 450.0);

	UPROPERTY(EditAnywhere, Category = "KAIROSTASIS|Temporal")
	float FalloffCm = 80.0f;

	UPROPERTY(EditAnywhere, Category = "KAIROSTASIS|Temporal")
	float TimeScale = 0.001f;

	UPROPERTY(EditAnywhere, Category = "KAIROSTASIS|Temporal")
	int32 ZonePriority = 1;

	UPROPERTY(EditAnywhere, Category = "KAIROSTASIS|Temporal")
	bool bPulseTimeScale = false;

	float PulsePhaseSeconds = 0.0f;
	int32 RegisteredZoneId = INDEX_NONE;
};
