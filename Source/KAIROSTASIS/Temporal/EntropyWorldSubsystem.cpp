// Copyright KAIROSTASIS Studio. All Rights Reserved.

#include "Temporal/EntropyWorldSubsystem.h"
#include "HAL/ScopeRWLock.h"

void UEntropyWorldSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
}

void UEntropyWorldSubsystem::Deinitialize()
{
	{
		FWriteScopeLock WriteLock(ZonesLock);
		ActiveZones.Empty();
	}
	Super::Deinitialize();
}

TStatId UEntropyWorldSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UEntropyWorldSubsystem, STATGROUP_Tickables);
}

void UEntropyWorldSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (DeltaTime <= 0.0f)
	{
		return;
	}

	TArray<FTemporalZone> ExpiredZones;
	{
		FWriteScopeLock WriteLock(ZonesLock);
		for (int32 Index = ActiveZones.Num() - 1; Index >= 0; --Index)
		{
			FTemporalZone& Zone = ActiveZones[Index];
			if (Zone.RemainingLifetime > 0.0f)
			{
				Zone.RemainingLifetime -= DeltaTime;
				if (Zone.RemainingLifetime <= 0.0f)
				{
					ExpiredZones.Add(Zone);
					ActiveZones.RemoveAtSwap(Index, 1, EAllowShrinking::No);
				}
			}
		}
	}

	for (const FTemporalZone& Expired : ExpiredZones)
	{
		OnTemporalFieldChanged.Broadcast(Expired.ZoneId, Expired.Center, 1.0f);
	}
}

int32 UEntropyWorldSubsystem::RegisterTemporalZone(const FVector& InCenter, float InRadius, float InTimeScale, int32 InPriority, float InFalloffDistance, float InLifetimeSeconds)
{
	FTemporalZone NewZone;
	NewZone.Shape = ETemporalZoneShape::Sphere;
	NewZone.Center = InCenter;
	NewZone.Radius = FMath::Max(1.0f, InRadius);
	NewZone.FalloffDistance = FMath::Max(0.0f, InFalloffDistance);
	NewZone.TimeScale = InTimeScale;
	NewZone.Priority = InPriority;
	NewZone.RemainingLifetime = InLifetimeSeconds;

	{
		FWriteScopeLock WriteLock(ZonesLock);
		NewZone.ZoneId = NextZoneId++;
		ActiveZones.Add(NewZone);
		ActiveZones.StableSort([](const FTemporalZone& A, const FTemporalZone& B)
		{
			if (A.Priority != B.Priority)
			{
				return A.Priority < B.Priority;
			}
			return A.ZoneId < B.ZoneId;
		});
	}

	OnTemporalFieldChanged.Broadcast(NewZone.ZoneId, NewZone.Center, NewZone.TimeScale);
	return NewZone.ZoneId;
}

int32 UEntropyWorldSubsystem::RegisterBoxTemporalZone(const FVector& InCenter, const FVector& InBoxExtent, float InTimeScale, int32 InPriority, float InFalloffDistance, float InLifetimeSeconds)
{
	FTemporalZone NewZone;
	NewZone.Shape = ETemporalZoneShape::Box;
	NewZone.Center = InCenter;
	NewZone.BoxExtent = InBoxExtent.ComponentMax(FVector(1.0, 1.0, 1.0));
	NewZone.FalloffDistance = FMath::Max(0.0f, InFalloffDistance);
	NewZone.TimeScale = InTimeScale;
	NewZone.Priority = InPriority;
	NewZone.RemainingLifetime = InLifetimeSeconds;

	{
		FWriteScopeLock WriteLock(ZonesLock);
		NewZone.ZoneId = NextZoneId++;
		ActiveZones.Add(NewZone);
		ActiveZones.StableSort([](const FTemporalZone& A, const FTemporalZone& B)
		{
			if (A.Priority != B.Priority)
			{
				return A.Priority < B.Priority;
			}
			return A.ZoneId < B.ZoneId;
		});
	}

	OnTemporalFieldChanged.Broadcast(NewZone.ZoneId, NewZone.Center, NewZone.TimeScale);
	return NewZone.ZoneId;
}

bool UEntropyWorldSubsystem::UpdateTemporalZone(int32 InZoneId, const FVector& InCenter, float InRadius, float InTimeScale)
{
	if (InZoneId == INDEX_NONE)
	{
		return false;
	}

	bool bUpdated = false;
	{
		FWriteScopeLock WriteLock(ZonesLock);
		for (FTemporalZone& Zone : ActiveZones)
		{
			if (Zone.ZoneId == InZoneId)
			{
				Zone.Center = InCenter;
				Zone.Radius = FMath::Max(1.0f, InRadius);
				Zone.TimeScale = InTimeScale;
				bUpdated = true;
				break;
			}
		}
	}

	if (bUpdated)
	{
		OnTemporalFieldChanged.Broadcast(InZoneId, InCenter, InTimeScale);
	}
	return bUpdated;
}

