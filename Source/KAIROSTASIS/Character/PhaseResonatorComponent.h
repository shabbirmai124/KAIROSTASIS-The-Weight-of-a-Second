// Copyright KAIROSTASIS Studio. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "Core/KairoTypes.h"
#include "PhaseResonatorComponent.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;
class UChronoPhysicsComponent;
class UMaterialInstanceDynamic;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnResonatorModeChanged, EPhaseResonatorMode /*NewMode*/);

/**
 * Wrist-mounted Phase Resonator driving Stasis Lock (0.0x), Deterministic Rewind (-2.5x),
 * Hyper-Entropy (+10,000x), and Harmonic Bubble (1.0x 6m anchor) in pure C++.
 */
UCLASS()
class KAIROSTASIS_API UPhaseResonatorComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	UPhaseResonatorComponent();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	void SetMode(EPhaseResonatorMode InMode);
	void CycleMode();
	void SetPrimaryTriggerHeld(bool bHeld);
	void SetHarmonicBubbleHeld(bool bHeld);

	void ConfigureUpgradeState(const FExoSuitUpgradeState& InUpgrades);

	EPhaseResonatorMode GetActiveMode() const { return ActiveMode; }
	bool IsPrimaryFiring() const { return bPrimaryTriggerHeld && !bIsOverheated && CapacitorCharge > 0.5f; }
	bool IsHarmonicBubbleActive() const { return ActiveHarmonicZoneId != INDEX_NONE; }
	float GetCapacitorCharge() const { return CapacitorCharge; }
	float GetThermalLoad() const { return ThermalLoad; }
	bool IsOverheated() const { return bIsOverheated; }
	FVector GetLastBeamImpactPoint() const { return LastBeamImpactPoint; }
	bool HasActiveBeamImpact() const { return bHasBeamImpact; }
	bool HasActiveSecondaryStasis() const { return LockedSecondaryTarget.IsValid() && SecondaryStasisRemaining > 0.0f; }
	AActor* GetLockedSecondaryTarget() const { return LockedSecondaryTarget.Get(); }

	/** Populates crosshair physics target telemetry for diegetic visor readout. */
	bool GetTargetedPhysicsTelemetry(FString& OutLabel, float& OutTimeScale, float& OutDecayPct, float& OutBufferSec) const;

	FOnResonatorModeChanged OnResonatorModeChanged;

private:
	void UpdateThermalAndCapacitor(float DeltaTime, bool bDrainingPrimary, bool bDrainingBubble);
	void UpdateCrosshairInspection();
	void UpdateGauntletVisuals(float DeltaTime, bool bBeamActive, bool bBubbleActive);
	void FireResonatorBeam(const FVector& TraceStart, const FVector& TraceDir);
	void UpdateHarmonicBubbleZone(bool bShouldBeActive);
	void UpdateSecondaryStasisTarget(float DeltaTime);
	void ClearBeamZone();
	void ClearSecondaryBeamZone();
	FLinearColor GetModeIndicatorColor(EPhaseResonatorMode Mode) const;

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Resonator")
	TObjectPtr<UStaticMeshComponent> WristEmitterMesh = nullptr;

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Resonator")
	TObjectPtr<UStaticMeshComponent> ModeDialRingMesh = nullptr;

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Resonator")
	TObjectPtr<UStaticMeshComponent> CapacitorCoreMesh = nullptr;

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Resonator")
	TObjectPtr<UStaticMeshComponent> ResonatorBeamMesh = nullptr;

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Resonator")
	TObjectPtr<UStaticMeshComponent> BeamImpactOrbMesh = nullptr;

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Resonator")
	TObjectPtr<UStaticMeshComponent> SecondaryBeamMesh = nullptr;

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Resonator")
	TObjectPtr<UStaticMeshComponent> SecondaryImpactOrbMesh = nullptr;

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Resonator")
	TObjectPtr<UStaticMeshComponent> HarmonicBubbleDomeMesh = nullptr;

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Resonator")
	TObjectPtr<UPointLightComponent> EmitterGlowLight = nullptr;

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Resonator")
	TObjectPtr<UPointLightComponent> BeamImpactLight = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> EmitterMaterial = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> BeamMaterial = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> BubbleShellMaterial = nullptr;

	UPROPERTY(EditAnywhere, Category = "KAIROSTASIS|Resonator")
	float BeamRangeCm = 2400.0f;

	EPhaseResonatorMode ActiveMode = EPhaseResonatorMode::StasisLock;
	FExoSuitUpgradeState CachedUpgrades;

	bool bPrimaryTriggerHeld = false;
	bool bHarmonicBubbleHeld = false;
	bool bIsOverheated = false;
	bool bHasBeamImpact = false;

	float CapacitorCharge = 100.0f;
	float ThermalLoad = 0.0f;
	float DialCurrentYawDeg = 0.0f;
	float RecoilOffsetCm = 0.0f;
	float BubbleVisualAlpha = 0.0f;
	float PulseClock = 0.0f;
	FVector LastBeamImpactPoint = FVector::ZeroVector;

	bool bHasCrosshairTarget = false;
	FString CrosshairTargetLabel;
	float CrosshairTargetTimeScale = 1.0f;
	float CrosshairTargetDecayPct = 0.0f;
	float CrosshairTargetBufferSec = 0.0f;

	int32 ActiveBeamZoneId = INDEX_NONE;
	int32 ActiveSecondaryBeamZoneId = INDEX_NONE;
	int32 ActiveHarmonicZoneId = INDEX_NONE;
	TWeakObjectPtr<AActor> LockedPrimaryTarget;
	TWeakObjectPtr<AActor> LockedSecondaryTarget;
	float SecondaryStasisRemaining = 0.0f;
};
