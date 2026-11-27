// Copyright KAIROSTASIS Studio. All Rights Reserved.

#include "MassSim/GlassRainSubsystem.h"
#include "MassSim/GlassRainFragments.h"
#include "Rendering/KairoMaterialFactory.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "MassEntityManager.h"
#include "MassEntitySubsystem.h"
#include "MassEntityView.h"

void UGlassRainSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
}

void UGlassRainSubsystem::Deinitialize()
{
	ClearGlassRainField();
	Super::Deinitialize();
}

void UGlassRainSubsystem::EnsureVisualHost()
{
	if (IsValid(RainVisualHost) && IsValid(DropletISM))
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	RainVisualHost = World->SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity, Params);
	if (!RainVisualHost)
	{
		return;
	}

	DropletISM = NewObject<UInstancedStaticMeshComponent>(RainVisualHost, TEXT("GlassRainISM"));
	RainVisualHost->SetRootComponent(DropletISM);
	DropletISM->RegisterComponent();
	DropletISM->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	DropletISM->SetCastShadow(false);
	DropletISM->NumCustomDataFloats = 0;

	if (UStaticMesh* CylMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder")))
	{
		DropletISM->SetStaticMesh(CylMesh);
	}

	if (UMaterialInterface* FrostMat = FKairoMaterialFactory::CreateGlassRainMaterial(RainVisualHost))
	{
		DropletISM->SetMaterial(0, FrostMat);
	}
}

void UGlassRainSubsystem::SpawnGlassRainField(const FVector& InCenter, const FVector& InHalfExtent, int32 InDropletCount)
{
	ClearGlassRainField();

	UWorld* World = GetWorld();
	UMassEntitySubsystem* MassSys = World ? World->GetSubsystem<UMassEntitySubsystem>() : nullptr;
	if (!MassSys || InDropletCount <= 0)
	{
		return;
	}

	FieldCenter = InCenter;
	FieldHalfExtent = InHalfExtent.ComponentMax(FVector(100.0, 100.0, 100.0));

	EnsureVisualHost();

	FMassEntityManager& EntityManager = MassSys->GetMutableEntityManager();
	TArray<const UScriptStruct*> Fragments;
	Fragments.Add(FGlassRainPositionFragment::StaticStruct());
	Fragments.Add(FGlassRainVelocityFragment::StaticStruct());
	Fragments.Add(FGlassRainTimeScaleFragment::StaticStruct());

	FMassArchetypeCompositionDescriptor Composition;
	for (const UScriptStruct* Frag : Fragments)
	{
		Composition.Fragments.Add(*Frag);
	}

	FMassArchetypeCreationParams CreationParams;
	CreationParams.DebugName = FName(TEXT("KairoGlassRainArchetype"));
	const FMassArchetypeHandle Archetype = EntityManager.CreateArchetype(Composition, CreationParams);
	if (!Archetype.IsValid())
	{
		return;
	}

	const auto CreationContext = EntityManager.BatchCreateEntities(Archetype, InDropletCount, ActiveEntities);
	(void)CreationContext;
	CachedInstanceTransforms.SetNumUninitialized(InDropletCount);

	FRandomStream Rng(21840614);
	TArray<FTransform> InitialTransforms;
	InitialTransforms.SetNumUninitialized(InDropletCount);

	for (int32 Index = 0; Index < InDropletCount; ++Index)
	{
		const FMassEntityHandle EntityHandle = ActiveEntities[Index];
		const FVector RandOffset(
			Rng.FRandRange(-static_cast<float>(FieldHalfExtent.X), static_cast<float>(FieldHalfExtent.X)),
			Rng.FRandRange(-static_cast<float>(FieldHalfExtent.Y), static_cast<float>(FieldHalfExtent.Y)),
			Rng.FRandRange(-static_cast<float>(FieldHalfExtent.Z), static_cast<float>(FieldHalfExtent.Z)));
		const FVector SpawnPos = FieldCenter + RandOffset;
		const float DropletScale = Rng.FRandRange(0.75f, 1.35f);

		FMassEntityView EntityView(EntityManager, EntityHandle);
		if (FGlassRainPositionFragment* PosFrag = EntityView.GetFragmentDataPtr<FGlassRainPositionFragment>())
		{
			PosFrag->WorldPosition = SpawnPos;
			PosFrag->DropletScale = DropletScale;
			PosFrag->InstanceIndex = Index;
		}

		if (FGlassRainVelocityFragment* VelFrag = EntityView.GetFragmentDataPtr<FGlassRainVelocityFragment>())
		{
			VelFrag->BaseVelocity = FVector(Rng.FRandRange(-18.0f, 18.0f), Rng.FRandRange(-18.0f, 18.0f), Rng.FRandRange(-1500.0f, -1100.0f));
		}

		if (FGlassRainTimeScaleFragment* TimeFrag = EntityView.GetFragmentDataPtr<FGlassRainTimeScaleFragment>())
		{
			TimeFrag->LocalTimeScale = 0.0f;
			TimeFrag->bIsFrozenNeedle = true;
		}

		const FTransform InstanceXform(
			FRotator::ZeroRotator,
			SpawnPos,
			FVector(0.018 * static_cast<double>(DropletScale), 0.018 * static_cast<double>(DropletScale), 0.28 * static_cast<double>(DropletScale)));
		InitialTransforms[Index] = InstanceXform;
		CachedInstanceTransforms[Index] = InstanceXform;
	}

	if (DropletISM)
	{
		DropletISM->AddInstances(InitialTransforms, false, true);
	}
}

void UGlassRainSubsystem::ClearGlassRainField()
{
	if (UWorld* World = GetWorld())
	{
		if (UMassEntitySubsystem* MassSys = World->GetSubsystem<UMassEntitySubsystem>())
		{
			if (ActiveEntities.Num() > 0)
			{
				MassSys->GetMutableEntityManager().BatchDestroyEntities(ActiveEntities);
			}
		}
	}

	ActiveEntities.Reset();
	CachedInstanceTransforms.Reset();

	if (IsValid(DropletISM))
	{
		DropletISM->ClearInstances();
	}
}

void UGlassRainSubsystem::CommitInstanceTransforms()
{
	if (IsValid(DropletISM) && CachedInstanceTransforms.Num() > 0 && DropletISM->GetInstanceCount() == CachedInstanceTransforms.Num())
	{
		DropletISM->BatchUpdateInstancesTransforms(0, CachedInstanceTransforms, true, true, true);
	}
}

float UGlassRainSubsystem::EvaluateRelativeImpactDamage(float RelativeSpeedCmPerSec, float DropletTimeScale, float DeltaSeconds, float SafeThresholdCmPerSec)
{
	// Suspended frozen droplets (near 0.0x) behave like rigid stationary razor needles
	if (FMath::Abs(DropletTimeScale) > 0.15f || DeltaSeconds <= 0.0f)
	{
		return 0.0f;
	}

	if (RelativeSpeedCmPerSec <= SafeThresholdCmPerSec)
	{
		return 0.0f;
	}

	const float ExcessSpeed = RelativeSpeedCmPerSec - SafeThresholdCmPerSec;
	return FMath::Clamp(ExcessSpeed * 0.09f * DeltaSeconds, 0.0f, 35.0f);
}
