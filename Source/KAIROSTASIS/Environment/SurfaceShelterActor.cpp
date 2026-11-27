// Copyright KAIROSTASIS Studio. All Rights Reserved.

#include "Environment/SurfaceShelterActor.h"
#include "Audio/KairoAcousticSubsystem.h"
#include "Rendering/KairoMaterialFactory.h"
#include "Rendering/KairoProceduralMeshLib.h"
#include "Temporal/EntropyWorldSubsystem.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

ASurfaceShelterActor::ASurfaceShelterActor()
{
	PrimaryActorTick.bCanEverTick = true;

	ShelterCollarMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("ShelterCollarMesh"));
	RootComponent = ShelterCollarMesh;

	ContainmentDomeMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ContainmentDomeMesh"));
	ContainmentDomeMesh->SetupAttachment(RootComponent);
	ContainmentDomeMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ContainmentDomeMesh->SetCastShadow(false);

	BeaconCoreMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BeaconCoreMesh"));
	BeaconCoreMesh->SetupAttachment(RootComponent);
	BeaconCoreMesh->SetRelativeLocation(FVector(0.0, 0.0, 95.0));
	BeaconCoreMesh->SetRelativeScale3D(FVector(0.35, 0.35, 1.8));
	BeaconCoreMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereFinder.Succeeded())
	{
		ContainmentDomeMesh->SetStaticMesh(SphereFinder.Object);
	}
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylFinder.Succeeded())
	{
		BeaconCoreMesh->SetStaticMesh(CylFinder.Object);
	}

	ShelterLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("ShelterLight"));
	ShelterLight->SetupAttachment(RootComponent);
	ShelterLight->SetRelativeLocation(FVector(0.0, 0.0, 180.0));
	ShelterLight->SetLightColor(FLinearColor(0.24f, 0.96f, 0.58f));
	ShelterLight->SetIntensity(9500.0f);
	ShelterLight->SetAttenuationRadius(1200.0f);
}

void ASurfaceShelterActor::BeginPlay()
{
	Super::BeginPlay();

	if (ShelterCollarMesh)
	{
		UMaterialInstanceDynamic* CollarMat = FKairoMaterialFactory::CreatePBRTemporalSurface(this, EKairoSurfaceKind::BrushedTitanium, FLinearColor(0.68f, 0.80f, 0.78f), FVector2D(1.0, 1.0));
		FKairoProceduralMeshLib::BuildOctagonalCollarMesh(ShelterCollarMesh, 120.0f, 175.0f, 26.0f, 150.0f, true, CollarMat);
	}

	if (ContainmentDomeMesh)
	{
		ContainmentDomeMesh->SetWorldScale3D(FVector(ShelterRadiusCm / 50.0f));
		DomeShellMaterial = FKairoMaterialFactory::CreateTemporalFieldShellMaterial(this, FLinearColor(0.22f, 0.96f, 0.62f, 1.0f), 0.36f, 2.2f);
		if (DomeShellMaterial)
		{
			ContainmentDomeMesh->SetMaterial(0, DomeShellMaterial);
		}
	}

	if (BeaconCoreMesh)
	{
		BeaconMaterial = FKairoMaterialFactory::CreateEmissiveAccentMaterial(this, FLinearColor(0.24f, 0.96f, 0.58f));
		if (BeaconMaterial)
		{
			BeaconCoreMesh->SetMaterial(0, BeaconMaterial);
		}
	}

	if (UWorld* World = GetWorld())
	{
		if (UEntropyWorldSubsystem* EntropySys = World->GetSubsystem<UEntropyWorldSubsystem>())
		{
			RegisteredZoneId = EntropySys->RegisterTemporalZone(GetActorLocation(), ShelterRadiusCm, 1.0f, 10, 60.0f);
			DestabilizationHandle = EntropySys->OnTemporalDestabilizationWave.AddUObject(this, &ASurfaceShelterActor::HandleDestabilizationWave);
		}
	}
}

void ASurfaceShelterActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		if (UEntropyWorldSubsystem* EntropySys = World->GetSubsystem<UEntropyWorldSubsystem>())
		{
			EntropySys->RemoveTemporalZone(RegisteredZoneId);
			EntropySys->OnTemporalDestabilizationWave.Remove(DestabilizationHandle);
			RegisteredZoneId = INDEX_NONE;
		}
	}
	Super::EndPlay(EndPlayReason);
}

void ASurfaceShelterActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	PulseClock += DeltaTime;

	if (ShelterLight)
	{
		if (bShelterIntact)
		{
			ShelterLight->SetIntensity(8500.0f + 1800.0f * FMath::Sin(PulseClock * 2.0f));
		}
		else
		{
			ShelterLight->SetIntensity(5000.0f + 7500.0f * FMath::Abs(FMath::Sin(PulseClock * 9.0f)));
		}
	}
}

void ASurfaceShelterActor::ConfigureShelter(const FString& InShelterLabel, float InShelterRadiusCm)
{
	ShelterLabel = InShelterLabel;
	ShelterRadiusCm = FMath::Max(160.0f, InShelterRadiusCm);
	if (ContainmentDomeMesh)
	{
		ContainmentDomeMesh->SetWorldScale3D(FVector(ShelterRadiusCm / 50.0f));
	}
	if (RegisteredZoneId != INDEX_NONE && GetWorld())
	{
		if (UEntropyWorldSubsystem* EntropySys = GetWorld()->GetSubsystem<UEntropyWorldSubsystem>())
		{
			EntropySys->UpdateTemporalZone(RegisteredZoneId, GetActorLocation(), ShelterRadiusCm, bShelterIntact ? 1.0f : 5000.0f);
		}
	}
}

void ASurfaceShelterActor::HandleDestabilizationWave(FVector WaveOrigin, float WaveRadiusCm)
{
	if (!bShelterIntact)
	{
		return;
	}

	const double ReachDist = static_cast<double>(WaveRadiusCm + ShelterRadiusCm);
	if (FVector::DistSquared(GetActorLocation(), WaveOrigin) <= ReachDist * ReachDist)
	{
		ForceCollapseShelter();
	}
}

void ASurfaceShelterActor::ForceCollapseShelter()
{
	if (!bShelterIntact)
	{
		return;
	}

	bShelterIntact = false;

	if (UWorld* World = GetWorld())
	{
		if (UEntropyWorldSubsystem* EntropySys = World->GetSubsystem<UEntropyWorldSubsystem>())
		{
			EntropySys->UpdateTemporalZone(RegisteredZoneId, GetActorLocation(), ShelterRadiusCm, 5000.0f);
		}
		if (UKairoAcousticSubsystem* AudioSys = World->GetSubsystem<UKairoAcousticSubsystem>())
		{
			AudioSys->TriggerShelterCollapseAlarm();
		}
	}

	const FLinearColor CollapseRed(1.0f, 0.22f, 0.08f, 1.0f);
	if (ShelterLight)
	{
		ShelterLight->SetLightColor(CollapseRed);
	}
	if (BeaconMaterial)
	{
		BeaconMaterial->SetVectorParameterValue(FName(TEXT("TintColor")), CollapseRed);
		BeaconMaterial->SetVectorParameterValue(FName(TEXT("Color")), CollapseRed);
	}
	if (DomeShellMaterial)
	{
		DomeShellMaterial->SetVectorParameterValue(FName(TEXT("FieldColor")), CollapseRed);
		DomeShellMaterial->SetVectorParameterValue(FName(TEXT("Color")), CollapseRed);
		DomeShellMaterial->SetScalarParameterValue(FName(TEXT("OpacityScale")), 0.65f);
	}

	OnSurfaceShelterCollapsed.Broadcast(ShelterLabel);
}
