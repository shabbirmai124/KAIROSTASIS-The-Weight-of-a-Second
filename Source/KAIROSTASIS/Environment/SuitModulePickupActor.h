// Copyright KAIROSTASIS Studio. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SuitModulePickupActor.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UProceduralMeshComponent;
class UPointLightComponent;

/**
 * In-world Exo-Suit hardware module upgrade pod that Null-Walkers inspect and
 * install via [E] to expand Chrono-Rewind capacity, Thermal Dissipation, and Harmonic Shielding.
 */
UCLASS()
class KAIROSTASIS_API ASuitModulePickupActor : public AActor
{
	GENERATED_BODY()

public:
	ASuitModulePickupActor();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	void ConfigureUpgradeModule(
		const FString& InModuleTitle,
		int32 InRewindBufferBonus,
		float InThermalBonus,
		float InHarmonicRadiusBonusCm,
		bool bInUnlockDualBeam);

	/** Installs the module into UKairoGameInstance and returns true on first collection. */
	bool CollectUpgradeModule();

	bool IsCollected() const { return bCollected; }
	float GetInteractRadiusCm() const { return InteractRadiusCm; }
	const FString& GetModuleTitle() const { return ModuleTitle; }

private:
	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Upgrades")
	TObjectPtr<USphereComponent> InteractSphere = nullptr;

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Upgrades")
	TObjectPtr<UProceduralMeshComponent> PedestalMesh = nullptr;

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Upgrades")
	TObjectPtr<UStaticMeshComponent> ModuleCoreMesh = nullptr;

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Upgrades")
	TObjectPtr<UPointLightComponent> ModuleGlowLight = nullptr;

	FString ModuleTitle = TEXT("CRYO-THERMAL SINK COIL MK.II");
	int32 RewindBufferBonus = 180;
	float ThermalBonus = 0.25f;
	float HarmonicRadiusBonusCm = 120.0f;
	bool bUnlockDualBeam = false;

	float InteractRadiusCm = 240.0f;
	float HoverPhase = 0.0f;
	bool bCollected = false;
};
