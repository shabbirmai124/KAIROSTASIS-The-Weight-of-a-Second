// Copyright KAIROSTASIS Studio. All Rights Reserved.

#include "Temporal/AmberMomentActor.h"
#include "Audio/KairoAcousticSubsystem.h"
#include "Core/KairoDataAssets.h"
#include "Core/KairoGameInstance.h"
#include "Rendering/KairoMaterialFactory.h"
#include "Temporal/EntropyWorldSubsystem.h"
#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

AAmberMomentActor::AAmberMomentActor()
{
	PrimaryActorTick.bCanEverTick = true;

	InteractSphere = CreateDefaultSubobject<USphereComponent>(TEXT("InteractSphere"));
	RootComponent = InteractSphere;
	InteractSphere->InitSphereRadius(InteractRadiusCm);
	InteractSphere->SetCollisionProfileName(TEXT("OverlapAllDynamic"));

	AmberShellMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("AmberShellMesh"));
	AmberShellMesh->SetupAttachment(RootComponent);
	AmberShellMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	AmberShellMesh->SetRelativeScale3D(FVector(1.55, 1.55, 2.05));

	FrozenFigureCoreMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FrozenFigureCoreMesh"));
	FrozenFigureCoreMesh->SetupAttachment(RootComponent);
	FrozenFigureCoreMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	FrozenFigureCoreMesh->SetRelativeLocation(FVector(0.0, 0.0, -10.0));
	FrozenFigureCoreMesh->SetRelativeScale3D(FVector(0.32, 0.32, 0.95));

	FrozenDropOrbMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FrozenDropOrbMesh"));
	FrozenDropOrbMesh->SetupAttachment(RootComponent);
	FrozenDropOrbMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	FrozenDropOrbMesh->SetRelativeLocation(FVector(36.0, -24.0, 32.0));
	FrozenDropOrbMesh->SetRelativeScale3D(FVector(0.18, 0.18, 0.28));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereFinder.Succeeded())
	{
		AmberShellMesh->SetStaticMesh(SphereFinder.Object);
		FrozenDropOrbMesh->SetStaticMesh(SphereFinder.Object);
	}

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylFinder.Succeeded())
	{
		FrozenFigureCoreMesh->SetStaticMesh(CylFinder.Object);
	}

	AmberGlowLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("AmberGlowLight"));
	AmberGlowLight->SetupAttachment(RootComponent);
	AmberGlowLight->SetLightColor(FLinearColor(1.0f, 0.62f, 0.12f));
	AmberGlowLight->SetIntensity(8500.0f);
	AmberGlowLight->SetAttenuationRadius(1400.0f);

	MomentRecord.MomentId = FName(TEXT("Amber_Megalopolis_RainChild"));
	MomentRecord.Title = FText::FromString(TEXT("Solstice Rain — Sector 09"));
	MomentRecord.HistoricalLog = FText::FromString(TEXT("2184.06.14: Unsimulated rain suspended mid-air above a flooded transit plaza."));
	MomentRecord.DestabilizationIntensity = 1.0f;
}

void AAmberMomentActor::BeginPlay()
{
	Super::BeginPlay();

	if (MomentDataAsset)
	{
		MomentRecord.MomentId = MomentDataAsset->MomentId;
		MomentRecord.Title = MomentDataAsset->MomentTitle;
		MomentRecord.HistoricalLog = MomentDataAsset->OrbitalArchiveSummary;
		RequiredExtractionSeconds = MomentDataAsset->ExtractionDurationSeconds;
		DestabilizationRadiusCm = MomentDataAsset->DestabilizationRadiusCm;
		EscapeSequenceDurationSeconds = MomentDataAsset->CollapseEscapeDurationSeconds;
	}

	MomentRecord.ExtractionLocation = GetActorLocation();

	if (AmberShellMesh)
	{
		if (UMaterialInstanceDynamic* AmberMat = FKairoMaterialFactory::CreateTemporalFieldShellMaterial(this, FLinearColor(1.0f, 0.62f, 0.10f, 1.0f), 0.58f, 1.8f))
		{
			AmberShellMesh->SetMaterial(0, AmberMat);
		}
	}
	if (FrozenFigureCoreMesh)
	{
		if (UMaterialInstanceDynamic* CoreMat = FKairoMaterialFactory::CreateEmissiveAccentMaterial(this, FLinearColor(1.0f, 0.78f, 0.25f)))
		{
			FrozenFigureCoreMesh->SetMaterial(0, CoreMat);
		}
	}
	if (FrozenDropOrbMesh)
	{
		if (UMaterialInstanceDynamic* DropMat = FKairoMaterialFactory::CreateEmissiveAccentMaterial(this, FLinearColor(0.45f, 0.92f, 1.0f)))
		{
			FrozenDropOrbMesh->SetMaterial(0, DropMat);
		}
	}
}

void AAmberMomentActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bIsExtracted)
	{
		return;
	}

	HoverPhase += DeltaTime;
	if (AmberShellMesh)
	{
		const float HoverOffset = 14.0f * FMath::Sin(HoverPhase * 1.8f);
		AmberShellMesh->SetRelativeLocation(FVector(0.0, 0.0, static_cast<double>(HoverOffset)));
		AmberShellMesh->AddRelativeRotation(FRotator(0.0f, DeltaTime * 28.0f, 0.0f));
	}
}

void AAmberMomentActor::ConfigureAmberMoment(const FAmberMomentRecord& InRecord, float InRequiredDurationSeconds, float InDestabilizationRadiusCm, float InEscapeDurationSeconds)
{
	MomentRecord = InRecord;
	MomentRecord.ExtractionLocation = GetActorLocation();
	RequiredExtractionSeconds = FMath::Max(0.25f, InRequiredDurationSeconds);
	DestabilizationRadiusCm = FMath::Max(200.0f, InDestabilizationRadiusCm);
	EscapeSequenceDurationSeconds = FMath::Max(5.0f, InEscapeDurationSeconds);
}

bool AAmberMomentActor::AdvanceExtraction(float DeltaTime)
{
	if (bIsExtracted || DeltaTime <= 0.0f)
	{
		return false;
	}

	ExtractionElapsed += DeltaTime;
	if (AmberGlowLight)
	{
		const float Alpha = GetExtractionProgressAlpha();
		AmberGlowLight->SetIntensity(FMath::Lerp(8500.0f, 32000.0f, Alpha));
	}

	if (ExtractionElapsed >= RequiredExtractionSeconds)
	{
		CompleteExtraction();
		return true;
	}
	return false;
}

void AAmberMomentActor::CancelExtractionProgress()
{
	if (!bIsExtracted)
	{
		ExtractionElapsed = 0.0f;
		if (AmberGlowLight)
		{
			AmberGlowLight->SetIntensity(8500.0f);
		}
	}
}

void AAmberMomentActor::CompleteExtraction()
{
	bIsExtracted = true;

	if (AmberShellMesh)
	{
		AmberShellMesh->SetVisibility(false);
		AmberShellMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	if (FrozenFigureCoreMesh)
	{
		FrozenFigureCoreMesh->SetVisibility(false);
		FrozenFigureCoreMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	if (FrozenDropOrbMesh)
	{
		FrozenDropOrbMesh->SetVisibility(false);
	}
	if (AmberGlowLight)
	{
		AmberGlowLight->SetIntensity(0.0f);
	}

	UWorld* World = GetWorld();
	if (World)
	{
		if (UKairoAcousticSubsystem* AudioSys = World->GetSubsystem<UKairoAcousticSubsystem>())
		{
			AudioSys->TriggerAmberExtractionChime();
		}
		if (UKairoGameInstance* KairoGI = World->GetGameInstance<UKairoGameInstance>())
		{
			KairoGI->RecordExtractedAmberMoment(MomentRecord);
		}

		if (UEntropyWorldSubsystem* EntropySys = World->GetSubsystem<UEntropyWorldSubsystem>())
		{
			EntropySys->TriggerDestabilizationWave(GetActorLocation(), DestabilizationRadiusCm, 4500.0f, EscapeSequenceDurationSeconds);
		}
	}

	OnAmberMomentExtracted.Broadcast(MomentRecord, EscapeSequenceDurationSeconds);
}
