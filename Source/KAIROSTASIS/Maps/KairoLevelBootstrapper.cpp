// Copyright KAIROSTASIS Studio. All Rights Reserved.

#include "Maps/KairoLevelBootstrapper.h"
#include "Core/KairoGameMode.h"
#include "Environment/CyclicalLoopVolume.h"
#include "Environment/ExtractionBeaconActor.h"
#include "Environment/FlashRustHazardActor.h"
#include "Environment/FractureStructureActor.h"
#include "Environment/SuitModulePickupActor.h"
#include "Environment/SurfaceShelterActor.h"
#include "MassSim/GlassRainSubsystem.h"
#include "Rendering/KairoMaterialFactory.h"
#include "Rendering/KairoProceduralMeshLib.h"
#include "Rendering/KairoRenderSubsystem.h"
#include "Temporal/AmberMomentActor.h"
#include "Temporal/ChronoPhysicsComponent.h"
#include "Temporal/EntropyWorldSubsystem.h"
#include "Temporal/TemporalAnomalyVolume.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/PointLight.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

AKairoLevelBootstrapper::AKairoLevelBootstrapper()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AKairoLevelBootstrapper::BuildMapLayout(EKairoMapId MapId)
{
	ClearPreviousLayout();
	BuiltMapId = MapId;

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (UKairoRenderSubsystem* RenderSys = World->GetSubsystem<UKairoRenderSubsystem>())
	{
		RenderSys->EnsureVisualPipelineInitialized();
	}

	if (!CachedConcreteMID)
	{
		CachedConcreteMID = FKairoMaterialFactory::CreatePBRTemporalSurface(this, EKairoSurfaceKind::BrutalistConcrete, FLinearColor(0.85f, 0.88f, 0.92f));
	}
	if (!CachedTitaniumMID)
	{
		CachedTitaniumMID = FKairoMaterialFactory::CreatePBRTemporalSurface(this, EKairoSurfaceKind::BrushedTitanium, FLinearColor(0.76f, 0.84f, 0.94f));
	}
	if (!CachedAccentCyanMID)
	{
		CachedAccentCyanMID = FKairoMaterialFactory::CreateEmissiveAccentMaterial(this, FLinearColor(0.15f, 0.85f, 1.0f));
	}

	switch (MapId)
	{
	case EKairoMapId::MainMenu:
		BuildMainMenuScene();
		break;
	case EKairoMapId::ChronoTestArena:
		BuildChronoTestArena();
		break;
	case EKairoMapId::SuspendedMegalopolis:
		BuildSuspendedMegalopolis();
		break;
	}
}

void AKairoLevelBootstrapper::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (BuiltMapId != EKairoMapId::MainMenu || !IsValid(MenuOrbitCameraActor))
	{
		return;
	}

	MenuOrbitAngleDeg = FMath::Fmod(MenuOrbitAngleDeg + DeltaTime * 8.0f, 360.0f);
	const double Rad = FMath::DegreesToRadians(static_cast<double>(MenuOrbitAngleDeg));
	const FVector OrbitFocus(0.0, 0.0, 480.0);
	const FVector CamPos(FMath::Cos(Rad) * 1650.0, FMath::Sin(Rad) * 1650.0, 720.0);
	const FRotator LookRot = (OrbitFocus - CamPos).Rotation();

	MenuOrbitCameraActor->SetActorLocationAndRotation(CamPos, LookRot);
	if (UWorld* World = GetWorld())
	{
		if (APlayerController* PC = World->GetFirstPlayerController())
		{
			if (PC->GetViewTarget() != MenuOrbitCameraActor)
			{
				PC->SetViewTarget(MenuOrbitCameraActor);
			}
		}
	}
}

void AKairoLevelBootstrapper::ClearPreviousLayout()
{
	for (const TWeakObjectPtr<AActor>& WeakActor : SpawnedLevelActors)
	{
		if (WeakActor.IsValid())
		{
			WeakActor->Destroy();
		}
	}
	SpawnedLevelActors.Reset();
	EscapeAftershockBeams.Reset();
	MenuOrbitCameraActor = nullptr;
	LastSpawnedPlayerStart = nullptr;

	if (UWorld* World = GetWorld())
	{
		if (UEntropyWorldSubsystem* EntropySys = World->GetSubsystem<UEntropyWorldSubsystem>())
		{
			EntropySys->ClearAllTemporalZones();
		}
		if (UGlassRainSubsystem* RainSys = World->GetSubsystem<UGlassRainSubsystem>())
		{
			RainSys->ClearGlassRainField();
		}
	}
}

