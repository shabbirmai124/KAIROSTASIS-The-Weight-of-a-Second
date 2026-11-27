// Copyright KAIROSTASIS Studio. All Rights Reserved.

#include "Rendering/KairoMaterialFactory.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"

#if WITH_EDITORONLY_DATA
#include "Materials/MaterialExpressionAppendVector.h"
#include "Materials/MaterialExpressionConstant.h"
#include "Materials/MaterialExpressionConstant3Vector.h"
#include "Materials/MaterialExpressionFresnel.h"
#include "Materials/MaterialExpressionLinearInterpolate.h"
#include "Materials/MaterialExpressionMultiply.h"
#include "Materials/MaterialExpressionScalarParameter.h"
#include "Materials/MaterialExpressionTextureCoordinate.h"
#include "Materials/MaterialExpressionTextureSample.h"
#include "Materials/MaterialExpressionVectorParameter.h"
#endif

namespace
{
	TMap<uint32, TWeakObjectPtr<UMaterial>>& GetCachedMasterMaterialMap()
	{
		static TMap<uint32, TWeakObjectPtr<UMaterial>> MasterCache;
		return MasterCache;
	}

	uint32 MakeMaterialCacheKey(EKairoSurfaceKind SurfaceKind, bool bEmissiveAccent, bool bTranslucentShell = false)
	{
		return (static_cast<uint32>(SurfaceKind) << 2) | (bEmissiveAccent ? 2u : 0u) | (bTranslucentShell ? 1u : 0u);
	}

#if WITH_EDITORONLY_DATA
	void ConnectSampleChannel(
		FExpressionInput& TargetInput,
		UMaterialExpressionTextureSample* SampleExpr,
		bool bExpectR,
		bool bExpectG,
		bool bExpectB,
		int32 FallbackOutputIndex)
	{
		if (!SampleExpr)
		{
			return;
		}

		const TArray<FExpressionOutput>& Outputs = SampleExpr->GetOutputs();
		for (int32 OutputIdx = 0; OutputIdx < Outputs.Num(); ++OutputIdx)
		{
			const FExpressionOutput& OutPin = Outputs[OutputIdx];
			if (OutPin.Mask != 0 &&
				(OutPin.MaskR != 0) == bExpectR &&
				(OutPin.MaskG != 0) == bExpectG &&
				(OutPin.MaskB != 0) == bExpectB &&
				OutPin.MaskA == 0)
			{
				TargetInput.Connect(OutputIdx, SampleExpr);
				return;
			}
		}

		const int32 SafeFallback = (Outputs.IsValidIndex(FallbackOutputIndex)) ? FallbackOutputIndex : 0;
		TargetInput.Connect(SafeFallback, SampleExpr);
	}
#endif

