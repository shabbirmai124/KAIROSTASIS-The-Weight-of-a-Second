// Copyright KAIROSTASIS Studio. All Rights Reserved.

#include "Character/NullWalkerAnimInstance.h"
#include "Character/NullWalkerCharacter.h"
#include "Character/NullWalkerMovementComponent.h"
#include "Character/PhaseResonatorComponent.h"
#include "CollisionQueryParams.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"

void UNullWalkerAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	const ANullWalkerCharacter* Walker = Cast<ANullWalkerCharacter>(TryGetPawnOwner());
	if (!Walker)
	{
		return;
	}

	SampledGroundSpeed = static_cast<float>(Walker->GetVelocity().Size2D());

	if (const UNullWalkerMovementComponent* MoveComp = Cast<UNullWalkerMovementComponent>(Walker->GetCharacterMovement()))
	{
		bSampledInAir = MoveComp->IsFalling();
		bSampledSlowStride = MoveComp->IsSlowStriding();
	}

	if (const UPhaseResonatorComponent* Resonator = Walker->GetPhaseResonator())
	{
		bSampledFiring = Resonator->IsPrimaryFiring();
		SampledMode = Resonator->GetActiveMode();
	}

	const FRotator ControlRot = Walker->GetBaseAimRotation();
	SampledAimPitch = static_cast<float>(FRotator::NormalizeAxis(ControlRot.Pitch));

	// Game-thread foot IK surface traces onto tilted or rewinding debris
	const FVector ActorLoc = Walker->GetActorLocation();
	const FVector RightVec = Walker->GetActorRightVector();
	SampledLeftFootTarget = TraceFootGroundOffset(ActorLoc - RightVec * 16.0, Walker);
	SampledRightFootTarget = TraceFootGroundOffset(ActorLoc + RightVec * 16.0, Walker);
}

void UNullWalkerAnimInstance::NativeThreadSafeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeThreadSafeUpdateAnimation(DeltaSeconds);

	GroundSpeed = SampledGroundSpeed;
	bIsInAir = bSampledInAir;
	bIsSlowStriding = bSampledSlowStride;
	bIsResonatorFiring = bSampledFiring;
	AimPitchDegrees = SampledAimPitch;
	ActiveResonatorMode = SampledMode;

	if (DeltaSeconds <= 0.0f)
	{
		return;
	}

	BreathingClock += DeltaSeconds;
	const float BreathingFreq = (GroundSpeed > 400.0f) ? 2.8f : 1.4f;
	BreathingSwayOffset = FMath::Sin(BreathingClock * BreathingFreq) * (bIsSlowStriding ? 0.4f : 1.0f);

	if (GroundSpeed > 10.0f && !bIsInAir)
	{
		StrideCyclePhase = FMath::Fmod(StrideCyclePhase + (DeltaSeconds * (GroundSpeed / 120.0f)), 1.0f);
	}

	LeftFootIKOffset = FMath::FInterpTo(LeftFootIKOffset, SampledLeftFootTarget, DeltaSeconds, 14.0f);
	RightFootIKOffset = FMath::FInterpTo(RightFootIKOffset, SampledRightFootTarget, DeltaSeconds, 14.0f);
	PelvisIKOffset = FMath::Min(LeftFootIKOffset, RightFootIKOffset);
}

float UNullWalkerAnimInstance::TraceFootGroundOffset(const FVector& FootWorldLocation, const AActor* IgnoredActor) const
{
	const UWorld* World = GetWorld();
	if (!World || !IgnoredActor)
	{
		return 0.0f;
	}

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(NullWalkerFootIK), false, IgnoredActor);
	FHitResult Hit;
	const FVector Start = FootWorldLocation + FVector(0.0, 0.0, 45.0);
	const FVector End = FootWorldLocation - FVector(0.0, 0.0, 125.0);

	if (World->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, QueryParams))
	{
		const double DeltaZ = Hit.ImpactPoint.Z - (FootWorldLocation.Z - 88.0);
		return static_cast<float>(FMath::Clamp(DeltaZ, -35.0, 35.0));
	}
	return 0.0f;
}
