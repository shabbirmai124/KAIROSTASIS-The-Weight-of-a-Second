// Copyright KAIROSTASIS Studio. All Rights Reserved.

#include "Environment/SuitModulePickupActor.h"
#include "Audio/KairoAcousticSubsystem.h"
#include "Core/KairoGameInstance.h"
#include "Rendering/KairoMaterialFactory.h"
#include "Rendering/KairoProceduralMeshLib.h"
#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

ASuitModulePickupActor::ASuitModulePickupActor()
{
	PrimaryActorTick.bCanEverTick = true;

	InteractSphere = CreateDefaultSubobject<USphereComponent>(TEXT("InteractSphere"));
	RootComponent = InteractSphere;
	InteractSphere->InitSphereRadius(InteractRadiusCm);
	InteractSphere->SetCollisionProfileName(TEXT("OverlapAllDynamic"));

	PedestalMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("PedestalMesh"));
	PedestalMesh->SetupAttachment(RootComponent);
	PedestalMesh->SetRelativeLocation(FVector(0.0, 0.0, -45.0));

	ModuleCoreMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ModuleCoreMesh"));
	ModuleCoreMesh->SetupAttachment(RootComponent);
	ModuleCoreMesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	ModuleCoreMesh->SetRelativeScale3D(FVector(0.45, 0.45, 0.72));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeFinder.Succeeded())
	{
		ModuleCoreMesh->SetStaticMesh(CubeFinder.Object);
	}

	ModuleGlowLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("ModuleGlowLight"));
	ModuleGlowLight->SetupAttachment(RootComponent);
	ModuleGlowLight->SetLightColor(FLinearColor(0.20f, 0.92f, 1.0f));
	ModuleGlowLight->SetIntensity(4500.0f);
	ModuleGlowLight->SetAttenuationRadius(650.0f);
}

void ASuitModulePickupActor::BeginPlay()
{
	Super::BeginPlay();

	if (PedestalMesh)
	{
		UMaterialInstanceDynamic* PedMat = FKairoMaterialFactory::CreatePBRTemporalSurface(this, EKairoSurfaceKind::BrushedTitanium, FLinearColor(0.55f, 0.65f, 0.75f), FVector2D(1.0, 1.0));
		FKairoProceduralMeshLib::BuildOctagonalCollarMesh(PedestalMesh, 38.0f, 74.0f, 22.0f, 120.0f, true, PedMat);
	}

	if (ModuleCoreMesh)
	{
		if (UMaterialInstanceDynamic* CoreMat = FKairoMaterialFactory::CreateEmissiveAccentMaterial(this, FLinearColor(0.18f, 0.92f, 1.0f)))
		{
			ModuleCoreMesh->SetMaterial(0, CoreMat);
		}
	}
}

void ASuitModulePickupActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (bCollected || !ModuleCoreMesh)
	{
		return;
	}

	HoverPhase += DeltaTime;
	ModuleCoreMesh->SetRelativeLocation(FVector(0.0, 0.0, 18.0 + 10.0 * static_cast<double>(FMath::Sin(HoverPhase * 2.4f))));
	ModuleCoreMesh->AddRelativeRotation(FRotator(DeltaTime * 18.0f, DeltaTime * 52.0f, 0.0f));
}

void ASuitModulePickupActor::ConfigureUpgradeModule(
	const FString& InModuleTitle,
	int32 InRewindBufferBonus,
	float InThermalBonus,
	float InHarmonicRadiusBonusCm,
	bool bInUnlockDualBeam)
{
	ModuleTitle = InModuleTitle;
	RewindBufferBonus = FMath::Max(0, InRewindBufferBonus);
	ThermalBonus = FMath::Max(0.0f, InThermalBonus);
	HarmonicRadiusBonusCm = FMath::Max(0.0f, InHarmonicRadiusBonusCm);
	bUnlockDualBeam = bInUnlockDualBeam;
}

bool ASuitModulePickupActor::CollectUpgradeModule()
{
	if (bCollected)
	{
		return false;
	}

	bCollected = true;
	if (ModuleCoreMesh)
	{
		ModuleCoreMesh->SetVisibility(false);
		ModuleCoreMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	if (ModuleGlowLight)
	{
		ModuleGlowLight->SetIntensity(0.0f);
	}

	if (UWorld* World = GetWorld())
	{
		if (UKairoGameInstance* GI = World->GetGameInstance<UKairoGameInstance>())
		{
			GI->InstallRuntimeSuitUpgrade(RewindBufferBonus, ThermalBonus, HarmonicRadiusBonusCm, bUnlockDualBeam);
		}
		if (UKairoAcousticSubsystem* AudioSys = World->GetSubsystem<UKairoAcousticSubsystem>())
		{
			AudioSys->TriggerSuitUpgradeChime();
		}
	}
	return true;
}
