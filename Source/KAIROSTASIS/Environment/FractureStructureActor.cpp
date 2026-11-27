// Copyright KAIROSTASIS Studio. All Rights Reserved.

#include "Environment/FractureStructureActor.h"
#include "Audio/KairoAcousticSubsystem.h"
#include "Rendering/KairoMaterialFactory.h"
#include "Temporal/ChronoPhysicsComponent.h"
#include "Chaos/ChaosGameplayEventDispatcher.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Field/FieldSystemObjects.h"
#include "GeometryCollection/GeometryCollectionComponent.h"
#include "GeometryCollection/GeometryCollectionObject.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

AFractureStructureActor::AFractureStructureActor()
{
	PrimaryActorTick.bCanEverTick = false;

	StructureRoot = CreateDefaultSubobject<USceneComponent>(TEXT("StructureRoot"));
	RootComponent = StructureRoot;

	FallbackMeshComp = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FallbackMeshComp"));
	FallbackMeshComp->SetupAttachment(StructureRoot);
	FallbackMeshComp->SetMobility(EComponentMobility::Movable);
	FallbackMeshComp->SetCollisionProfileName(TEXT("BlockAllDynamic"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeFinder.Succeeded())
	{
		FallbackMeshComp->SetStaticMesh(CubeFinder.Object);
	}

	GeometryCollectionComp = CreateDefaultSubobject<UGeometryCollectionComponent>(TEXT("GeometryCollectionComp"));
	GeometryCollectionComp->SetupAttachment(StructureRoot);
	GeometryCollectionComp->SetVisibility(false);
	GeometryCollectionComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GeometryCollectionComp->SetNotifyBreaks(true);

	ChronoPhysicsComp = CreateDefaultSubobject<UChronoPhysicsComponent>(TEXT("ChronoPhysicsComp"));
}

void AFractureStructureActor::BeginPlay()
{
	Super::BeginPlay();

	if (RestCollectionAsset && GeometryCollectionComp)
	{
		GeometryCollectionComp->SetRestCollection(RestCollectionAsset);
		GeometryCollectionComp->SetVisibility(true);
		GeometryCollectionComp->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		GeometryCollectionComp->OnChaosBreakEvent.AddDynamic(this, &AFractureStructureActor::HandleChaosBreakEvent);

		if (FallbackMeshComp)
		{
			FallbackMeshComp->SetVisibility(false);
			FallbackMeshComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
		if (ChronoPhysicsComp)
		{
			ChronoPhysicsComp->SetTargetPrimitive(GeometryCollectionComp);
		}
	}
	else if (ChronoPhysicsComp && FallbackMeshComp)
	{
		ChronoPhysicsComp->SetTargetPrimitive(FallbackMeshComp);
	}

	if (ChronoPhysicsComp)
	{
		ChronoPhysicsComp->OnStructuralCollapse.AddUObject(this, &AFractureStructureActor::HandleStructuralCollapse);
	}
}

void AFractureStructureActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (GeometryCollectionComp)
	{
		GeometryCollectionComp->OnChaosBreakEvent.RemoveDynamic(this, &AFractureStructureActor::HandleChaosBreakEvent);
	}
	Super::EndPlay(EndPlayReason);
}

void AFractureStructureActor::ConfigureStructure(const FVector& InExtentScale, bool bStartSimulatingPhysics, float InDecayRateMultiplier, UGeometryCollection* InRestCollection)
{
	RestCollectionAsset = InRestCollection;
	ConfiguredExtentScale = InExtentScale;
	bStartedStaticBarrier = !bStartSimulatingPhysics;

	if (RestCollectionAsset && GeometryCollectionComp)
	{
		GeometryCollectionComp->SetRestCollection(RestCollectionAsset);
		GeometryCollectionComp->SetVisibility(true);
		GeometryCollectionComp->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		GeometryCollectionComp->SetRelativeScale3D(InExtentScale);
		if (FallbackMeshComp)
		{
			FallbackMeshComp->SetVisibility(false);
			FallbackMeshComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
		if (ChronoPhysicsComp)
		{
			ChronoPhysicsComp->SetTargetPrimitive(GeometryCollectionComp);
		}
	}
	else if (FallbackMeshComp)
	{
		FallbackMeshComp->SetMobility(EComponentMobility::Movable);
		FallbackMeshComp->SetRelativeScale3D(InExtentScale);
		FallbackMeshComp->SetSimulatePhysics(bStartSimulatingPhysics);
		if (ChronoPhysicsComp)
		{
			ChronoPhysicsComp->SetTargetPrimitive(FallbackMeshComp);
		}
	}

	if (ChronoPhysicsComp)
	{
		ChronoPhysicsComp->DecayRatePerSecondAtHyperTime = 0.0000333f * FMath::Max(0.1f, InDecayRateMultiplier);
		ChronoPhysicsComp->SeedInitialSnapshot();
	}
}

void AFractureStructureActor::HandleStructuralCollapse(AActor* CollapsedActor)
{
	(void)CollapsedActor;
	if (RestCollectionAsset && GeometryCollectionComp)
	{
		ApplyChaosCollapseStrainField();
		return;
	}

	if (!FallbackMeshComp)
	{
		return;
	}

	if (bStartedStaticBarrier && SpawnedDebrisChunks.Num() == 0)
	{
		if (UWorld* World = GetWorld())
		{
			if (UKairoAcousticSubsystem* AudioSys = World->GetSubsystem<UKairoAcousticSubsystem>())
			{
				AudioSys->TriggerVaultShatterBoom();
			}
		}

		// Shatter resting bulkhead/barrier into dynamic oxidized debris chunks so doorway clears cleanly
		UStaticMesh* CubeMesh = FallbackMeshComp->GetStaticMesh();
		UMaterialInterface* RustChunkMat = FKairoMaterialFactory::CreatePBRTemporalSurface(this, EKairoSurfaceKind::OxidizedRust, FLinearColor(0.85f, 0.48f, 0.35f));

		FallbackMeshComp->SetVisibility(false);
		FallbackMeshComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);

		for (int32 ChunkIdx = 0; ChunkIdx < 6; ++ChunkIdx)
		{
			const FName ChunkName(*FString::Printf(TEXT("DebrisChunk_%d"), ChunkIdx));
			UStaticMeshComponent* Chunk = NewObject<UStaticMeshComponent>(this, ChunkName);
			if (!Chunk)
			{
				continue;
			}
			Chunk->RegisterComponent();
			Chunk->AttachToComponent(StructureRoot, FAttachmentTransformRules::KeepRelativeTransform);
			if (CubeMesh)
			{
				Chunk->SetStaticMesh(CubeMesh);
			}
			if (RustChunkMat)
			{
				Chunk->SetMaterial(0, RustChunkMat);
			}

			const double OffsetY = (static_cast<double>(ChunkIdx % 3) - 1.0) * 110.0;
			const double OffsetZ = (static_cast<double>(ChunkIdx / 3) - 0.5) * 130.0;
			Chunk->SetRelativeLocation(FVector(0.0, OffsetY, OffsetZ));
			Chunk->SetRelativeScale3D(FVector(
				FMath::Max(0.35, ConfiguredExtentScale.X * 0.75),
				FMath::Max(0.55, ConfiguredExtentScale.Y * 0.28),
				FMath::Max(0.45, ConfiguredExtentScale.Z * 0.34)));
			Chunk->SetMobility(EComponentMobility::Movable);
			Chunk->SetCollisionProfileName(TEXT("BlockAllDynamic"));
			Chunk->SetSimulatePhysics(true);

			const FVector BurstImpulse(
				(ChunkIdx % 2 == 0 ? 520.0 : -460.0),
				OffsetY * 2.2,
				180.0 + static_cast<double>(ChunkIdx) * 35.0);
			Chunk->AddImpulse(BurstImpulse, NAME_None, true);
			Chunk->AddAngularImpulseInDegrees(FVector(120.0, 210.0, 95.0), NAME_None, true);
			SpawnedDebrisChunks.Add(Chunk);
		}
	}
	else
	{
		FallbackMeshComp->SetMobility(EComponentMobility::Movable);
		FallbackMeshComp->SetSimulatePhysics(true);
		FallbackMeshComp->AddImpulse(FVector(420.0, 180.0, -1800.0), NAME_None, true);
		FallbackMeshComp->AddAngularImpulseInDegrees(FVector(45.0, 110.0, 35.0), NAME_None, true);
	}
}

void AFractureStructureActor::HandleChaosBreakEvent(const FChaosBreakEvent& BreakEvent)
{
	(void)BreakEvent;
	if (ChronoPhysicsComp)
	{
		ChronoPhysicsComp->RecordSnapshot();
	}
}

void AFractureStructureActor::ApplyChaosCollapseStrainField()
{
	if (!GeometryCollectionComp)
	{
		return;
	}

	UFieldSystemMetaDataFilter* MetaData = NewObject<UFieldSystemMetaDataFilter>(this);
	MetaData->SetMetaDataFilterType(
		EFieldFilterType::Field_Filter_All,
		EFieldObjectType::Field_Object_All,
		EFieldPositionType::Field_Position_CenterOfMass);

	UUniformScalar* ExternalStrainField = NewObject<UUniformScalar>(this);
	ExternalStrainField->Magnitude = CollapseStrainMagnitude;

	GeometryCollectionComp->ApplyPhysicsField(
		true,
		EGeometryCollectionPhysicsTypeEnum::Chaos_ExternalClusterStrain,
		MetaData,
		ExternalStrainField);
}
