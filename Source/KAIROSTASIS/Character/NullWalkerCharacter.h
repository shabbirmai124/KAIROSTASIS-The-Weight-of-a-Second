// Copyright KAIROSTASIS Studio. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Core/KairoTypes.h"
#include "NullWalkerCharacter.generated.h"

class UCameraComponent;
class USceneComponent;
class UPhaseResonatorComponent;
class UInputMappingContext;
class UInputAction;
class AAmberMomentActor;
struct FInputActionValue;

/**
 * First-person Null-Walker operator with physically grounded camera inertia,
 * momentum-aware Glass-Rain pacing, exo-suit integrity tracking, mission hooks,
 * and programmatic Enhanced Input.
 */
UCLASS()
class KAIROSTASIS_API ANullWalkerCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	explicit ANullWalkerCharacter(const FObjectInitializer& ObjectInitializer);

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void PawnClientRestart() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void Tick(float DeltaTime) override;
	virtual void Landed(const FHitResult& Hit) override;

	UPhaseResonatorComponent* GetPhaseResonator() const { return PhaseResonator; }

	/** Applies kinetic laceration damage when walking/sprinting too fast in frozen Glass-Rain. */
	void ApplyGlassRainKineticDamage(float DamageAmount, float ImpactSpeedCmPerSec);

	/** Applies corrosive exo-suit seal wear inside Flash-Rust wind pockets. */
	void ApplyFlashRustDamage(float DamageAmount);

	/** Restores exo-suit integrity inside safe Harmonic Bubbles. */
	void RepairSuitSeals(float Amount);

	/** Enables or suppresses pawn movement/look/resonator input during menus or debrief. */
	void SetGameplayInputSuppressed(bool bSuppressed);

	float GetSuitSealIntegrity() const { return SuitSealIntegrity; }
	float GetCurrentLocalTimeScale() const { return CachedLocalTimeScale; }
	float GetRewindSecondsManipulated() const { return RewindSecondsManipulated; }
	float GetPeakGlassRainSpeedCmPerSec() const { return PeakGlassRainSpeedCmPerSec; }
	bool IsInsideHarmonicBubble() const;
	bool IsInsideSafeHarmonicShelter() const;
	FKairoVisorTelemetry BuildVisorTelemetry() const;

private:
	void BuildGameplayInputActions();
	void RegisterGameplayInputMappingContext();
	void UpdateCameraInertia(float DeltaTime);
	void UpdateLocalTemporalState(float DeltaTime);
	void UpdateExtractionInteraction(float DeltaTime);
	void UpdateAcousticAndFootstepSignals(float DeltaTime);
	void HandleSuitUpgradesUpdated(const FExoSuitUpgradeState& Upgrades);

	void OnMoveInput(const FInputActionValue& Value);
	void OnLookInput(const FInputActionValue& Value);
	void OnJumpStarted(const FInputActionValue& Value);
	void OnJumpCompleted(const FInputActionValue& Value);
	void OnSprintStarted(const FInputActionValue& Value);
	void OnSprintCompleted(const FInputActionValue& Value);
	void OnSlowStrideStarted(const FInputActionValue& Value);
	void OnSlowStrideCompleted(const FInputActionValue& Value);
	void OnFireStarted(const FInputActionValue& Value);
	void OnFireCompleted(const FInputActionValue& Value);
	void OnBubbleStarted(const FInputActionValue& Value);
	void OnBubbleCompleted(const FInputActionValue& Value);
	void OnInteractStarted(const FInputActionValue& Value);
	void OnInteractCompleted(const FInputActionValue& Value);
	void OnSelectMode1(const FInputActionValue& Value);
	void OnSelectMode2(const FInputActionValue& Value);
	void OnSelectMode3(const FInputActionValue& Value);
	void OnSelectMode4(const FInputActionValue& Value);
	void OnCycleMode(const FInputActionValue& Value);
	void OnToggleControlsGuide(const FInputActionValue& Value);

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Camera")
	TObjectPtr<USceneComponent> CameraInertiaRoot = nullptr;

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Camera")
	TObjectPtr<UCameraComponent> FirstPersonCamera = nullptr;

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Equipment")
	TObjectPtr<UPhaseResonatorComponent> PhaseResonator = nullptr;

	UPROPERTY()
	TObjectPtr<UInputMappingContext> GameplayInputContext = nullptr;

	UPROPERTY()
	TObjectPtr<UInputAction> IA_Move = nullptr;
	UPROPERTY()
	TObjectPtr<UInputAction> IA_Look = nullptr;
	UPROPERTY()
	TObjectPtr<UInputAction> IA_Jump = nullptr;
	UPROPERTY()
	TObjectPtr<UInputAction> IA_Sprint = nullptr;
	UPROPERTY()
	TObjectPtr<UInputAction> IA_SlowStride = nullptr;
	UPROPERTY()
	TObjectPtr<UInputAction> IA_FireResonator = nullptr;
	UPROPERTY()
	TObjectPtr<UInputAction> IA_HarmonicBubble = nullptr;
	UPROPERTY()
	TObjectPtr<UInputAction> IA_Interact = nullptr;
	UPROPERTY()
	TObjectPtr<UInputAction> IA_Mode1 = nullptr;
	UPROPERTY()
	TObjectPtr<UInputAction> IA_Mode2 = nullptr;
	UPROPERTY()
	TObjectPtr<UInputAction> IA_Mode3 = nullptr;
	UPROPERTY()
	TObjectPtr<UInputAction> IA_Mode4 = nullptr;
	UPROPERTY()
	TObjectPtr<UInputAction> IA_CycleMode = nullptr;
	UPROPERTY()
	TObjectPtr<UInputAction> IA_ToggleControlsGuide = nullptr;

	float SuitSealIntegrity = 100.0f;
	float CachedLocalTimeScale = 1.0f;
	float HeadBobPhase = 0.0f;
	float LandingDipOffset = 0.0f;
	float FootstepDistanceAccum = 0.0f;
	float GlassRainWarningCooldown = 0.0f;
	float RewindSecondsManipulated = 0.0f;
	float PeakGlassRainSpeedCmPerSec = 0.0f;
	bool bInteractHeld = false;
	bool bTriggeredSealFailure = false;
	bool bWasOverheatedLastTick = false;
	bool bGameplayInputSuppressed = false;
	bool bControlsGuideVisible = true;
	FString ActiveStatusBanner;
	float StatusBannerTimer = 0.0f;
	FVector SmoothedLocalVelocity = FVector::ZeroVector;
	FDelegateHandle SuitUpgradesDelegateHandle;
};
