// Copyright KAIROSTASIS Studio. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Core/KairoTypes.h"
#include "NullWalkerAnimInstance.generated.h"

/**
 * 100% Pure C++ AnimInstance driving Null-Walker stride mechanics, breathing sway,
 * Phase Resonator aim pitch/recoil, and procedural two-foot terrain IK offsets
 * without Animation Blueprints.
 */
UCLASS()
class KAIROSTASIS_API UNullWalkerAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;
	virtual void NativeThreadSafeUpdateAnimation(float DeltaSeconds) override;

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Animation")
	float GroundSpeed = 0.0f;

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Animation")
	bool bIsInAir = false;

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Animation")
	bool bIsSlowStriding = false;

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Animation")
	bool bIsResonatorFiring = false;

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Animation")
	float AimPitchDegrees = 0.0f;

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Animation")
	float StrideCyclePhase = 0.0f;

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Animation")
	float BreathingSwayOffset = 0.0f;

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Animation")
	float LeftFootIKOffset = 0.0f;

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Animation")
	float RightFootIKOffset = 0.0f;

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Animation")
	float PelvisIKOffset = 0.0f;

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Animation")
	EPhaseResonatorMode ActiveResonatorMode = EPhaseResonatorMode::StasisLock;

private:
	float TraceFootGroundOffset(const FVector& FootWorldLocation, const AActor* IgnoredActor) const;

	// Game-thread sampled IK targets consumed safely on worker thread
	float SampledGroundSpeed = 0.0f;
	bool bSampledInAir = false;
	bool bSampledSlowStride = false;
	bool bSampledFiring = false;
	float SampledAimPitch = 0.0f;
	float SampledLeftFootTarget = 0.0f;
	float SampledRightFootTarget = 0.0f;
	float BreathingClock = 0.0f;
	EPhaseResonatorMode SampledMode = EPhaseResonatorMode::StasisLock;
};
