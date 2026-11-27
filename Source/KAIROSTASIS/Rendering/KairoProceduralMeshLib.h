// Copyright KAIROSTASIS Studio. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

class UProceduralMeshComponent;
class UMaterialInterface;

/**
 * Pure C++ procedural geometry synthesizer generating non-box brutalist architecture,
 * I-beam structural girders, fluted columns, octagonal orbital collars, and world-UV
 * slabs cleanly via UProceduralMeshComponent without external .uasset meshes.
 */
class KAIROSTASIS_API FKairoProceduralMeshLib
{
public:
	/** Builds a beveled brutalist concrete/titanium slab with world-space UV mapping (no stretching). */
	static void BuildBeveledSlabMesh(
		UProceduralMeshComponent* TargetMesh,
		const FVector& HalfExtents,
		float BevelSize = 8.0f,
		float WorldUnitsPerTile = 200.0f,
		bool bCreateCollision = true,
		UMaterialInterface* Material = nullptr);

	/** Builds a true structural H/I-beam girder (top flange, bottom flange, recessed web, end gussets). */
	static void BuildIBeamGirderMesh(
		UProceduralMeshComponent* TargetMesh,
		const FVector& HalfExtents,
		float WorldUnitsPerTile = 160.0f,
		bool bCreateCollision = true,
		UMaterialInterface* Material = nullptr);

	/** Builds a fluted brutalist buttress column with pedestal base and recessed shadow flutes. */
	static void BuildFlutedButtressMesh(
		UProceduralMeshComponent* TargetMesh,
		const FVector& HalfExtents,
		float WorldUnitsPerTile = 200.0f,
		bool bCreateCollision = true,
		UMaterialInterface* Material = nullptr);

	/** Builds an octagonal orbital tether drop collar / sanctuary ring. */
	static void BuildOctagonalCollarMesh(
		UProceduralMeshComponent* TargetMesh,
		float InnerRadiusCm,
		float OuterRadiusCm,
		float HeightCm,
		float WorldUnitsPerTile = 160.0f,
		bool bCreateCollision = true,
		UMaterialInterface* Material = nullptr);
};
