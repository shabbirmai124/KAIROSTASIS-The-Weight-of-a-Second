// Copyright KAIROSTASIS Studio. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/KairoTypes.h"
#include "Rendering/KairoProceduralTextureLib.h"
#include "KairoLevelBootstrapper.generated.h"

class AStaticMeshActor;
class UMaterialInstanceDynamic;

/**
 * Pure C++ procedural & data-driven world builder constructing Map_MainMenu,
 * Map_ChronoTestArena, and Map_SuspendedMegalopolis with layered brutalist architecture,
 * procedural PBR surfaces, volumetric MegaLights/Lumen lighting, and chained physics puzzles.
 */
UCLASS()
class KAIROSTASIS_API AKairoLevelBootstrapper : public AActor
{
	GENERATED_BODY()

public:
	AKairoLevelBootstrapper();

	virtual void Tick(float DeltaTime) override;

	/** Clears existing procedural entities and builds the requested map layout. */
	void BuildMapLayout(EKairoMapId MapId);

	/** Releases overhead escape-route fracture beams when an Amber Moment destabilizes the sector. */
	void TriggerExtractionAftershock();

	EKairoMapId GetCurrentBuiltMap() const { return BuiltMapId; }
	AActor* GetLastSpawnedPlayerStart() const { return LastSpawnedPlayerStart; }

private:
	enum class EProceduralArchKind : uint8
	{
		BeveledSlab = 0,
		IBeamGirder = 1,
		FlutedButtress = 2
	};

	void ClearPreviousLayout();
	void BuildSharedAtmosphere(bool bWarmAmberHorizon);
	void BuildMainMenuScene();
	void BuildChronoTestArena();
	void BuildSuspendedMegalopolis();

	AActor* SpawnArchitecturalBlock(
		const FVector& Location,
		const FVector& Scale,
		const FRotator& Rotation,
		EKairoSurfaceKind SurfaceKind,
		const FLinearColor& TintColor,
		EProceduralArchKind ArchKind = EProceduralArchKind::BeveledSlab);

	void SpawnRimPointLight(const FVector& Location, const FLinearColor& Color, float Intensity, float Radius);
	void SpawnPlayerStartAt(const FVector& Location, const FRotator& Rotation);

	UPROPERTY()
	TArray<TWeakObjectPtr<AActor>> SpawnedLevelActors;

	UPROPERTY()
	TArray<TWeakObjectPtr<class AFractureStructureActor>> EscapeAftershockBeams;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> CachedConcreteMID = nullptr;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> CachedTitaniumMID = nullptr;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> CachedAccentCyanMID = nullptr;

	UPROPERTY()
	TObjectPtr<AActor> MenuOrbitCameraActor = nullptr;

	UPROPERTY()
	TObjectPtr<AActor> LastSpawnedPlayerStart = nullptr;

	EKairoMapId BuiltMapId = EKairoMapId::MainMenu;
	float MenuOrbitAngleDeg = 0.0f;
};
