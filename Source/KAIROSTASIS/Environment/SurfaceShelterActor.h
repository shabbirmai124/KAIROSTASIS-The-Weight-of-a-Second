// Copyright KAIROSTASIS Studio. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SurfaceShelterActor.generated.h"

class UPointLightComponent;
class UProceduralMeshComponent;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnSurfaceShelterCollapsed, const FString& /*ShelterLabel*/);

/**
 * Habitable 1.0x survivor enclave pocket near fracture sites.
 * Extracting nearby Amber Moments triggers a temporal destabilization wave that
 * shatters this shelter's Harmonic stabilizer, realizing the moral consequence of KAIROSTASIS.
 */
UCLASS()
class KAIROSTASIS_API ASurfaceShelterActor : public AActor
{
	GENERATED_BODY()

public:
	ASurfaceShelterActor();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaTime) override;

	void ConfigureShelter(const FString& InShelterLabel, float InShelterRadiusCm);
	void ForceCollapseShelter();

	bool IsShelterIntact() const { return bShelterIntact; }
	const FString& GetShelterLabel() const { return ShelterLabel; }

	FOnSurfaceShelterCollapsed OnSurfaceShelterCollapsed;

private:
	void HandleDestabilizationWave(FVector WaveOrigin, float WaveRadiusCm);

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Shelter")
	TObjectPtr<UProceduralMeshComponent> ShelterCollarMesh = nullptr;

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Shelter")
	TObjectPtr<UStaticMeshComponent> ContainmentDomeMesh = nullptr;

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Shelter")
	TObjectPtr<UStaticMeshComponent> BeaconCoreMesh = nullptr;

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Shelter")
	TObjectPtr<UPointLightComponent> ShelterLight = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> DomeShellMaterial = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> BeaconMaterial = nullptr;

	FString ShelterLabel = TEXT("SURFACE ENCLAVE S-09 (7 SURVIVORS)");
	float ShelterRadiusCm = 460.0f;
	float PulseClock = 0.0f;
	int32 RegisteredZoneId = INDEX_NONE;
	FDelegateHandle DestabilizationHandle;
	bool bShelterIntact = true;
};
