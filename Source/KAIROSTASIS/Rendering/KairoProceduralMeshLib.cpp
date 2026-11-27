// Copyright KAIROSTASIS Studio. All Rights Reserved.

#include "Rendering/KairoProceduralMeshLib.h"
#include "KismetProceduralMeshLibrary.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

namespace
{
	struct FProcMeshBuffers
	{
		TArray<FVector> Vertices;
		TArray<int32> Triangles;
		TArray<FVector> Normals;
		TArray<FVector2D> UVs;
		TArray<FLinearColor> Colors;
	};

	void AppendOrientedBoxWithWorldUV(
		FProcMeshBuffers& Out,
		const FVector& LocalCenter,
		const FVector& HalfExtents,
		float UnitsPerTile,
		const FLinearColor& VertexAOColor)
	{
		const float InvTile = 1.0f / FMath::Max(10.0f, UnitsPerTile);
		const FVector MinP = LocalCenter - HalfExtents;
		const FVector MaxP = LocalCenter + HalfExtents;

		auto AddQuad = [&](const FVector& A, const FVector& B, const FVector& C, const FVector& D, const FVector& N, const FLinearColor& QuadColor)
		{
			const int32 BaseIdx = Out.Vertices.Num();
			Out.Vertices.Add(A);
			Out.Vertices.Add(B);
			Out.Vertices.Add(C);
			Out.Vertices.Add(D);

			Out.Triangles.Add(BaseIdx + 0);
			Out.Triangles.Add(BaseIdx + 1);
			Out.Triangles.Add(BaseIdx + 2);
			Out.Triangles.Add(BaseIdx + 0);
			Out.Triangles.Add(BaseIdx + 2);
			Out.Triangles.Add(BaseIdx + 3);

			for (int32 i = 0; i < 4; ++i)
			{
				Out.Normals.Add(N);
				Out.Colors.Add(QuadColor);
			}

			// Project world-scale UVs orthogonally by dominant face axis so textures stay sharp
			auto ProjectUV = [&](const FVector& P) -> FVector2D
			{
				const FVector AbsN = N.GetAbs();
				if (AbsN.Z >= AbsN.X && AbsN.Z >= AbsN.Y)
				{
					return FVector2D(static_cast<float>(P.X) * InvTile, static_cast<float>(P.Y) * InvTile);
				}
				if (AbsN.X >= AbsN.Y)
				{
					return FVector2D(static_cast<float>(P.Y) * InvTile, static_cast<float>(P.Z) * InvTile);
				}
				return FVector2D(static_cast<float>(P.X) * InvTile, static_cast<float>(P.Z) * InvTile);
			};

			Out.UVs.Add(ProjectUV(A));
			Out.UVs.Add(ProjectUV(B));
			Out.UVs.Add(ProjectUV(C));
			Out.UVs.Add(ProjectUV(D));
		};

		const FLinearColor TopColor = VertexAOColor;
		const FLinearColor SideColor = VertexAOColor * FLinearColor(0.86f, 0.88f, 0.90f, 1.0f);
		const FLinearColor BottomColor = VertexAOColor * FLinearColor(0.72f, 0.74f, 0.78f, 1.0f);

		// +Z Top
		AddQuad(FVector(MinP.X, MinP.Y, MaxP.Z), FVector(MaxP.X, MinP.Y, MaxP.Z), FVector(MaxP.X, MaxP.Y, MaxP.Z), FVector(MinP.X, MaxP.Y, MaxP.Z), FVector::UpVector, TopColor);
		// -Z Bottom
		AddQuad(FVector(MinP.X, MaxP.Y, MinP.Z), FVector(MaxP.X, MaxP.Y, MinP.Z), FVector(MaxP.X, MinP.Y, MinP.Z), FVector(MinP.X, MinP.Y, MinP.Z), FVector::DownVector, BottomColor);
		// +X Front
		AddQuad(FVector(MaxP.X, MinP.Y, MinP.Z), FVector(MaxP.X, MaxP.Y, MinP.Z), FVector(MaxP.X, MaxP.Y, MaxP.Z), FVector(MaxP.X, MinP.Y, MaxP.Z), FVector::ForwardVector, SideColor);
		// -X Back
		AddQuad(FVector(MinP.X, MaxP.Y, MinP.Z), FVector(MinP.X, MinP.Y, MinP.Z), FVector(MinP.X, MinP.Y, MaxP.Z), FVector(MinP.X, MaxP.Y, MaxP.Z), FVector::BackwardVector, SideColor);
		// +Y Right
		AddQuad(FVector(MaxP.X, MaxP.Y, MinP.Z), FVector(MinP.X, MaxP.Y, MinP.Z), FVector(MinP.X, MaxP.Y, MaxP.Z), FVector(MaxP.X, MaxP.Y, MaxP.Z), FVector::RightVector, SideColor);
		// -Y Left
		AddQuad(FVector(MinP.X, MinP.Y, MinP.Z), FVector(MaxP.X, MinP.Y, MinP.Z), FVector(MaxP.X, MinP.Y, MaxP.Z), FVector(MinP.X, MinP.Y, MaxP.Z), FVector::LeftVector, SideColor);
	}

