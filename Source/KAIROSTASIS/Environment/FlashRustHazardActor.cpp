// Copyright KAIROSTASIS Studio. All Rights Reserved.

#include "Environment/FlashRustHazardActor.h"
#include "Character/NullWalkerCharacter.h"
#include "Rendering/KairoMaterialFactory.h"
#include "Temporal/EntropyWorldSubsystem.h"
#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

AFlashRustHazardActor::AFlashRustHazardActor()
{
	PrimaryActorTick.bCanEverTick = true;

	HazardSphere = CreateDefaultSubobject<USphereComponent>(TEXT("HazardSphere"));
	RootComponent = HazardSphere;
	HazardSphere->InitSphereRadius(HazardRadiusCm);
	HazardSphere->SetCollisionProfileName(TEXT("OverlapAllDynamic"));

	RustGlowLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("RustGlowLight"));
	RustGlowLight->SetupAttachment(RootComponent);
	RustGlowLight->SetLightColor(FLinearColor(1.0f, 0.28f, 0.05f));
	RustGlowLight->SetIntensity(6500.0f);
	RustGlowLight->SetAttenuationRadius(HazardRadiusCm * 1.4f);

	HazardShellMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HazardShellMesh"));
	HazardShellMesh->SetupAttachment(RootComponent);
	HazardShellMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HazardShellMesh->SetCastShadow(false);
	HazardShellMesh->SetWorldScale3D(FVector(HazardRadiusCm / 50.0f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereFinder.Succeeded())
	{
		HazardShellMesh->SetStaticMesh(SphereFinder.Object);
	}
}

void AFlashRustHazardActor::BeginPlay()
{
	Super::BeginPlay();

	if (HazardSphere)
	{
		HazardSphere->SetSphereRadius(HazardRadiusCm);
	}
	if (HazardShellMesh)
	{
		HazardShellMesh->SetWorldScale3D(FVector(HazardRadiusCm / 50.0f));
		HazardShellMaterial = FKairoMaterialFactory::CreateTemporalFieldShellMaterial(this, FLinearColor(1.0f, 0.28f, 0.06f, 1.0f), 0.34f, 2.2f);
		if (HazardShellMaterial)
		{
			HazardShellMesh->SetMaterial(0, HazardShellMaterial);
		}
	}

	if (UWorld* World = GetWorld())
	{
		if (UEntropyWorldSubsystem* EntropySys = World->GetSubsystem<UEntropyWorldSubsystem>())
		{
			RegisteredZoneId = EntropySys->RegisterTemporalZone(GetActorLocation(), HazardRadiusCm, AcceleratedTimeScale, 5, 70.0f);
		}
	}
}

void AFlashRustHazardActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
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

void AFlashRustHazardActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UWorld* World = GetWorld();
	if (!World || DeltaTime <= 0.0f)
	{
		return;
	}

	const UEntropyWorldSubsystem* EntropySys = World->GetSubsystem<UEntropyWorldSubsystem>();
	const double MaxDistSq = FMath::Square(static_cast<double>(HazardRadiusCm));
	for (TActorIterator<ANullWalkerCharacter> It(World); It; ++It)
	{
		ANullWalkerCharacter* Walker = *It;
		if (!IsValid(Walker))
		{
			continue;
		}

		const FVector WalkerLoc = Walker->GetActorLocation();
		if (FVector::DistSquared(GetActorLocation(), WalkerLoc) <= MaxDistSq)
		{
			const float EffectiveScale = EntropySys ? EntropySys->GetLocalTimeScaleAt(WalkerLoc) : AcceleratedTimeScale;
			if (EffectiveScale > 10.0f)
			{
				Walker->ApplyFlashRustDamage(SuitSealDamagePerSecond * DeltaTime);
			}
		}
	}
}

void AFlashRustHazardActor::ConfigureHazard(float InRadiusCm, float InAcceleratedTimeScale, float InSealDamagePerSecond)
{
	HazardRadiusCm = FMath::Max(50.0f, InRadiusCm);
	AcceleratedTimeScale = FMath::Max(10.0f, InAcceleratedTimeScale);
	SuitSealDamagePerSecond = FMath::Max(0.0f, InSealDamagePerSecond);

	if (HazardSphere)
	{
		HazardSphere->SetSphereRadius(HazardRadiusCm);
	}
	if (HazardShellMesh)
	{
		HazardShellMesh->SetWorldScale3D(FVector(HazardRadiusCm / 50.0f));
	}
	if (RustGlowLight)
	{
		RustGlowLight->SetAttenuationRadius(HazardRadiusCm * 1.4f);
	}
	if (RegisteredZoneId != INDEX_NONE && GetWorld())
	{
		if (UEntropyWorldSubsystem* EntropySys = GetWorld()->GetSubsystem<UEntropyWorldSubsystem>())
		{
			EntropySys->UpdateTemporalZone(RegisteredZoneId, GetActorLocation(), HazardRadiusCm, AcceleratedTimeScale);
		}
	}
}
