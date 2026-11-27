// Copyright KAIROSTASIS Studio. All Rights Reserved.

#include "Temporal/TemporalAnomalyVolume.h"
#include "Rendering/KairoMaterialFactory.h"
#include "Temporal/EntropyWorldSubsystem.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

ATemporalAnomalyVolume::ATemporalAnomalyVolume()
{
	PrimaryActorTick.bCanEverTick = true;

	BoundaryMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BoundaryMesh"));
	RootComponent = BoundaryMesh;
	BoundaryMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BoundaryMesh->SetCastShadow(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMeshFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereMeshFinder.Succeeded())
	{
		BoundaryMesh->SetStaticMesh(SphereMeshFinder.Object);
	}
}

void ATemporalAnomalyVolume::BeginPlay()
{
	Super::BeginPlay();
	RefreshVisualBoundary();
	RegisterZoneWithSubsystem();
}

void ATemporalAnomalyVolume::EndPlay(const EEndPlayReason::Type EndPlayReason)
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

void ATemporalAnomalyVolume::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!bPulseTimeScale || RegisteredZoneId == INDEX_NONE)
	{
		return;
	}

	PulsePhaseSeconds += DeltaTime;
	const float OscillatedScale = TimeScale * (0.75f + 0.25f * FMath::Sin(PulsePhaseSeconds * 1.5f));
	if (UWorld* World = GetWorld())
	{
		if (UEntropyWorldSubsystem* EntropySys = World->GetSubsystem<UEntropyWorldSubsystem>())
		{
			if (ZoneShape == ETemporalZoneShape::Box)
			{
				EntropySys->UpdateBoxTemporalZone(RegisteredZoneId, GetActorLocation(), BoxExtentCm, OscillatedScale);
			}
			else
			{
				EntropySys->UpdateTemporalZone(RegisteredZoneId, GetActorLocation(), RadiusCm, OscillatedScale);
			}
		}
	}
}

void ATemporalAnomalyVolume::ConfigureAnomaly(ETemporalAnomalyKind InKind, ETemporalZoneShape InShape, float InRadiusCm, const FVector& InBoxExtentCm, float InTimeScale, int32 InPriority)
{
	AnomalyKind = InKind;
	ZoneShape = InShape;
	RadiusCm = FMath::Max(10.0f, InRadiusCm);
	BoxExtentCm = InBoxExtentCm.ComponentMax(FVector(10.0, 10.0, 10.0));
	TimeScale = InTimeScale;
	ZonePriority = InPriority;

	if (HasActorBegunPlay())
	{
		RefreshVisualBoundary();
		RegisterZoneWithSubsystem();
	}
}

void ATemporalAnomalyVolume::RegisterZoneWithSubsystem()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	UEntropyWorldSubsystem* EntropySys = World->GetSubsystem<UEntropyWorldSubsystem>();
	if (!EntropySys)
	{
		return;
	}

	if (RegisteredZoneId != INDEX_NONE)
	{
		EntropySys->RemoveTemporalZone(RegisteredZoneId);
	}

	if (ZoneShape == ETemporalZoneShape::Sphere)
	{
		RegisteredZoneId = EntropySys->RegisterTemporalZone(GetActorLocation(), RadiusCm, TimeScale, ZonePriority, FalloffCm);
	}
	else
	{
		RegisteredZoneId = EntropySys->RegisterBoxTemporalZone(GetActorLocation(), BoxExtentCm, TimeScale, ZonePriority, FalloffCm);
	}
}

void ATemporalAnomalyVolume::RefreshVisualBoundary()
{
	if (!BoundaryMesh)
	{
		return;
	}

	// Engine BasicShapes Sphere/Cube have 100cm diameter (50cm radius)
	if (ZoneShape == ETemporalZoneShape::Sphere)
	{
		if (UStaticMesh* SphereMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere")))
		{
			BoundaryMesh->SetStaticMesh(SphereMesh);
		}
		const float UniformScale = RadiusCm / 50.0f;
		BoundaryMesh->SetWorldScale3D(FVector(UniformScale));
	}
	else
	{
		if (UStaticMesh* CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")))
		{
			BoundaryMesh->SetStaticMesh(CubeMesh);
		}
		BoundaryMesh->SetWorldScale3D(BoxExtentCm / 50.0);
	}

	FLinearColor ShellColor(0.20f, 0.88f, 1.0f, 1.0f);
	switch (AnomalyKind)
	{
	case ETemporalAnomalyKind::FlashRustWind:
		ShellColor = FLinearColor(1.0f, 0.34f, 0.08f, 1.0f);
		break;
	case ETemporalAnomalyKind::CyclicalLoop:
		ShellColor = FLinearColor(0.75f, 0.45f, 1.0f, 1.0f);
		break;
	case ETemporalAnomalyKind::RewindCurrent:
		ShellColor = FLinearColor(0.62f, 0.32f, 1.0f, 1.0f);
		break;
	case ETemporalAnomalyKind::HarmonicAnchor:
		ShellColor = FLinearColor(0.22f, 0.96f, 0.62f, 1.0f);
		break;
	default:
		break;
	}

	BoundaryMaterial = FKairoMaterialFactory::CreateTemporalFieldShellMaterial(this, ShellColor, 0.24f, 2.8f);
	if (BoundaryMaterial)
	{
		BoundaryMesh->SetMaterial(0, BoundaryMaterial);
	}
	BoundaryMesh->SetVisibility(true);
}
