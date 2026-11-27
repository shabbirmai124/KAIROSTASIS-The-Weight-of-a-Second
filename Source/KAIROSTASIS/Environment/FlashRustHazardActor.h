// Copyright KAIROSTASIS Studio. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FlashRustHazardActor.generated.h"

class USphereComponent;
class UPointLightComponent;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;

/**
 * Accelerated temporal wind pocket (+5,000x default) that corrodes exo-suit seals
 * on Null-Walkers stepping inside without an active 1.0x Harmonic Bubble.
 */
UCLASS()
class KAIROSTASIS_API AFlashRustHazardActor : public AActor
{
	GENERATED_BODY()

public:
	AFlashRustHazardActor();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaTime) override;

	void ConfigureHazard(float InRadiusCm, float InAcceleratedTimeScale, float InSealDamagePerSecond);

private:
	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Hazard")
	TObjectPtr<USphereComponent> HazardSphere = nullptr;

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Hazard")
	TObjectPtr<UPointLightComponent> RustGlowLight = nullptr;

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Hazard")
	TObjectPtr<UStaticMeshComponent> HazardShellMesh = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> HazardShellMaterial = nullptr;

	UPROPERTY(EditAnywhere, Category = "KAIROSTASIS|Hazard")
	float HazardRadiusCm = 420.0f;

	UPROPERTY(EditAnywhere, Category = "KAIROSTASIS|Hazard")
	float AcceleratedTimeScale = 5000.0f;

	UPROPERTY(EditAnywhere, Category = "KAIROSTASIS|Hazard")
	float SuitSealDamagePerSecond = 8.5f;

	int32 RegisteredZoneId = INDEX_NONE;
};
