// Copyright KAIROSTASIS Studio. All Rights Reserved.

#include "Core/KairoDataAssets.h"

FPrimaryAssetId UKairoSuitModuleDataAsset::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(FPrimaryAssetType(TEXT("KairoSuitModule")), ModuleId);
}

FPrimaryAssetId UKairoAmberMomentDataAsset::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(FPrimaryAssetType(TEXT("KairoAmberMoment")), MomentId);
}