void AKairoLevelBootstrapper::BuildSharedAtmosphere(bool bWarmAmberHorizon)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	if (ADirectionalLight* Sun = World->SpawnActor<ADirectionalLight>(ADirectionalLight::StaticClass(), FVector::ZeroVector, FRotator(-34.0f, -42.0f, 0.0f), Params))
	{
		if (UDirectionalLightComponent* LightComp = Cast<UDirectionalLightComponent>(Sun->GetLightComponent()))
		{
			LightComp->SetIntensity(bWarmAmberHorizon ? 7.5f : 5.5f);
			LightComp->SetLightColor(bWarmAmberHorizon ? FLinearColor(1.0f, 0.86f, 0.72f) : FLinearColor(0.75f, 0.88f, 1.0f));
			LightComp->SetAtmosphereSunLight(true);
		}
		SpawnedLevelActors.Add(Sun);
	}

	if (ASkyLight* Sky = World->SpawnActor<ASkyLight>(ASkyLight::StaticClass(), FVector(0.0, 0.0, 500.0), FRotator::ZeroRotator, Params))
	{
		if (USkyLightComponent* SkyComp = Sky->GetLightComponent())
		{
			SkyComp->SetMobility(EComponentMobility::Movable);
			SkyComp->SetRealTimeCapture(true);
			SkyComp->SetIntensity(1.25f);
		}
		SpawnedLevelActors.Add(Sky);
	}

	if (ASkyAtmosphere* Atmo = World->SpawnActor<ASkyAtmosphere>(ASkyAtmosphere::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, Params))
	{
		SpawnedLevelActors.Add(Atmo);
	}

	if (AExponentialHeightFog* Fog = World->SpawnActor<AExponentialHeightFog>(AExponentialHeightFog::StaticClass(), FVector(0.0, 0.0, 200.0), FRotator::ZeroRotator, Params))
	{
		if (UExponentialHeightFogComponent* FogComp = Fog->GetComponent())
		{
			FogComp->SetVolumetricFog(true);
			FogComp->SetFogDensity(0.018f);
			FogComp->SetFogInscatteringColor(bWarmAmberHorizon ? FLinearColor(0.28f, 0.24f, 0.22f) : FLinearColor(0.08f, 0.14f, 0.22f));
		}
		SpawnedLevelActors.Add(Fog);
	}
}

AActor* AKairoLevelBootstrapper::SpawnArchitecturalBlock(
	const FVector& Location,
	const FVector& Scale,
	const FRotator& Rotation,
	EKairoSurfaceKind SurfaceKind,
	const FLinearColor& TintColor,
	EProceduralArchKind ArchKind)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AActor* Block = World->SpawnActor<AActor>(AActor::StaticClass(), Location, Rotation, Params);
	if (!Block)
	{
		return nullptr;
	}

	UProceduralMeshComponent* ProcMesh = NewObject<UProceduralMeshComponent>(Block, TEXT("ArchProcMesh"));
	if (!ProcMesh)
	{
		return nullptr;
	}
	Block->SetRootComponent(ProcMesh);
	ProcMesh->RegisterComponent();
	ProcMesh->SetCollisionProfileName(TEXT("BlockAll"));

	UMaterialInstanceDynamic* MatToApply = nullptr;
	if (!TintColor.Equals(FLinearColor::White, 0.01f))
	{
		MatToApply = FKairoMaterialFactory::CreatePBRTemporalSurface(Block, SurfaceKind, TintColor, FVector2D(1.0, 1.0));
	}
	else if (SurfaceKind == EKairoSurfaceKind::BrushedTitanium)
	{
		MatToApply = CachedTitaniumMID;
	}
	else if (SurfaceKind == EKairoSurfaceKind::StasisFrost)
	{
		MatToApply = CachedAccentCyanMID;
	}
	else
	{
		MatToApply = CachedConcreteMID;
	}

	// Scale matches legacy Cube.Cube convention (1.0 scale = 100cm full width = 50cm half-extent)
	const FVector HalfExtents = (Scale * 50.0).ComponentMax(FVector(12.0, 12.0, 8.0));
	switch (ArchKind)
	{
	case EProceduralArchKind::IBeamGirder:
		FKairoProceduralMeshLib::BuildIBeamGirderMesh(ProcMesh, HalfExtents, 180.0f, true, MatToApply);
		break;
	case EProceduralArchKind::FlutedButtress:
		FKairoProceduralMeshLib::BuildFlutedButtressMesh(ProcMesh, HalfExtents, 220.0f, true, MatToApply);
		break;
	default:
		FKairoProceduralMeshLib::BuildBeveledSlabMesh(ProcMesh, HalfExtents, 8.0f, 220.0f, true, MatToApply);
		break;
	}

	SpawnedLevelActors.Add(Block);
	return Block;
}

