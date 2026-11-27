// Copyright KAIROSTASIS Studio. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ExtractionBeaconActor.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UPointLightComponent;

/**
 * Orbital tether extraction pad completing the vertical slice mission when
 * the Null-Walker reaches it during EMissionState::ExtractionEscape.
 */
UCLASS()
class KAIROSTASIS_API AExtractionBeaconActor : public AActor
{
	GENERATED_BODY()

public:
	AExtractionBeaconActor();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

private:
	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Extraction")
	TObjectPtr<USphereComponent> ExtractionZone = nullptr;

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Extraction")
	TObjectPtr<UStaticMeshComponent> PadMesh = nullptr;

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Extraction")
	TObjectPtr<UStaticMeshComponent> VerticalBeamMesh = nullptr;

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Extraction")
	TObjectPtr<UPointLightComponent> BeaconLight = nullptr;

	float BeaconPulsePhase = 0.0f;
	float ExtractionRadiusCm = 280.0f;
};
