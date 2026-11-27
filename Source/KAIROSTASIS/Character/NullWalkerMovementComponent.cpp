// Copyright KAIROSTASIS Studio. All Rights Reserved.

#include "Character/NullWalkerMovementComponent.h"
#include "Temporal/ChronoPhysicsComponent.h"
#include "Engine/HitResult.h"
#include "GameFramework/Actor.h"

UNullWalkerMovementComponent::UNullWalkerMovementComponent()
{
	MaxWalkSpeed = NormalWalkSpeedCmPerSec;
	MaxAcceleration = 1600.0f;
	BrakingDecelerationWalking = 2400.0f;
	GroundFriction = 10.0f;
	JumpZVelocity = 460.0f;
	AirControl = 0.35f;
	MaxStepHeight = 48.0f;
	SetWalkableFloorAngle(52.0f);
}

float UNullWalkerMovementComponent::GetMaxSpeed() const
{
	if (MovementMode == MOVE_Walking || MovementMode == MOVE_NavWalking)
	{
		if (bSlowStrideRequested)
		{
			return SlowStrideSpeedCmPerSec;
		}
		if (bSprintRequested)
		{
			return SprintSpeedCmPerSec;
		}
		return NormalWalkSpeedCmPerSec;
	}
	return Super::GetMaxSpeed();
}

bool UNullWalkerMovementComponent::CanStepUp(const FHitResult& Hit) const
{
	if (Super::CanStepUp(Hit))
	{
		return true;
	}

	// Allow stepping/mantling onto stasis-locked debris and tilted structural girders
	if (const AActor* HitActor = Hit.GetActor())
	{
		if (const UChronoPhysicsComponent* ChronoComp = HitActor->FindComponentByClass<UChronoPhysicsComponent>())
		{
			if (ChronoComp->IsInStasisLock())
			{
				return true;
			}
		}
	}

	return false;
}

void UNullWalkerMovementComponent::SetSlowStrideActive(bool bEnable)
{
	bSlowStrideRequested = bEnable;
}

void UNullWalkerMovementComponent::SetSprintActive(bool bEnable)
{
	bSprintRequested = bEnable;
}