void AKairoLevelBootstrapper::TriggerExtractionAftershock()
{
	for (const TWeakObjectPtr<AFractureStructureActor>& WeakBeam : EscapeAftershockBeams)
	{
		if (AFractureStructureActor* Beam = WeakBeam.Get())
		{
			if (UStaticMeshComponent* Mesh = Beam->GetFallbackMeshComponent())
			{
				Mesh->SetMobility(EComponentMobility::Movable);
				Mesh->SetSimulatePhysics(true);
				Mesh->AddImpulse(FVector(0.0, 0.0, -350.0), NAME_None, true);
				Mesh->AddAngularImpulseInDegrees(FVector(18.0, 42.0, 0.0), NAME_None, true);
			}
		}
	}
}

void AKairoLevelBootstrapper::SpawnRimPointLight(const FVector& Location, const FLinearColor& Color, float Intensity, float Radius)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (APointLight* Light = World->SpawnActor<APointLight>(APointLight::StaticClass(), Location, FRotator::ZeroRotator, Params))
	{
		if (UPointLightComponent* Comp = Cast<UPointLightComponent>(Light->GetLightComponent()))
		{
			Comp->SetLightColor(Color);
			Comp->SetIntensity(Intensity);
			Comp->SetAttenuationRadius(Radius);
		}
		SpawnedLevelActors.Add(Light);
	}
}

void AKairoLevelBootstrapper::SpawnPlayerStartAt(const FVector& Location, const FRotator& Rotation)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (APlayerStart* Start = World->SpawnActor<APlayerStart>(APlayerStart::StaticClass(), Location, Rotation, Params))
	{
		LastSpawnedPlayerStart = Start;
		SpawnedLevelActors.Add(Start);
	}
}

void AKairoLevelBootstrapper::BuildMainMenuScene()
{
	BuildSharedAtmosphere(false);
	SpawnPlayerStartAt(FVector(0.0, 0.0, 220.0), FRotator::ZeroRotator);

	// Collapsing skyscraper core & suspended mid-air I-beam debris ring
	SpawnArchitecturalBlock(FVector(0.0, 0.0, -50.0), FVector(60.0, 60.0, 1.0), FRotator::ZeroRotator, EKairoSurfaceKind::BrutalistConcrete, FLinearColor::White, EProceduralArchKind::BeveledSlab);
	SpawnArchitecturalBlock(FVector(0.0, 0.0, 420.0), FVector(5.5, 5.5, 11.0), FRotator(6.0f, 15.0f, -4.0f), EKairoSurfaceKind::BrutalistConcrete, FLinearColor::White, EProceduralArchKind::FlutedButtress);
	SpawnArchitecturalBlock(FVector(240.0, -160.0, 560.0), FVector(4.0, 1.4, 0.8), FRotator(22.0f, 38.0f, 14.0f), EKairoSurfaceKind::BrushedTitanium, FLinearColor::White, EProceduralArchKind::IBeamGirder);
	SpawnArchitecturalBlock(FVector(-320.0, 210.0, 410.0), FVector(3.5, 1.2, 0.6), FRotator(-18.0f, -24.0f, 26.0f), EKairoSurfaceKind::BrushedTitanium, FLinearColor::White, EProceduralArchKind::IBeamGirder);
	SpawnArchitecturalBlock(FVector(0.0, 0.0, 720.0), FVector(1.4, 1.4, 0.25), FRotator(0.0f, 0.0f, 0.0f), EKairoSurfaceKind::StasisFrost, FLinearColor::White, EProceduralArchKind::BeveledSlab);

	SpawnRimPointLight(FVector(360.0, 320.0, 520.0), FLinearColor(0.18f, 0.88f, 1.0f), 18000.0f, 2200.0f);
	SpawnRimPointLight(FVector(-420.0, -280.0, 380.0), FLinearColor(1.0f, 0.56f, 0.14f), 15000.0f, 2000.0f);

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (ATemporalAnomalyVolume* MenuStasis = World->SpawnActor<ATemporalAnomalyVolume>(FVector(0.0, 0.0, 500.0), FRotator::ZeroRotator))
	{
		MenuStasis->ConfigureAnomaly(ETemporalAnomalyKind::SlowTimeShear, ETemporalZoneShape::Sphere, 1400.0f, FVector::ZeroVector, 0.0f, 2);
		SpawnedLevelActors.Add(MenuStasis);
	}

	if (UGlassRainSubsystem* RainSys = World->GetSubsystem<UGlassRainSubsystem>())
	{
		RainSys->SpawnGlassRainField(FVector(0.0, 0.0, 520.0), FVector(1100.0, 1100.0, 520.0), 15000);
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	MenuOrbitCameraActor = World->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FVector(1650.0, 0.0, 720.0), FRotator::ZeroRotator, Params);
	if (MenuOrbitCameraActor)
	{
		SpawnedLevelActors.Add(MenuOrbitCameraActor);
		if (APlayerController* PC = World->GetFirstPlayerController())
		{
			PC->SetViewTarget(MenuOrbitCameraActor);
		}
	}
}

