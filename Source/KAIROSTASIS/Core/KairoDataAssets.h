// Copyright KAIROSTASIS Studio. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Core/KairoTypes.h"
#include "KairoDataAssets.generated.h"

class UStaticMesh;
class UMaterialInterface;
class USoundBase;

/**
 * Pure C++ PrimaryDataAsset defining an exo-suit hardware module upgrade.
 * Streamed asynchronously via FStreamableManager without Blueprint classes.
 */
UCLASS()
class KAIROSTASIS_API UKairoSuitModuleDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	virtual FPrimaryAssetId GetPrimaryAssetId() const override;

	UPROPERTY(EditDefaultsOnly, Category = "SuitModule")
	FName ModuleId = FName(TEXT("SuitModule_Default"));

	UPROPERTY(EditDefaultsOnly, Category = "SuitModule")
	FText DisplayName;

	UPROPERTY(EditDefaultsOnly, Category = "SuitModule")
	FText EngineeringDescription;

	UPROPERTY(EditDefaultsOnly, Category = "SuitModule")
	int32 RewindBufferBonusSnapshots = 300;

	UPROPERTY(EditDefaultsOnly, Category = "SuitModule")
	float ThermalDissipationBonus = 0.25f;

	UPROPERTY(EditDefaultsOnly, Category = "SuitModule")
	bool bEnablesDualBeamStasis = false;

	UPROPERTY(EditDefaultsOnly, Category = "SuitModule")
	TSoftObjectPtr<UStaticMesh> ModuleAttachmentMesh;

	UPROPERTY(EditDefaultsOnly, Category = "SuitModule")
	TSoftObjectPtr<UMaterialInterface> SubstrateOverrideMaterial;
};

/**
 * Pure C++ PrimaryDataAsset defining an extractable Amber Moment vignette.
 */
UCLASS()
class KAIROSTASIS_API UKairoAmberMomentDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	virtual FPrimaryAssetId GetPrimaryAssetId() const override;

	UPROPERTY(EditDefaultsOnly, Category = "AmberMoment")
	FName MomentId = FName(TEXT("Amber_Megalopolis_01"));

	UPROPERTY(EditDefaultsOnly, Category = "AmberMoment")
	FText MomentTitle;

	UPROPERTY(EditDefaultsOnly, Category = "AmberMoment")
	FText OrbitalArchiveSummary;

	UPROPERTY(EditDefaultsOnly, Category = "AmberMoment")
	float ExtractionDurationSeconds = 3.5f;

	UPROPERTY(EditDefaultsOnly, Category = "AmberMoment")
	float DestabilizationRadiusCm = 3500.0f;

	UPROPERTY(EditDefaultsOnly, Category = "AmberMoment")
	float CollapseEscapeDurationSeconds = 45.0f;

	UPROPERTY(EditDefaultsOnly, Category = "AmberMoment")
	TSoftObjectPtr<UStaticMesh> ArtifactMesh;

	UPROPERTY(EditDefaultsOnly, Category = "AmberMoment")
	TSoftObjectPtr<USoundBase> ExtractionResonanceSound;
};