	void FinalizeProcMeshSection(
		UProceduralMeshComponent* TargetMesh,
		FProcMeshBuffers& Buffers,
		bool bCreateCollision,
		UMaterialInterface* Material)
	{
		if (!TargetMesh || Buffers.Vertices.Num() == 0)
		{
			return;
		}

		TArray<FVector> ComputedNormals;
		TArray<FProcMeshTangent> Tangents;
		UKismetProceduralMeshLibrary::CalculateTangentsForMesh(Buffers.Vertices, Buffers.Triangles, Buffers.UVs, ComputedNormals, Tangents);

		const TArray<FVector>& FinalNormals = (ComputedNormals.Num() == Buffers.Vertices.Num()) ? ComputedNormals : Buffers.Normals;
		TargetMesh->ClearAllMeshSections();
		TargetMesh->CreateMeshSection_LinearColor(
			0,
			Buffers.Vertices,
			Buffers.Triangles,
			FinalNormals,
			Buffers.UVs,
			Buffers.Colors,
			Tangents,
			bCreateCollision);

		if (Material)
		{
			TargetMesh->SetMaterial(0, Material);
		}
	}
}

void FKairoProceduralMeshLib::BuildBeveledSlabMesh(
	UProceduralMeshComponent* TargetMesh,
	const FVector& HalfExtents,
	float BevelSize,
	float WorldUnitsPerTile,
	bool bCreateCollision,
	UMaterialInterface* Material)
{
	if (!TargetMesh)
	{
		return;
	}

	const FVector SafeHalf = HalfExtents.ComponentMax(FVector(12.0, 12.0, 6.0));
	const double Trim = FMath::Clamp(static_cast<double>(BevelSize), 2.0, FMath::Min(SafeHalf.X, FMath::Min(SafeHalf.Y, SafeHalf.Z)) * 0.35);

	FProcMeshBuffers Buffers;
	// Main structural core + upper/lower architectural step plates for true chamfered slab silhouette
	AppendOrientedBoxWithWorldUV(Buffers, FVector::ZeroVector, FVector(SafeHalf.X, SafeHalf.Y, FMath::Max(4.0, SafeHalf.Z - Trim * 0.5)), WorldUnitsPerTile, FLinearColor(0.95f, 0.95f, 0.96f, 1.0f));
	AppendOrientedBoxWithWorldUV(Buffers, FVector(0.0, 0.0, SafeHalf.Z - Trim * 0.35), FVector(SafeHalf.X - Trim, SafeHalf.Y - Trim, Trim * 0.35), WorldUnitsPerTile, FLinearColor::White);
	AppendOrientedBoxWithWorldUV(Buffers, FVector(0.0, 0.0, -(SafeHalf.Z - Trim * 0.35)), FVector(SafeHalf.X - Trim, SafeHalf.Y - Trim, Trim * 0.35), WorldUnitsPerTile, FLinearColor(0.78f, 0.80f, 0.84f, 1.0f));

	FinalizeProcMeshSection(TargetMesh, Buffers, bCreateCollision, Material);
}

