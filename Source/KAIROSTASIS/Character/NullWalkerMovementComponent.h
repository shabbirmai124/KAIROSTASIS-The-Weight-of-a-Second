// Copyright KAIROSTASIS Studio. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "NullWalkerMovementComponent.generated.h"

/**
 * Physics-grounded first-person movement supporting momentum-controlled slow-striding
 * inside Glass-Rain fields, sprint acceleration, and traversal over stasis-locked debris.
 */
UCLASS()
class KAIROSTASIS_API UNullWalkerMovementComponent : public UCharacterMovementComponent
{
	GENERATED_BODY()

public:
	UNullWalkerMovementComponent();

	virtual float GetMaxSpeed() const override;
	virtual bool CanStepUp(const FHitResult& Hit) const override;

	void SetSlowStrideActive(bool bEnable);
	void SetSprintActive(bool bEnable);

	bool IsSlowStriding() const { return bSlowStrideRequested; }
	bool IsSprinting() const { return bSprintRequested && !bSlowStrideRequested; }

	float GetSafeGlassRainThresholdSpeed() const { return GlassRainSafeThresholdCmPerSec; }

protected:
	UPROPERTY(EditDefaultsOnly, Category = "KAIROSTASIS|Movement")
	float NormalWalkSpeedCmPerSec = 360.0f;

	UPROPERTY(EditDefaultsOnly, Category = "KAIROSTASIS|Movement")
	float SlowStrideSpeedCmPerSec = 155.0f; // Safely under 280 cm/s Glass-Rain threshold

	UPROPERTY(EditDefaultsOnly, Category = "KAIROSTASIS|Movement")
	float SprintSpeedCmPerSec = 620.0f;

	UPROPERTY(EditDefaultsOnly, Category = "KAIROSTASIS|Movement")
	float GlassRainSafeThresholdCmPerSec = 280.0f;

private:
	bool bSlowStrideRequested = false;
	bool bSprintRequested = false;
};