bool UEntropyWorldSubsystem::UpdateBoxTemporalZone(int32 InZoneId, const FVector& InCenter, const FVector& InBoxExtent, float InTimeScale)
{
	if (InZoneId == INDEX_NONE)
	{
		return false;
	}

	bool bUpdated = false;
	{
		FWriteScopeLock WriteLock(ZonesLock);
		for (FTemporalZone& Zone : ActiveZones)
		{
			if (Zone.ZoneId == InZoneId)
			{
				Zone.Shape = ETemporalZoneShape::Box;
				Zone.Center = InCenter;
				Zone.BoxExtent = InBoxExtent.ComponentMax(FVector(1.0, 1.0, 1.0));
				Zone.TimeScale = InTimeScale;
				bUpdated = true;
				break;
			}
		}
	}

	if (bUpdated)
	{
		OnTemporalFieldChanged.Broadcast(InZoneId, InCenter, InTimeScale);
	}
	return bUpdated;
}

void UEntropyWorldSubsystem::RemoveTemporalZone(int32 InZoneId)
{
	if (InZoneId == INDEX_NONE)
	{
		return;
	}

	FVector RemovedCenter = FVector::ZeroVector;
	bool bRemoved = false;
	{
		FWriteScopeLock WriteLock(ZonesLock);
		for (int32 Index = ActiveZones.Num() - 1; Index >= 0; --Index)
		{
			if (ActiveZones[Index].ZoneId == InZoneId)
			{
				RemovedCenter = ActiveZones[Index].Center;
				ActiveZones.RemoveAt(Index);
				bRemoved = true;
				break;
			}
		}
	}

	if (bRemoved)
	{
		OnTemporalFieldChanged.Broadcast(InZoneId, RemovedCenter, 1.0f);
	}
}

void UEntropyWorldSubsystem::ClearAllTemporalZones()
{
	FWriteScopeLock WriteLock(ZonesLock);
	ActiveZones.Reset();
}

float UEntropyWorldSubsystem::ComputeZoneWeight(const FTemporalZone& Zone, const FVector& WorldPos)
{
	float SignedOutsideDistance = 0.0f;

	if (Zone.Shape == ETemporalZoneShape::Sphere)
	{
		const float Distance = static_cast<float>(FVector::Dist(WorldPos, Zone.Center));
		SignedOutsideDistance = Distance - Zone.Radius;
	}
	else
	{
		const FVector Delta = (WorldPos - Zone.Center).GetAbs() - Zone.BoxExtent;
		const FVector ClampedOutside = Delta.ComponentMax(FVector::ZeroVector);
		const float OutsideDist = static_cast<float>(ClampedOutside.Size());
		const float InsideDist = static_cast<float>(FMath::Min(0.0, Delta.GetMax()));
		SignedOutsideDistance = OutsideDist + InsideDist;
	}

	if (SignedOutsideDistance <= -Zone.FalloffDistance)
	{
		return 1.0f;
	}

	if (SignedOutsideDistance > 0.0f)
	{
		return 0.0f;
	}

	if (Zone.FalloffDistance <= KINDA_SMALL_NUMBER)
	{
		return 1.0f;
	}

	const float Alpha = 1.0f - FMath::Clamp((SignedOutsideDistance + Zone.FalloffDistance) / Zone.FalloffDistance, 0.0f, 1.0f);
	return FMath::SmoothStep(0.0f, 1.0f, Alpha);
}

float UEntropyWorldSubsystem::GetLocalTimeScaleAt(const FVector& WorldPos) const
{
	FReadScopeLock ReadLock(ZonesLock);

	float AccumulatedScale = 1.0f;
	for (const FTemporalZone& Zone : ActiveZones)
	{
		const float Weight = ComputeZoneWeight(Zone, WorldPos);
		if (Weight > 0.0f)
		{
			AccumulatedScale = FMath::Lerp(AccumulatedScale, Zone.TimeScale, Weight);
		}
	}
	return AccumulatedScale;
}

FVector UEntropyWorldSubsystem::GetTemporalGradientAt(const FVector& WorldPos, float SampleStepCm) const
{
	const float Step = FMath::Max(1.0f, SampleStepCm);
	const float InvTwoStep = 1.0f / (2.0f * Step);

	const float Dx = (GetLocalTimeScaleAt(WorldPos + FVector(Step, 0.0, 0.0)) - GetLocalTimeScaleAt(WorldPos - FVector(Step, 0.0, 0.0))) * InvTwoStep;
	const float Dy = (GetLocalTimeScaleAt(WorldPos + FVector(0.0, Step, 0.0)) - GetLocalTimeScaleAt(WorldPos - FVector(0.0, Step, 0.0))) * InvTwoStep;
	const float Dz = (GetLocalTimeScaleAt(WorldPos + FVector(0.0, 0.0, Step)) - GetLocalTimeScaleAt(WorldPos - FVector(0.0, 0.0, Step))) * InvTwoStep;

	return FVector(Dx, Dy, Dz);
}

void UEntropyWorldSubsystem::TriggerDestabilizationWave(const FVector& InOrigin, float InRadiusCm, float InChaosTimeScale, float InDurationSeconds)
{
	RegisterTemporalZone(InOrigin, InRadiusCm, InChaosTimeScale, 15, InRadiusCm * 0.25f, InDurationSeconds);
	OnTemporalDestabilizationWave.Broadcast(InOrigin, InRadiusCm);
}

int32 UEntropyWorldSubsystem::GetActiveZoneCount() const
{
	FReadScopeLock ReadLock(ZonesLock);
	return ActiveZones.Num();
}