void FKairoProceduralMeshLib::BuildIBeamGirderMesh(
	UProceduralMeshComponent* TargetMesh,
	const FVector& HalfExtents,
	float WorldUnitsPerTile,
	bool bCreateCollision,
	UMaterialInterface* Material)
{
	if (!TargetMesh)
	{
		return;
	}

	const FVector SafeHalf = HalfExtents.ComponentMax(FVector(25.0, 12.0, 12.0));
	const double FlangeThickness = FMath::Max(4.0, SafeHalf.Z * 0.24);
	const double WebHalfY = FMath::Max(3.0, SafeHalf.Y * 0.32);

	FProcMeshBuffers Buffers;
	// Top flange
	AppendOrientedBoxWithWorldUV(Buffers, FVector(0.0, 0.0, SafeHalf.Z - FlangeThickness), FVector(SafeHalf.X, SafeHalf.Y, FlangeThickness), WorldUnitsPerTile, FLinearColor::White);
	// Bottom flange
	AppendOrientedBoxWithWorldUV(Buffers, FVector(0.0, 0.0, -(SafeHalf.Z - FlangeThickness)), FVector(SafeHalf.X, SafeHalf.Y, FlangeThickness), WorldUnitsPerTile, FLinearColor(0.84f, 0.86f, 0.90f, 1.0f));
	// Recessed structural web
	AppendOrientedBoxWithWorldUV(Buffers, FVector::ZeroVector, FVector(SafeHalf.X * 0.98, WebHalfY, FMath::Max(4.0, SafeHalf.Z - FlangeThickness * 1.8)), WorldUnitsPerTile, FLinearColor(0.75f, 0.78f, 0.82f, 1.0f));

	// Cross-stiffener vertical gusset ribs along span
	const double RibThicknessX = FMath::Clamp(SafeHalf.X * 0.04, 4.0, 16.0);
	for (int32 Rib = -1; Rib <= 1; ++Rib)
	{
		const double RibX = static_cast<double>(Rib) * SafeHalf.X * 0.65;
		AppendOrientedBoxWithWorldUV(Buffers, FVector(RibX, 0.0, 0.0), FVector(RibThicknessX, SafeHalf.Y * 0.92, FMath::Max(4.0, SafeHalf.Z - FlangeThickness * 1.6)), WorldUnitsPerTile, FLinearColor(0.82f, 0.84f, 0.88f, 1.0f));
	}

	FinalizeProcMeshSection(TargetMesh, Buffers, bCreateCollision, Material);
}