void AKairoLevelBootstrapper::BuildChronoTestArena()
{
	BuildSharedAtmosphere(true);
	SpawnPlayerStartAt(FVector(-1200.0, 0.0, 140.0), FRotator::ZeroRotator);

	// Main arena deck & perimeter fluted brutalist buttress ribs
	SpawnArchitecturalBlock(FVector(0.0, 0.0, -50.0), FVector(56.0, 44.0, 1.0), FRotator::ZeroRotator, EKairoSurfaceKind::BrutalistConcrete, FLinearColor::White, EProceduralArchKind::BeveledSlab);
	for (int32 i = -3; i <= 3; ++i)
	{
		const double XPos = static_cast<double>(i) * 700.0;
		SpawnArchitecturalBlock(FVector(XPos, -2100.0, 450.0), FVector(1.5, 1.5, 9.0), FRotator::ZeroRotator, EKairoSurfaceKind::BrutalistConcrete, FLinearColor::White, EProceduralArchKind::FlutedButtress);
		SpawnArchitecturalBlock(FVector(XPos, 2100.0, 450.0), FVector(1.5, 1.5, 9.0), FRotator::ZeroRotator, EKairoSurfaceKind::BrutalistConcrete, FLinearColor::White, EProceduralArchKind::FlutedButtress);
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// Bay 1: Stasis Lock falling girders inside slow-time field so player can freeze/rewind mid-air
	if (ATemporalAnomalyVolume* GirderSlowPocket = World->SpawnActor<ATemporalAnomalyVolume>(FVector(-400.0, -700.0, 220.0), FRotator::ZeroRotator))
	{
		GirderSlowPocket->ConfigureAnomaly(ETemporalAnomalyKind::SlowTimeShear, ETemporalZoneShape::Sphere, 420.0f, FVector::ZeroVector, 0.08f, 2);
		SpawnedLevelActors.Add(GirderSlowPocket);
	}
	if (AFractureStructureActor* StasisGirder = World->SpawnActor<AFractureStructureActor>(FVector(-400.0, -700.0, 420.0), FRotator(12.0f, 0.0f, 0.0f)))
	{
		if (UStaticMeshComponent* Mesh = StasisGirder->GetFallbackMeshComponent())
		{
			if (UMaterialInstanceDynamic* GirderMat = FKairoMaterialFactory::CreatePBRTemporalSurface(StasisGirder, EKairoSurfaceKind::BrushedTitanium, FLinearColor(0.76f, 0.84f, 0.94f)))
			{
				Mesh->SetMaterial(0, GirderMat);
			}
		}
		StasisGirder->ConfigureStructure(FVector(4.5, 1.2, 0.45), true, 0.25f);
		SpawnedLevelActors.Add(StasisGirder);
	}

	// Bay 2: Rewind Skybridge
	if (AFractureStructureActor* RewindBridge = World->SpawnActor<AFractureStructureActor>(FVector(350.0, -700.0, 260.0), FRotator::ZeroRotator))
	{
		if (UStaticMeshComponent* Mesh = RewindBridge->GetFallbackMeshComponent())
		{
			if (UMaterialInstanceDynamic* BridgeMat = FKairoMaterialFactory::CreatePBRTemporalSurface(RewindBridge, EKairoSurfaceKind::BrutalistConcrete, FLinearColor(0.85f, 0.88f, 0.92f)))
			{
				Mesh->SetMaterial(0, BridgeMat);
			}
		}
		RewindBridge->ConfigureStructure(FVector(6.5, 2.2, 0.45), true, 1.0f);
		SpawnedLevelActors.Add(RewindBridge);
	}

	// Bay 3: Hyper-Entropy Titanium Bulkhead
	if (AFractureStructureActor* Bulkhead = World->SpawnActor<AFractureStructureActor>(FVector(1050.0, 0.0, 180.0), FRotator::ZeroRotator))
	{
		if (UStaticMeshComponent* Mesh = Bulkhead->GetFallbackMeshComponent())
		{
			if (UMaterialInstanceDynamic* BulkheadMat = FKairoMaterialFactory::CreatePBRTemporalSurface(Bulkhead, EKairoSurfaceKind::BrushedTitanium, FLinearColor(0.76f, 0.84f, 0.94f)))
			{
				Mesh->SetMaterial(0, BulkheadMat);
			}
		}
		Bulkhead->ConfigureStructure(FVector(0.6, 4.2, 3.6), false, 3.0f);
		SpawnedLevelActors.Add(Bulkhead);
	}

	// Bay 4: 50,000+ MassEntity Glass-Rain Corridor
	if (ATemporalAnomalyVolume* RainPocket = World->SpawnActor<ATemporalAnomalyVolume>(FVector(0.0, 750.0, 260.0), FRotator::ZeroRotator))
	{
		RainPocket->ConfigureAnomaly(ETemporalAnomalyKind::SlowTimeShear, ETemporalZoneShape::Box, 0.0f, FVector(700.0, 500.0, 320.0), 0.0f, 2);
		SpawnedLevelActors.Add(RainPocket);
	}
	if (UGlassRainSubsystem* RainSys = World->GetSubsystem<UGlassRainSubsystem>())
	{
		RainSys->SpawnGlassRainField(FVector(0.0, 750.0, 260.0), FVector(680.0, 480.0, 300.0), 50000);
	}

	// Bay 5: Flash-Rust Wind + Cyclical 90s Loop + Amber Moment & Extraction Beacon
	if (AFlashRustHazardActor* FlashRust = World->SpawnActor<AFlashRustHazardActor>(FVector(1400.0, 750.0, 120.0), FRotator::ZeroRotator))
	{
		FlashRust->ConfigureHazard(380.0f, 5000.0f, 8.5f);
		SpawnedLevelActors.Add(FlashRust);
	}
	if (ACyclicalLoopVolume* LoopVol = World->SpawnActor<ACyclicalLoopVolume>(FVector(-400.0, 750.0, 200.0), FRotator::ZeroRotator))
	{
		LoopVol->ConfigureLoopVolume(FVector(300.0, 300.0, 260.0), 90.0f);
		SpawnedLevelActors.Add(LoopVol);
	}
	if (AAmberMomentActor* Amber = World->SpawnActor<AAmberMomentActor>(FVector(1850.0, 0.0, 140.0), FRotator::ZeroRotator))
	{
		SpawnedLevelActors.Add(Amber);
	}
	if (AExtractionBeaconActor* Beacon = World->SpawnActor<AExtractionBeaconActor>(FVector(-1200.0, 0.0, 10.0), FRotator::ZeroRotator))
	{
		SpawnedLevelActors.Add(Beacon);
	}
	if (ASuitModulePickupActor* ArenaUpgrade = World->SpawnActor<ASuitModulePickupActor>(FVector(-650.0, 0.0, 75.0), FRotator::ZeroRotator))
	{
		ArenaUpgrade->ConfigureUpgradeModule(TEXT("CHRONO PLATTER EXPANSION MK.I"), 300, 0.25f, 150.0f, true);
		SpawnedLevelActors.Add(ArenaUpgrade);
	}
	if (ASurfaceShelterActor* ArenaShelter = World->SpawnActor<ASurfaceShelterActor>(FVector(1850.0, -680.0, 10.0), FRotator::ZeroRotator))
	{
		ArenaShelter->ConfigureShelter(TEXT("TEST ARENA SURVIVOR ENCLAVE"), 400.0f);
		SpawnedLevelActors.Add(ArenaShelter);
	}

	SpawnRimPointLight(FVector(0.0, 750.0, 520.0), FLinearColor(0.20f, 0.90f, 1.0f), 16000.0f, 1800.0f);
	SpawnRimPointLight(FVector(1850.0, 0.0, 420.0), FLinearColor(1.0f, 0.62f, 0.14f), 22000.0f, 1800.0f);
}

void AKairoLevelBootstrapper::BuildSuspendedMegalopolis()
{
	BuildSharedAtmosphere(true);
	SpawnPlayerStartAt(FVector(-2400.0, 0.0, 150.0), FRotator::ZeroRotator);

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// Drop Platform & Orbital Tether Extraction Beacon
	SpawnArchitecturalBlock(FVector(-2350.0, 0.0, -50.0), FVector(10.0, 12.0, 1.0), FRotator::ZeroRotator, EKairoSurfaceKind::BrutalistConcrete, FLinearColor::White);
	if (AExtractionBeaconActor* Beacon = World->SpawnActor<AExtractionBeaconActor>(FVector(-2400.0, 0.0, 10.0), FRotator::ZeroRotator))
	{
		SpawnedLevelActors.Add(Beacon);
	}

	// Sector 1: Fractured Overpass in Slow-Time Shear + catch-pier + reachable stasis stepping girders
	SpawnArchitecturalBlock(FVector(-1200.0, 0.0, -280.0), FVector(12.0, 6.0, 1.0), FRotator::ZeroRotator, EKairoSurfaceKind::BrutalistConcrete, FLinearColor(0.55f, 0.58f, 0.62f));
	if (ATemporalAnomalyVolume* OverpassSlowField = World->SpawnActor<ATemporalAnomalyVolume>(FVector(-1200.0, 0.0, 40.0), FRotator::ZeroRotator))
	{
		OverpassSlowField->ConfigureAnomaly(ETemporalAnomalyKind::SlowTimeShear, ETemporalZoneShape::Box, 0.0f, FVector(650.0, 420.0, 360.0), 0.08f, 2);
		SpawnedLevelActors.Add(OverpassSlowField);
	}
	if (AFractureStructureActor* OverpassSpan = World->SpawnActor<AFractureStructureActor>(FVector(-1200.0, 0.0, 40.0), FRotator(0.0f, 0.0f, 0.0f)))
	{
		if (UStaticMeshComponent* Mesh = OverpassSpan->GetFallbackMeshComponent())
		{
			if (UMaterialInstanceDynamic* SpanMat = FKairoMaterialFactory::CreatePBRTemporalSurface(OverpassSpan, EKairoSurfaceKind::BrutalistConcrete, FLinearColor(0.85f, 0.88f, 0.92f)))
			{
				Mesh->SetMaterial(0, SpanMat);
			}
		}
		OverpassSpan->ConfigureStructure(FVector(11.0, 3.8, 0.6), true, 0.5f);
		SpawnedLevelActors.Add(OverpassSpan);
	}
	// Reachable flanking I-beam stepping girders (within 108 cm jump arc) for alternative traversal
	SpawnArchitecturalBlock(FVector(-1580.0, -240.0, 42.0), FVector(3.2, 1.8, 0.4), FRotator(6.0f, 12.0f, -4.0f), EKairoSurfaceKind::BrushedTitanium, FLinearColor::White, EProceduralArchKind::IBeamGirder);
	SpawnArchitecturalBlock(FVector(-1200.0, 220.0, 92.0), FVector(3.4, 1.8, 0.4), FRotator(-5.0f, -10.0f, 4.0f), EKairoSurfaceKind::BrushedTitanium, FLinearColor::White, EProceduralArchKind::IBeamGirder);
	SpawnArchitecturalBlock(FVector(-860.0, -140.0, 56.0), FVector(3.2, 1.8, 0.4), FRotator(4.0f, 8.0f, -3.0f), EKairoSurfaceKind::BrushedTitanium, FLinearColor::White, EProceduralArchKind::IBeamGirder);

	// Sector 2: Titanium Bulkhead Vault Gate (Hyper-Entropy target) & Suit Upgrade Module
	SpawnArchitecturalBlock(FVector(-200.0, 0.0, -50.0), FVector(10.0, 12.0, 1.0), FRotator::ZeroRotator, EKairoSurfaceKind::BrutalistConcrete, FLinearColor::White, EProceduralArchKind::BeveledSlab);
	SpawnArchitecturalBlock(FVector(250.0, -480.0, 240.0), FVector(1.5, 4.0, 5.8), FRotator::ZeroRotator, EKairoSurfaceKind::BrutalistConcrete, FLinearColor::White, EProceduralArchKind::FlutedButtress);
	SpawnArchitecturalBlock(FVector(250.0, 480.0, 240.0), FVector(1.5, 4.0, 5.8), FRotator::ZeroRotator, EKairoSurfaceKind::BrutalistConcrete, FLinearColor::White, EProceduralArchKind::FlutedButtress);
	if (ASuitModulePickupActor* SuitUpgrade = World->SpawnActor<ASuitModulePickupActor>(FVector(-220.0, -320.0, 75.0), FRotator::ZeroRotator))
	{
		SuitUpgrade->ConfigureUpgradeModule(TEXT("CRYO-THERMAL COIL MK.II (+RESONATOR COOLING)"), 240, 0.35f, 160.0f, true);
		SpawnedLevelActors.Add(SuitUpgrade);
	}

	if (AFractureStructureActor* VaultDoor = World->SpawnActor<AFractureStructureActor>(FVector(250.0, 0.0, 190.0), FRotator::ZeroRotator))
	{
		if (UStaticMeshComponent* Mesh = VaultDoor->GetFallbackMeshComponent())
		{
			if (UMaterialInstanceDynamic* DoorMat = FKairoMaterialFactory::CreatePBRTemporalSurface(VaultDoor, EKairoSurfaceKind::BrushedTitanium, FLinearColor(0.76f, 0.84f, 0.94f)))
			{
				Mesh->SetMaterial(0, DoorMat);
			}
		}
		VaultDoor->ConfigureStructure(FVector(0.55, 4.2, 3.8), false, 3.2f);
		SpawnedLevelActors.Add(VaultDoor);
	}

	// Overhead Escape-Route Aftershock Girder (released dynamically upon Amber Moment extraction)
	if (AFractureStructureActor* EscapeBeam = World->SpawnActor<AFractureStructureActor>(FVector(-320.0, 0.0, 440.0), FRotator(8.0f, 90.0f, 0.0f)))
	{
		if (UStaticMeshComponent* Mesh = EscapeBeam->GetFallbackMeshComponent())
		{
			if (UMaterialInstanceDynamic* BeamMat = FKairoMaterialFactory::CreatePBRTemporalSurface(EscapeBeam, EKairoSurfaceKind::BrushedTitanium, FLinearColor(0.76f, 0.84f, 0.94f)))
			{
				Mesh->SetMaterial(0, BeamMat);
			}
		}
		EscapeBeam->ConfigureStructure(FVector(5.2, 1.2, 0.45), false, 1.0f);
		SpawnedLevelActors.Add(EscapeBeam);
		EscapeAftershockBeams.Add(EscapeBeam);
	}

	// Sector 3: Glass-Rain Atrium (50,000+ MassEntity droplets) + Flash-Rust Wind Trench
	SpawnArchitecturalBlock(FVector(1200.0, 0.0, -50.0), FVector(20.0, 14.0, 1.0), FRotator::ZeroRotator, EKairoSurfaceKind::BrutalistConcrete, FLinearColor::White, EProceduralArchKind::BeveledSlab);
	SpawnArchitecturalBlock(FVector(1950.0, -560.0, 140.0), FVector(5.5, 0.8, 2.8), FRotator::ZeroRotator, EKairoSurfaceKind::BrutalistConcrete, FLinearColor(0.68f, 0.72f, 0.76f), EProceduralArchKind::BeveledSlab);
	SpawnArchitecturalBlock(FVector(1950.0, 560.0, 140.0), FVector(5.5, 0.8, 2.8), FRotator::ZeroRotator, EKairoSurfaceKind::BrutalistConcrete, FLinearColor(0.68f, 0.72f, 0.76f), EProceduralArchKind::BeveledSlab);
	for (int32 Col = 0; Col < 5; ++Col)
	{
		const double ColX = 500.0 + static_cast<double>(Col) * 420.0;
		SpawnArchitecturalBlock(FVector(ColX, -620.0, 480.0), FVector(1.2, 1.2, 10.0), FRotator::ZeroRotator, EKairoSurfaceKind::BrushedTitanium, FLinearColor::White, EProceduralArchKind::FlutedButtress);
		SpawnArchitecturalBlock(FVector(ColX, 620.0, 480.0), FVector(1.2, 1.2, 10.0), FRotator::ZeroRotator, EKairoSurfaceKind::BrushedTitanium, FLinearColor::White, EProceduralArchKind::FlutedButtress);
	}

	if (ATemporalAnomalyVolume* AtriumStasis = World->SpawnActor<ATemporalAnomalyVolume>(FVector(1100.0, 0.0, 280.0), FRotator::ZeroRotator))
	{
		AtriumStasis->ConfigureAnomaly(ETemporalAnomalyKind::SlowTimeShear, ETemporalZoneShape::Box, 0.0f, FVector(750.0, 560.0, 340.0), 0.0f, 2);
		SpawnedLevelActors.Add(AtriumStasis);
	}
	if (UGlassRainSubsystem* RainSys = World->GetSubsystem<UGlassRainSubsystem>())
	{
		RainSys->SpawnGlassRainField(FVector(1100.0, 0.0, 280.0), FVector(720.0, 540.0, 320.0), 50000);
	}

	if (AFlashRustHazardActor* TrenchHazard = World->SpawnActor<AFlashRustHazardActor>(FVector(1950.0, 0.0, 120.0), FRotator::ZeroRotator))
	{
		TrenchHazard->ConfigureHazard(520.0f, 5000.0f, 9.5f);
		SpawnedLevelActors.Add(TrenchHazard);
	}

	// Sector 4: Amber Moment Sanctuary Plaza & Habitable Surface Enclave (Moral Consequence)
	SpawnArchitecturalBlock(FVector(2750.0, 0.0, -50.0), FVector(12.0, 12.0, 1.0), FRotator::ZeroRotator, EKairoSurfaceKind::BrushedTitanium, FLinearColor::White, EProceduralArchKind::BeveledSlab);
	if (ASurfaceShelterActor* SectorShelter = World->SpawnActor<ASurfaceShelterActor>(FVector(2620.0, -420.0, 12.0), FRotator::ZeroRotator))
	{
		SectorShelter->ConfigureShelter(TEXT("SURFACE ENCLAVE S-09 (7 SURVIVORS)"), 430.0f);
		SpawnedLevelActors.Add(SectorShelter);
	}
	if (AAmberMomentActor* CoreMoment = World->SpawnActor<AAmberMomentActor>(FVector(2850.0, 0.0, 150.0), FRotator::ZeroRotator))
	{
		FAmberMomentRecord Record;
		Record.MomentId = FName(TEXT("Amber_SuspendedMegalopolis_01"));
		Record.Title = FText::FromString(TEXT("First Rainfall of Sector-09"));
		Record.HistoricalLog = FText::FromString(TEXT("2184.06.14: Last unsimulated storm before the Temporal Shear fractured Earth's crust."));
		Record.DestabilizationIntensity = 1.0f;
		CoreMoment->ConfigureAmberMoment(Record, 2.5f, 3200.0f, 45.0f);
		SpawnedLevelActors.Add(CoreMoment);
	}

	SpawnRimPointLight(FVector(-1200.0, 0.0, 480.0), FLinearColor(0.20f, 0.85f, 1.0f), 18000.0f, 2000.0f);
	SpawnRimPointLight(FVector(1100.0, 0.0, 560.0), FLinearColor(0.25f, 0.92f, 1.0f), 22000.0f, 2200.0f);
	SpawnRimPointLight(FVector(2850.0, 0.0, 500.0), FLinearColor(1.0f, 0.62f, 0.14f), 26000.0f, 2200.0f);
}
