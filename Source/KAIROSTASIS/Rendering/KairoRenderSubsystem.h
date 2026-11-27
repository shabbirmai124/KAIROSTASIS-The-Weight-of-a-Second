// Copyright KAIROSTASIS Studio. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Core/KairoTypes.h"
#include "KairoRenderSubsystem.generated.h"

class APostProcessVolume;
class UMaterialParameterCollection;

/**
 * World subsystem driving UE 5.8 Lumen/MegaLights post-process optics,
 * Accumulation Depth of Field, visor condensation/damage aberration, and
 * MPC_KairoTemporal shader parameters entirely in pure C++.
 */
UCLASS()
class KAIROSTASIS_API UKairoRenderSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	/** Ensures runtime MaterialParameterCollection and unbound PostProcessVolume exist. */
	void EnsureVisualPipelineInitialized();

	UMaterialParameterCollection* GetTemporalMPC() const { return TemporalMPC; }
	float GetCurrentVisorCondensation() const { return CurrentVisorCondensation; }
	float GetCurrentTemporalChromaticAberration() const { return CurrentChromaticAberration; }

private:
	void CreateRuntimeTemporalMPC();
	void EnsureGlobalPostProcessVolume();

	UPROPERTY()
	TObjectPtr<UMaterialParameterCollection> TemporalMPC = nullptr;

	UPROPERTY()
	TObjectPtr<APostProcessVolume> GlobalPostProcessVolume = nullptr;

	float CurrentVisorCondensation = 0.0f;
	float CurrentChromaticAberration = 0.0f;
};