void FKairoProceduralMeshLib::BuildFlutedButtressMesh(
	UProceduralMeshComponent* TargetMesh,
	const FVector& HalfExtents,
	float WorldUnitsPerTile,
	bool bCreateCollision,
	UMaterialInterface* Material)
{
	if (!TargetMesh)
	{
		return;
	}

	const FVector SafeHalf = HalfExtents.ComponentMax(FVector(25.0, 25.0, 80.0));
	FProcMeshBuffers Buffers;

	// Heavy plinth base & capital crown
	const double CapHeightZ = FMath::Min(SafeHalf.Z * 0.14, 45.0);
	AppendOrientedBoxWithWorldUV(Buffers, FVector(0.0, 0.0, -SafeHalf.Z + CapHeightZ), FVector(SafeHalf.X * 1.15, SafeHalf.Y * 1.15, CapHeightZ), WorldUnitsPerTile, FLinearColor(0.78f, 0.80f, 0.84f, 1.0f));
	AppendOrientedBoxWithWorldUV(Buffers, FVector(0.0, 0.0, SafeHalf.Z - CapHeightZ), FVector(SafeHalf.X * 1.12, SafeHalf.Y * 1.12, CapHeightZ), WorldUnitsPerTile, FLinearColor::White);

	// Central core
	AppendOrientedBoxWithWorldUV(Buffers, FVector::ZeroVector, FVector(SafeHalf.X * 0.82, SafeHalf.Y * 0.82, SafeHalf.Z), WorldUnitsPerTile, FLinearColor(0.88f, 0.90f, 0.92f, 1.0f));

	// Fluted vertical concrete ribs
	const double RibOffsetX = SafeHalf.X * 0.72;
	const double RibOffsetY = SafeHalf.Y * 0.72;
	for (int32 Side = -1; Side <= 1; Side += 2)
	{
		AppendOrientedBoxWithWorldUV(Buffers, FVector(static_cast<double>(Side) * RibOffsetX, 0.0, 0.0), FVector(SafeHalf.X * 0.22, SafeHalf.Y * 0.36, SafeHalf.Z * 0.94), WorldUnitsPerTile, FLinearColor(0.94f, 0.96f, 0.98f, 1.0f));
		AppendOrientedBoxWithWorldUV(Buffers, FVector(0.0, static_cast<double>(Side) * RibOffsetY, 0.0), FVector(SafeHalf.X * 0.36, SafeHalf.Y * 0.22, SafeHalf.Z * 0.94), WorldUnitsPerTile, FLinearColor(0.94f, 0.96f, 0.98f, 1.0f));
	}

	FinalizeProcMeshSection(TargetMesh, Buffers, bCreateCollision, Material);
}

void FKairoProceduralMeshLib::BuildOctagonalCollarMesh(
	UProceduralMeshComponent* TargetMesh,
	float InnerRadiusCm,
	float OuterRadiusCm,
	float HeightCm,
	float WorldUnitsPerTile,
	bool bCreateCollision,
	UMaterialInterface* Material)
{
	if (!TargetMesh)
	{
		return;
	}

	const double InnerR = FMath::Max(40.0, static_cast<double>(InnerRadiusCm));
	const double OuterR = FMath::Max(InnerR + 25.0, static_cast<double>(OuterRadiusCm));
	const double HalfZ = FMath::Max(8.0, static_cast<double>(HeightCm) * 0.5);
	const double RingMidR = (InnerR + OuterR) * 0.5;
	const double RingThick = (OuterR - InnerR) * 0.5;

	FProcMeshBuffers Buffers;
	constexpr int32 Segments = 8;
	for (int32 Seg = 0; Seg < Segments; ++Seg)
	{
		const double Angle = (static_cast<double>(Seg) / static_cast<double>(Segments)) * UE_TWO_PI;
		const double SegChordHalf = (RingMidR * UE_PI / static_cast<double>(Segments)) * 1.08;
		const FVector SegCenter(FMath::Cos(Angle) * RingMidR, FMath::Sin(Angle) * RingMidR, 0.0);

		const int32 StartVert = Buffers.Vertices.Num();
		AppendOrientedBoxWithWorldUV(Buffers, FVector::ZeroVector, FVector(RingThick, SegChordHalf, HalfZ), WorldUnitsPerTile, FLinearColor::White);

		const FRotator SegRot(0.0f, static_cast<float>(FMath::RadiansToDegrees(Angle)), 0.0f);
		const FTransform SegXform(SegRot, SegCenter);
		for (int32 VIdx = StartVert; VIdx < Buffers.Vertices.Num(); ++VIdx)
		{
			Buffers.Vertices[VIdx] = SegXform.TransformPosition(Buffers.Vertices[VIdx]);
			Buffers.Normals[VIdx] = SegXform.TransformVectorNoScale(Buffers.Normals[VIdx]);
		}
	}

	FinalizeProcMeshSection(TargetMesh, Buffers, bCreateCollision, Material);
}