	UMaterial* BuildTranslucentFresnelShellMaster(UObject* Outer)
	{
		const uint32 CacheKey = MakeMaterialCacheKey(EKairoSurfaceKind::StasisFrost, true, true);
		if (TWeakObjectPtr<UMaterial>* ExistingPtr = GetCachedMasterMaterialMap().Find(CacheKey))
		{
			if (ExistingPtr->IsValid())
			{
				return ExistingPtr->Get();
			}
		}

#if WITH_EDITORONLY_DATA
		(void)Outer;
		UMaterial* Mat = NewObject<UMaterial>(GetTransientPackage());
		if (!Mat)
		{
			return UMaterial::GetDefaultMaterial(MD_Surface);
		}
		UMaterialEditorOnlyData* EditorData = Mat->GetEditorOnlyData();
		if (!EditorData)
		{
			return UMaterial::GetDefaultMaterial(MD_Surface);
		}
		Mat->AddToRoot();
		Mat->BlendMode = BLEND_Translucent;
		Mat->TwoSided = true;

		UMaterialExpressionVectorParameter* ColorParam = NewObject<UMaterialExpressionVectorParameter>(Mat);
		ColorParam->ParameterName = FName(TEXT("FieldColor"));
		ColorParam->DefaultValue = FLinearColor(0.2f, 0.92f, 1.0f);
		EditorData->ExpressionCollection.AddExpression(ColorParam);

		UMaterialExpressionScalarParameter* OpacityParam = NewObject<UMaterialExpressionScalarParameter>(Mat);
		OpacityParam->ParameterName = FName(TEXT("OpacityScale"));
		OpacityParam->DefaultValue = 0.45f;
		EditorData->ExpressionCollection.AddExpression(OpacityParam);

		UMaterialExpressionScalarParameter* ExpParam = NewObject<UMaterialExpressionScalarParameter>(Mat);
		ExpParam->ParameterName = FName(TEXT("RimExponent"));
		ExpParam->DefaultValue = 2.4f;
		EditorData->ExpressionCollection.AddExpression(ExpParam);

		UMaterialExpressionFresnel* Fresnel = NewObject<UMaterialExpressionFresnel>(Mat);
		Fresnel->Exponent = 2.4f;
		Fresnel->BaseReflectFraction = 0.08f;
		Fresnel->ExponentIn.Connect(0, ExpParam);
		EditorData->ExpressionCollection.AddExpression(Fresnel);

		UMaterialExpressionMultiply* EmissiveRim = NewObject<UMaterialExpressionMultiply>(Mat);
		EmissiveRim->A.Connect(0, ColorParam);
		EmissiveRim->B.Connect(0, Fresnel);
		EditorData->ExpressionCollection.AddExpression(EmissiveRim);

		UMaterialExpressionMultiply* OpacityEdge = NewObject<UMaterialExpressionMultiply>(Mat);
		OpacityEdge->A.Connect(0, Fresnel);
		OpacityEdge->B.Connect(0, OpacityParam);
		EditorData->ExpressionCollection.AddExpression(OpacityEdge);

		EditorData->BaseColor.Connect(0, ColorParam);
		EditorData->EmissiveColor.Connect(0, EmissiveRim);
		EditorData->Opacity.Connect(0, OpacityEdge);

		Mat->PostEditChange();
		Mat->ForceRecompileForRendering();
		GetCachedMasterMaterialMap().Add(CacheKey, Mat);
		return Mat;
#else
		(void)Outer;
		if (UMaterialInterface* FallbackBasicMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
		{
			if (UMaterial* ResolvedMat = FallbackBasicMat->GetMaterial())
			{
				return ResolvedMat;
			}
		}
		return UMaterial::GetDefaultMaterial(MD_Surface);
#endif
	}

	UMaterial* BuildProceduralMasterMaterial(UObject* Outer, EKairoSurfaceKind SurfaceKind, const FKairoPBRTextureSet& Textures, const FKairoPBRTextureSet& RustTextures, bool bEmissiveAccent)
	{
		const uint32 CacheKey = MakeMaterialCacheKey(SurfaceKind, bEmissiveAccent, false);
		if (TWeakObjectPtr<UMaterial>* ExistingPtr = GetCachedMasterMaterialMap().Find(CacheKey))
		{
			if (ExistingPtr->IsValid())
			{
				return ExistingPtr->Get();
			}
		}

#if WITH_EDITORONLY_DATA
		(void)Outer;
		UMaterial* Mat = NewObject<UMaterial>(GetTransientPackage());
		if (!Mat)
		{
			return UMaterial::GetDefaultMaterial(MD_Surface);
		}
		UMaterialEditorOnlyData* EditorData = Mat->GetEditorOnlyData();
		if (!EditorData)
		{
			return UMaterial::GetDefaultMaterial(MD_Surface);
		}
		Mat->AddToRoot();

		UMaterialExpressionVectorParameter* TintParam = NewObject<UMaterialExpressionVectorParameter>(Mat);
		TintParam->ParameterName = FName(TEXT("TintColor"));
		TintParam->DefaultValue = FLinearColor::White;
		EditorData->ExpressionCollection.AddExpression(TintParam);

		UMaterialExpressionScalarParameter* RustParam = NewObject<UMaterialExpressionScalarParameter>(Mat);
		RustParam->ParameterName = FName(TEXT("RustProgress"));
		RustParam->DefaultValue = 0.0f;
		EditorData->ExpressionCollection.AddExpression(RustParam);

		UMaterialExpressionScalarParameter* StasisParam = NewObject<UMaterialExpressionScalarParameter>(Mat);
		StasisParam->ParameterName = FName(TEXT("StasisFrost"));
		StasisParam->DefaultValue = 0.0f;
		EditorData->ExpressionCollection.AddExpression(StasisParam);

		UMaterialExpressionScalarParameter* DistortionParam = NewObject<UMaterialExpressionScalarParameter>(Mat);
		DistortionParam->ParameterName = FName(TEXT("ChronoDistortion"));
		DistortionParam->DefaultValue = 0.0f;
		EditorData->ExpressionCollection.AddExpression(DistortionParam);

		UMaterialExpressionScalarParameter* UVScaleUParam = NewObject<UMaterialExpressionScalarParameter>(Mat);
		UVScaleUParam->ParameterName = FName(TEXT("UVScaleU"));
		UVScaleUParam->DefaultValue = 1.0f;
		EditorData->ExpressionCollection.AddExpression(UVScaleUParam);

		UMaterialExpressionScalarParameter* UVScaleVParam = NewObject<UMaterialExpressionScalarParameter>(Mat);
		UVScaleVParam->ParameterName = FName(TEXT("UVScaleV"));
		UVScaleVParam->DefaultValue = 1.0f;
		EditorData->ExpressionCollection.AddExpression(UVScaleVParam);

		UMaterialExpressionAppendVector* UVScaleVec = NewObject<UMaterialExpressionAppendVector>(Mat);
		UVScaleVec->A.Connect(0, UVScaleUParam);
		UVScaleVec->B.Connect(0, UVScaleVParam);
		EditorData->ExpressionCollection.AddExpression(UVScaleVec);

		UMaterialExpressionTextureCoordinate* TexCoord = NewObject<UMaterialExpressionTextureCoordinate>(Mat);
		EditorData->ExpressionCollection.AddExpression(TexCoord);

		UMaterialExpressionMultiply* ScaledUV = NewObject<UMaterialExpressionMultiply>(Mat);
		ScaledUV->A.Connect(0, TexCoord);
		ScaledUV->B.Connect(0, UVScaleVec);
		EditorData->ExpressionCollection.AddExpression(ScaledUV);

		UMaterialExpressionConstant3Vector* FrostColorConst = NewObject<UMaterialExpressionConstant3Vector>(Mat);
		FrostColorConst->Constant = FLinearColor(0.22f, 0.85f, 1.0f);
		EditorData->ExpressionCollection.AddExpression(FrostColorConst);

		UMaterialExpression* FinalBaseExpr = TintParam;
		if (Textures.BaseColor && RustTextures.BaseColor)
		{
			UMaterialExpressionTextureSample* BaseSample = NewObject<UMaterialExpressionTextureSample>(Mat);
			BaseSample->Texture = Textures.BaseColor;
			BaseSample->SamplerType = SAMPLERTYPE_Color;
			BaseSample->Coordinates.Connect(0, ScaledUV);
			EditorData->ExpressionCollection.AddExpression(BaseSample);

			UMaterialExpressionMultiply* TintedBase = NewObject<UMaterialExpressionMultiply>(Mat);
			TintedBase->A.Connect(0, BaseSample);
			TintedBase->B.Connect(0, TintParam);
			EditorData->ExpressionCollection.AddExpression(TintedBase);

			UMaterialExpressionTextureSample* RustSample = NewObject<UMaterialExpressionTextureSample>(Mat);
			RustSample->Texture = RustTextures.BaseColor;
			RustSample->SamplerType = SAMPLERTYPE_Color;
			RustSample->Coordinates.Connect(0, ScaledUV);
			EditorData->ExpressionCollection.AddExpression(RustSample);

			UMaterialExpressionLinearInterpolate* BlendRustAlbedo = NewObject<UMaterialExpressionLinearInterpolate>(Mat);
			BlendRustAlbedo->A.Connect(0, TintedBase);
			BlendRustAlbedo->B.Connect(0, RustSample);
			BlendRustAlbedo->Alpha.Connect(0, RustParam);
			EditorData->ExpressionCollection.AddExpression(BlendRustAlbedo);

			UMaterialExpressionLinearInterpolate* BlendFrostAlbedo = NewObject<UMaterialExpressionLinearInterpolate>(Mat);
			BlendFrostAlbedo->A.Connect(0, BlendRustAlbedo);
			BlendFrostAlbedo->B.Connect(0, FrostColorConst);
			BlendFrostAlbedo->Alpha.Connect(0, StasisParam);
			EditorData->ExpressionCollection.AddExpression(BlendFrostAlbedo);

			FinalBaseExpr = BlendFrostAlbedo;
		}
		EditorData->BaseColor.Connect(0, FinalBaseExpr);

		if (Textures.NormalMap)
		{
			UMaterialExpressionTextureSample* NormalSample = NewObject<UMaterialExpressionTextureSample>(Mat);
			NormalSample->Texture = Textures.NormalMap;
			NormalSample->SamplerType = SAMPLERTYPE_Normal;
			NormalSample->Coordinates.Connect(0, ScaledUV);
			EditorData->ExpressionCollection.AddExpression(NormalSample);

			if (RustTextures.NormalMap)
			{
				UMaterialExpressionTextureSample* RustNormalSample = NewObject<UMaterialExpressionTextureSample>(Mat);
				RustNormalSample->Texture = RustTextures.NormalMap;
				RustNormalSample->SamplerType = SAMPLERTYPE_Normal;
				RustNormalSample->Coordinates.Connect(0, ScaledUV);
				EditorData->ExpressionCollection.AddExpression(RustNormalSample);

				UMaterialExpressionLinearInterpolate* BlendNormal = NewObject<UMaterialExpressionLinearInterpolate>(Mat);
				BlendNormal->A.Connect(0, NormalSample);
				BlendNormal->B.Connect(0, RustNormalSample);
				BlendNormal->Alpha.Connect(0, RustParam);
				EditorData->ExpressionCollection.AddExpression(BlendNormal);

				EditorData->Normal.Connect(0, BlendNormal);
			}
			else
			{
				EditorData->Normal.Connect(0, NormalSample);
			}
		}

		if (Textures.PackedORM)
		{
			UMaterialExpressionTextureSample* ORMSample = NewObject<UMaterialExpressionTextureSample>(Mat);
			ORMSample->Texture = Textures.PackedORM;
			ORMSample->SamplerType = SAMPLERTYPE_LinearColor;
			ORMSample->Coordinates.Connect(0, ScaledUV);
			EditorData->ExpressionCollection.AddExpression(ORMSample);

			UMaterialExpressionConstant* IceRoughnessConst = NewObject<UMaterialExpressionConstant>(Mat);
			IceRoughnessConst->R = 0.12f;
			EditorData->ExpressionCollection.AddExpression(IceRoughnessConst);

			UMaterialExpressionLinearInterpolate* StasisRoughnessLerp = NewObject<UMaterialExpressionLinearInterpolate>(Mat);
			ConnectSampleChannel(StasisRoughnessLerp->A, ORMSample, false, true, false, 2);
			StasisRoughnessLerp->B.Connect(0, IceRoughnessConst);
			StasisRoughnessLerp->Alpha.Connect(0, StasisParam);
			EditorData->ExpressionCollection.AddExpression(StasisRoughnessLerp);

			ConnectSampleChannel(EditorData->AmbientOcclusion, ORMSample, true, false, false, 1);
			EditorData->Roughness.Connect(0, StasisRoughnessLerp);
			ConnectSampleChannel(EditorData->Metallic, ORMSample, false, false, true, 3);
		}

		if (bEmissiveAccent)
		{
			EditorData->EmissiveColor.Connect(0, TintParam);
		}
		else
		{
			UMaterialExpressionMultiply* FrostGlow = NewObject<UMaterialExpressionMultiply>(Mat);
			FrostGlow->A.Connect(0, FrostColorConst);
			FrostGlow->B.Connect(0, StasisParam);
			EditorData->ExpressionCollection.AddExpression(FrostGlow);

			UMaterialExpressionMultiply* ChronoGlow = NewObject<UMaterialExpressionMultiply>(Mat);
			ChronoGlow->A.Connect(0, FrostColorConst);
			ChronoGlow->B.Connect(0, DistortionParam);
			EditorData->ExpressionCollection.AddExpression(ChronoGlow);

			UMaterialExpressionLinearInterpolate* CombinedRim = NewObject<UMaterialExpressionLinearInterpolate>(Mat);
			CombinedRim->A.Connect(0, FrostGlow);
			CombinedRim->B.Connect(0, ChronoGlow);
			CombinedRim->ConstAlpha = 0.35f;
			EditorData->ExpressionCollection.AddExpression(CombinedRim);

			EditorData->EmissiveColor.Connect(0, CombinedRim);
		}

		Mat->PostEditChange();
		Mat->ForceRecompileForRendering();
		GetCachedMasterMaterialMap().Add(CacheKey, Mat);
		return Mat;
#else
		(void)Outer;
		(void)Textures;
		(void)RustTextures;
		(void)bEmissiveAccent;
		if (UMaterialInterface* FallbackBasicMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
		{
			if (UMaterial* ResolvedMat = FallbackBasicMat->GetMaterial())
			{
				return ResolvedMat;
			}
		}
		return UMaterial::GetDefaultMaterial(MD_Surface);
#endif
	}
}

UMaterialInstanceDynamic* FKairoMaterialFactory::CreatePBRTemporalSurface(UObject* Outer, EKairoSurfaceKind SurfaceKind, const FLinearColor& TintColor, const FVector2D& UVTiling)
{
	UObject* SafeOuter = Outer ? Outer : GetTransientPackage();
	const uint32 CacheKey = MakeMaterialCacheKey(SurfaceKind, false, false);
	UMaterial* MasterMat = nullptr;
	if (TWeakObjectPtr<UMaterial>* ExistingPtr = GetCachedMasterMaterialMap().Find(CacheKey))
	{
		MasterMat = ExistingPtr->Get();
	}

	if (!MasterMat)
	{
		const FKairoPBRTextureSet BaseSet = FKairoProceduralTextureLib::GenerateSurfaceTextureSet(GetTransientPackage(), SurfaceKind, 1024);
		const FKairoPBRTextureSet RustSet = FKairoProceduralTextureLib::GenerateSurfaceTextureSet(GetTransientPackage(), EKairoSurfaceKind::OxidizedRust, 1024);
		MasterMat = BuildProceduralMasterMaterial(GetTransientPackage(), SurfaceKind, BaseSet, RustSet, false);
	}

	if (!MasterMat)
	{
		return nullptr;
	}

	UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(MasterMat, SafeOuter);
	if (MID)
	{
		MID->SetVectorParameterValue(FName(TEXT("TintColor")), TintColor);
		MID->SetVectorParameterValue(FName(TEXT("Color")), TintColor);
		MID->SetScalarParameterValue(FName(TEXT("RustProgress")), 0.0f);
		MID->SetScalarParameterValue(FName(TEXT("StasisFrost")), 0.0f);
		MID->SetScalarParameterValue(FName(TEXT("ChronoDistortion")), 0.0f);
		MID->SetScalarParameterValue(FName(TEXT("UVScaleU")), static_cast<float>(FMath::Max(0.1, UVTiling.X)));
		MID->SetScalarParameterValue(FName(TEXT("UVScaleV")), static_cast<float>(FMath::Max(0.1, UVTiling.Y)));
	}
	return MID;
}

UMaterialInstanceDynamic* FKairoMaterialFactory::CreateGlassRainMaterial(UObject* Outer)
{
	return CreateEmissiveAccentMaterial(Outer, FLinearColor(0.55f, 0.90f, 1.0f, 1.0f));
}

UMaterialInstanceDynamic* FKairoMaterialFactory::CreateEmissiveAccentMaterial(UObject* Outer, const FLinearColor& EmissiveColor)
{
	UObject* SafeOuter = Outer ? Outer : GetTransientPackage();
	const uint32 CacheKey = MakeMaterialCacheKey(EKairoSurfaceKind::StasisFrost, true, false);
	UMaterial* MasterMat = nullptr;
	if (TWeakObjectPtr<UMaterial>* ExistingPtr = GetCachedMasterMaterialMap().Find(CacheKey))
	{
		MasterMat = ExistingPtr->Get();
	}

	if (!MasterMat)
	{
		const FKairoPBRTextureSet FrostSet = FKairoProceduralTextureLib::GenerateSurfaceTextureSet(GetTransientPackage(), EKairoSurfaceKind::StasisFrost, 64);
		MasterMat = BuildProceduralMasterMaterial(GetTransientPackage(), EKairoSurfaceKind::StasisFrost, FrostSet, FrostSet, true);
	}

	if (!MasterMat)
	{
		return nullptr;
	}

	UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(MasterMat, SafeOuter);
	if (MID)
	{
		MID->SetVectorParameterValue(FName(TEXT("TintColor")), EmissiveColor);
		MID->SetVectorParameterValue(FName(TEXT("Color")), EmissiveColor);
	}
	return MID;
}

UMaterialInstanceDynamic* FKairoMaterialFactory::CreateTemporalFieldShellMaterial(UObject* Outer, const FLinearColor& FieldColor, float OpacityScale, float FresnelExponent)
{
	UObject* SafeOuter = Outer ? Outer : GetTransientPackage();
	UMaterial* MasterMat = BuildTranslucentFresnelShellMaster(GetTransientPackage());
	if (!MasterMat)
	{
		return nullptr;
	}
	UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(MasterMat, SafeOuter);
	if (MID)
	{
		MID->SetVectorParameterValue(FName(TEXT("FieldColor")), FieldColor);
		MID->SetVectorParameterValue(FName(TEXT("Color")), FieldColor);
		MID->SetScalarParameterValue(FName(TEXT("OpacityScale")), FMath::Clamp(OpacityScale, 0.05f, 1.0f));
		MID->SetScalarParameterValue(FName(TEXT("RimExponent")), FMath::Clamp(FresnelExponent, 0.5f, 8.0f));
	}
	return MID;
}
