// Copyright KAIROSTASIS Studio. All Rights Reserved.

#include "Environment/ExtractionBeaconActor.h"
#include "Character/NullWalkerCharacter.h"
#include "Core/KairoGameMode.h"
#include "Rendering/KairoMaterialFactory.h"
#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

AExtractionBeaconActor::AExtractionBeaconActor()
{
	PrimaryActorTick.bCanEverTick = true;

	ExtractionZone = CreateDefaultSubobject<USphereComponent>(TEXT("ExtractionZone"));
	RootComponent = ExtractionZone;
	ExtractionZone->InitSphereRadius(ExtractionRadiusCm);
	ExtractionZone->SetCollisionProfileName(TEXT("OverlapAllDynamic"));

	PadMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PadMesh"));
	PadMesh->SetupAttachment(RootComponent);
	PadMesh->SetRelativeScale3D(FVector(4.0, 4.0, 0.2));

	VerticalBeamMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("VerticalBeamMesh"));
	VerticalBeamMesh->SetupAttachment(RootComponent);
	VerticalBeamMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	VerticalBeamMesh->SetCastShadow(false);
	VerticalBeamMesh->SetRelativeLocation(FVector(0.0, 0.0, 900.0));
	VerticalBeamMesh->SetRelativeScale3D(FVector(0.55, 0.55, 18.0));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylFinder.Succeeded())
	{
		PadMesh->SetStaticMesh(CylFinder.Object);
		VerticalBeamMesh->SetStaticMesh(CylFinder.Object);
	}

	BeaconLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("BeaconLight"));
	BeaconLight->SetupAttachment(RootComponent);
	BeaconLight->SetRelativeLocation(FVector(0.0, 0.0, 180.0));
	BeaconLight->SetLightColor(FLinearColor(0.25f, 0.95f, 1.0f));
	BeaconLight->SetIntensity(12000.0f);
	BeaconLight->SetAttenuationRadius(1800.0f);
}

void AExtractionBeaconActor::BeginPlay()
{
	Super::BeginPlay();

	if (PadMesh)
	{
		if (UMaterialInstanceDynamic* PadMat = FKairoMaterialFactory::CreatePBRTemporalSurface(this, EKairoSurfaceKind::BrushedTitanium, FLinearColor(0.55f, 0.80f, 0.95f)))
		{
			PadMesh->SetMaterial(0, PadMat);
		}
	}
	if (VerticalBeamMesh)
	{
		if (UMaterialInstanceDynamic* BeamMat = FKairoMaterialFactory::CreateEmissiveAccentMaterial(this, FLinearColor(0.18f, 0.92f, 1.0f)))
		{
			VerticalBeamMesh->SetMaterial(0, BeamMat);
		}
	}
}

void AExtractionBeaconActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	BeaconPulsePhase += DeltaTime;
	UWorld* World = GetWorld();
	AKairoGameMode* GM = World ? World->GetAuthGameMode<AKairoGameMode>() : nullptr;
	if (!GM)
	{
		return;
	}

	const bool bEscapeActive = (GM->GetMissionState() == EMissionState::ExtractionEscape);
	if (BeaconLight)
	{
		const float Pulse = 0.75f + 0.25f * FMath::Sin(BeaconPulsePhase * (bEscapeActive ? 6.0f : 2.0f));
		BeaconLight->SetIntensity((bEscapeActive ? 28000.0f : 8000.0f) * Pulse);
		BeaconLight->SetLightColor(bEscapeActive ? FLinearColor(0.2f, 1.0f, 0.65f) : FLinearColor(0.25f, 0.85f, 1.0f));
	}

	if (!bEscapeActive)
	{
		return;
	}

	const double MaxDistSq = FMath::Square(static_cast<double>(ExtractionRadiusCm));
	for (TActorIterator<ANullWalkerCharacter> It(World); It; ++It)
	{
		const ANullWalkerCharacter* Walker = *It;
		if (IsValid(Walker) && FVector::DistSquared(GetActorLocation(), Walker->GetActorLocation()) <= MaxDistSq)
		{
			GM->CompleteMission(true, TEXT("AMBER MOMENT SECURED — ORBITAL TETHER EXTRACTION COMPLETE"));
			break;
		}
	}
}
