// Copyright KAIROSTASIS Studio. All Rights Reserved.

#include "MassSim/MassGlassRainProcessor.h"
#include "MassSim/GlassRainFragments.h"
#include "MassSim/GlassRainSubsystem.h"
#include "Character/NullWalkerCharacter.h"
#include "Temporal/EntropyWorldSubsystem.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "MassExecutionContext.h"

UMassGlassRainProcessor::UMassGlassRainProcessor()
	: EntityQuery(*this)
{
	bAutoRegisterWithProcessingPhases = true;
	ProcessingPhase = EMassProcessingPhase::PrePhysics;
	ExecutionFlags = static_cast<int32>(EProcessorExecutionFlags::AllWorldModes);
	bRequiresGameThreadExecution = true;
}

void UMassGlassRainProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
	EntityQuery.Initialize(EntityManager);
	EntityQuery.AddRequirement<FGlassRainPositionFragment>(EMassFragmentAccess::ReadWrite);
	EntityQuery.AddRequirement<FGlassRainVelocityFragment>(EMassFragmentAccess::ReadOnly);
	EntityQuery.AddRequirement<FGlassRainTimeScaleFragment>(EMassFragmentAccess::ReadWrite);
}

void UMassGlassRainProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
	(void)EntityManager;
	UWorld* World = Context.GetWorld();
	if (!World)
	{
		return;
	}

	UGlassRainSubsystem* RainSys = World->GetSubsystem<UGlassRainSubsystem>();
	const UEntropyWorldSubsystem* EntropySys = World->GetSubsystem<UEntropyWorldSubsystem>();
	if (!RainSys || RainSys->GetActiveDropletCount() == 0)
	{
		return;
	}

	ANullWalkerCharacter* Walker = nullptr;
	for (TActorIterator<ANullWalkerCharacter> It(World); It; ++It)
	{
		if (IsValid(*It))
		{
			Walker = *It;
			break;
		}
	}

	const FVector PlayerPos = Walker ? Walker->GetActorLocation() : FVector(TNumericLimits<double>::Max());
	const FVector PlayerVel = Walker ? Walker->GetVelocity() : FVector::ZeroVector;
	const FVector FieldCenter = RainSys->GetFieldCenter();
	const FVector HalfExtent = RainSys->GetFieldHalfExtent();
	const float DeltaSeconds = Context.GetDeltaTimeSeconds();
	const double MinX = FieldCenter.X - HalfExtent.X;
	const double MaxX = FieldCenter.X + HalfExtent.X;
	const double MinY = FieldCenter.Y - HalfExtent.Y;
	const double MaxY = FieldCenter.Y + HalfExtent.Y;
	const double MinZ = FieldCenter.Z - HalfExtent.Z;
	const double MaxZ = FieldCenter.Z + HalfExtent.Z;
	constexpr double PlayerHitRadiusSq = 95.0 * 95.0;
	constexpr double ActiveSimRadiusSq = 3800.0 * 3800.0;
	const bool bApplyDistanceCull = (Walker != nullptr);

	TArray<FTransform>& TransformBuffer = RainSys->GetMutableInstanceTransformBuffer();
	float AccumulatedFrameDamage = 0.0f;
	float MaxImpactRelativeSpeed = 0.0f;
	bool bAnyTransformDirty = false;

	EntityQuery.ForEachEntityChunk(Context, [&](FMassExecutionContext& ChunkContext)
	{
		const TArrayView<FGlassRainPositionFragment> Positions = ChunkContext.GetMutableFragmentView<FGlassRainPositionFragment>();
		const TConstArrayView<FGlassRainVelocityFragment> Velocities = ChunkContext.GetFragmentView<FGlassRainVelocityFragment>();
		const TArrayView<FGlassRainTimeScaleFragment> TimeScales = ChunkContext.GetMutableFragmentView<FGlassRainTimeScaleFragment>();

		const int32 NumEntities = ChunkContext.GetNumEntities();
		for (int32 i = 0; i < NumEntities; ++i)
		{
			FGlassRainPositionFragment& Pos = Positions[i];
			if (bApplyDistanceCull && FVector::DistSquared(Pos.WorldPosition, PlayerPos) > ActiveSimRadiusSq)
			{
				continue;
			}

			const FGlassRainVelocityFragment& Vel = Velocities[i];
			FGlassRainTimeScaleFragment& TimeScaleFrag = TimeScales[i];

			const float PrevScale = TimeScaleFrag.LocalTimeScale;
			const bool bWasFrozenNeedle = TimeScaleFrag.bIsFrozenNeedle;
			const float LocalScale = EntropySys ? EntropySys->GetLocalTimeScaleAt(Pos.WorldPosition) : 1.0f;
			TimeScaleFrag.LocalTimeScale = LocalScale;
			TimeScaleFrag.bIsFrozenNeedle = (FMath::Abs(LocalScale) <= 0.15f);

			bool bDropletChanged = (bWasFrozenNeedle != TimeScaleFrag.bIsFrozenNeedle) || !FMath::IsNearlyEqual(PrevScale, LocalScale, 0.01f);

			if (!FMath::IsNearlyZero(LocalScale, 0.005f))
			{
				const float ClampedScale = FMath::Clamp(LocalScale, -10.0f, 10.0f);
				Pos.WorldPosition += Vel.BaseVelocity * static_cast<double>(ClampedScale * DeltaSeconds);

				if (Pos.WorldPosition.X < MinX) { Pos.WorldPosition.X = MaxX; }
				else if (Pos.WorldPosition.X > MaxX) { Pos.WorldPosition.X = MinX; }

				if (Pos.WorldPosition.Y < MinY) { Pos.WorldPosition.Y = MaxY; }
				else if (Pos.WorldPosition.Y > MaxY) { Pos.WorldPosition.Y = MinY; }

				if (Pos.WorldPosition.Z < MinZ) { Pos.WorldPosition.Z = MaxZ; }
				else if (Pos.WorldPosition.Z > MaxZ) { Pos.WorldPosition.Z = MinZ; }

				bDropletChanged = true;
			}

			if (bDropletChanged && TransformBuffer.IsValidIndex(Pos.InstanceIndex))
			{
				TransformBuffer[Pos.InstanceIndex].SetLocation(Pos.WorldPosition);
				const float LengthStretch = TimeScaleFrag.bIsFrozenNeedle ? 0.24f : FMath::Clamp(0.28f * FMath::Abs(LocalScale), 0.22f, 0.72f);
				const float Thickness = TimeScaleFrag.bIsFrozenNeedle ? 0.022f : 0.016f;
				TransformBuffer[Pos.InstanceIndex].SetScale3D(FVector(
					static_cast<double>(Thickness * Pos.DropletScale),
					static_cast<double>(Thickness * Pos.DropletScale),
					static_cast<double>(LengthStretch * Pos.DropletScale)));
				bAnyTransformDirty = true;
			}

			if (Walker && TimeScaleFrag.bIsFrozenNeedle)
			{
				if (FVector::DistSquared(Pos.WorldPosition, PlayerPos) <= PlayerHitRadiusSq)
				{
					const FVector DropletActualVel = Vel.BaseVelocity * static_cast<double>(LocalScale);
					const float RelativeSpeed = static_cast<float>((PlayerVel - DropletActualVel).Size());
					const float DropletDmg = UGlassRainSubsystem::EvaluateRelativeImpactDamage(
						RelativeSpeed,
						LocalScale,
						DeltaSeconds,
						UGlassRainSubsystem::DefaultGlassRainSafeSpeedCmPerSec);

					if (DropletDmg > 0.0f)
					{
						AccumulatedFrameDamage = FMath::Min(35.0f, AccumulatedFrameDamage + DropletDmg);
						MaxImpactRelativeSpeed = FMath::Max(MaxImpactRelativeSpeed, RelativeSpeed);
					}
				}
			}
		}
	});

	if (bAnyTransformDirty)
	{
		RainSys->CommitInstanceTransforms();
	}

	if (Walker && AccumulatedFrameDamage > 0.0f)
	{
		Walker->ApplyGlassRainKineticDamage(AccumulatedFrameDamage, MaxImpactRelativeSpeed);
	}
}
