// Copyright KAIROSTASIS Studio. All Rights Reserved.

#include "Environment/CyclicalLoopVolume.h"
#include "Temporal/EntropyWorldSubsystem.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"

ACyclicalLoopVolume::ACyclicalLoopVolume()
{
	PrimaryActorTick.bCanEverTick = true;

	LoopBounds = CreateDefaultSubobject<UBoxComponent>(TEXT("LoopBounds"));
	RootComponent = LoopBounds;
	LoopBounds->SetBoxExtent(BoxExtentCm);
	LoopBounds->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ACyclicalLoopVolume::BeginPlay()
{
	Super::BeginPlay();

	if (LoopBounds)
	{
		LoopBounds->SetBoxExtent(BoxExtentCm);
	}

	if (UWorld* World = GetWorld())
	{
		if (UEntropyWorldSubsystem* EntropySys = World->GetSubsystem<UEntropyWorldSubsystem>())
		{
			RegisteredZoneId = EntropySys->RegisterBoxTemporalZone(GetActorLocation(), BoxExtentCm, 1.0f, 3, 60.0f);
		}
	}
}

void ACyclicalLoopVolume::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		if (UEntropyWorldSubsystem* EntropySys = World->GetSubsystem<UEntropyWorldSubsystem>())
		{
			EntropySys->RemoveTemporalZone(RegisteredZoneId);
			RegisteredZoneId = INDEX_NONE;
		}
	}
	Super::EndPlay(EndPlayReason);
}

void ACyclicalLoopVolume::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (DeltaTime <= 0.0f || CycleDurationSeconds <= 1.0f)
	{
		return;
	}

	ElapsedInCycle = FMath::Fmod(ElapsedInCycle + DeltaTime, CycleDurationSeconds);
	const bool bShouldRewind = (ElapsedInCycle >= (CycleDurationSeconds * 0.5f));

	if (bShouldRewind != bCurrentRewindHalf)
	{
		bCurrentRewindHalf = bShouldRewind;
		const float TargetScale = bCurrentRewindHalf ? -1.0f : 1.0f;

		if (UWorld* World = GetWorld())
		{
			if (UEntropyWorldSubsystem* EntropySys = World->GetSubsystem<UEntropyWorldSubsystem>())
			{
				EntropySys->UpdateBoxTemporalZone(RegisteredZoneId, GetActorLocation(), BoxExtentCm, TargetScale);
			}
		}

		OnCyclicalLoopPhaseChanged.Broadcast(bCurrentRewindHalf);
	}
}

void ACyclicalLoopVolume::ConfigureLoopVolume(const FVector& InBoxExtentCm, float InCycleDurationSeconds)
{
	BoxExtentCm = InBoxExtentCm.ComponentMax(FVector(50.0, 50.0, 50.0));
	CycleDurationSeconds = FMath::Max(2.0f, InCycleDurationSeconds);
	if (LoopBounds)
	{
		LoopBounds->SetBoxExtent(BoxExtentCm);
	}
	if (RegisteredZoneId != INDEX_NONE && GetWorld())
	{
		if (UEntropyWorldSubsystem* EntropySys = GetWorld()->GetSubsystem<UEntropyWorldSubsystem>())
		{
			const float CurrentScale = bCurrentRewindHalf ? -1.0f : 1.0f;
			EntropySys->UpdateBoxTemporalZone(RegisteredZoneId, GetActorLocation(), BoxExtentCm, CurrentScale);
		}
	}
}
