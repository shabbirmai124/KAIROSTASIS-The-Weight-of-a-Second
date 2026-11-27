// Copyright KAIROSTASIS Studio. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "Engine/StreamableManager.h"
#include "Core/KairoTypes.h"
#include "KairoGameInstance.generated.h"

class UKairoSuitModuleDataAsset;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnKairoGraphicsProfileChanged, EKairoGraphicsProfile /*NewProfile*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnKairoSuitUpgradesChanged, const FExoSuitUpgradeState& /*Upgrades*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnKairoAmberInventoryChanged, int32 /*TotalExtracted*/);

/**
 * Persistent pure C++ GameInstance managing orbital progression, extracted Amber Moments,
 * exo-suit hardware upgrades, async PrimaryDataAsset streaming, and Lumen scalability profiles.
 */
UCLASS()
class KAIROSTASIS_API UKairoGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	virtual void Init() override;
	virtual void Shutdown() override;

	/** Selects which procedural/data-driven map AKairoLevelBootstrapper builds on load. */
	void SetActiveMapId(EKairoMapId InMapId);
	EKairoMapId GetActiveMapId() const { return ActiveMapId; }

	/** Applies Lumen High or Lumen Lite profile CVars at runtime. */
	void SetGraphicsProfile(EKairoGraphicsProfile InProfile);
	EKairoGraphicsProfile GetGraphicsProfile() const { return ActiveGraphicsProfile; }

	/** Records an extracted Amber Moment and unlocks progressive suit hardware upgrades. */
	void RecordExtractedAmberMoment(const FAmberMomentRecord& InRecord);
	const TArray<FAmberMomentRecord>& GetExtractedMoments() const { return ExtractedMoments; }

	/** Streams a Suit Module PrimaryDataAsset asynchronously via FStreamableManager and applies upgrades. */
	void RequestAsyncSuitModuleInstall(const FSoftObjectPath& ModuleAssetPath);
	void ApplySuitModuleData(const UKairoSuitModuleDataAsset* ModuleData);

	/** Applies a runtime Exo-Suit hardware pickup bonus directly in pure C++ and persists progress. */
	void InstallRuntimeSuitUpgrade(int32 RewindBufferBonus, float ThermalDissipationBonus, float HarmonicRadiusBonusCm, bool bUnlockDualBeam);

	/** Persists run outcome statistics (extraction time, shelter collapses) cleanly to slot. */
	void RecordRunOutcome(bool bSucceeded, float ExtractionTimeSeconds, int32 SheltersCompromisedThisRun);

	/** Saves/loads progression cleanly via UKairoSaveGame without external Blueprints. */
	bool SaveProgressionToSlot(const FString& SlotName = TEXT("KairoSaveSlot_01"));
	bool LoadProgressionFromSlot(const FString& SlotName = TEXT("KairoSaveSlot_01"));

	const FExoSuitUpgradeState& GetSuitUpgrades() const { return SuitUpgrades; }
	int32 GetTotalSurfaceSheltersDestabilized() const { return TotalSurfaceSheltersDestabilized; }
	int32 GetCompletedRunCount() const { return CompletedRunCount; }
	float GetBestExtractionTimeSeconds() const { return BestExtractionTimeSeconds; }

	FOnKairoGraphicsProfileChanged OnGraphicsProfileChanged;
	FOnKairoSuitUpgradesChanged OnSuitUpgradesChanged;
	FOnKairoAmberInventoryChanged OnAmberInventoryChanged;

private:
	void ApplyGraphicsCVars(EKairoGraphicsProfile Profile);
	void OnSuitModuleAsyncLoaded(FSoftObjectPath LoadedPath);

	UPROPERTY()
	EKairoMapId ActiveMapId = EKairoMapId::MainMenu;

	UPROPERTY()
	EKairoGraphicsProfile ActiveGraphicsProfile = EKairoGraphicsProfile::LumenHigh;

	UPROPERTY()
	FExoSuitUpgradeState SuitUpgrades;

	UPROPERTY()
	TArray<FAmberMomentRecord> ExtractedMoments;

	int32 TotalSurfaceSheltersDestabilized = 0;
	int32 CompletedRunCount = 0;
	float BestExtractionTimeSeconds = 0.0f;

	TSharedPtr<FStreamableHandle> ActiveModuleLoadHandle;
};
