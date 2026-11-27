// Copyright KAIROSTASIS Studio. All Rights Reserved.

#include "Core/KairoGameInstance.h"
#include "Core/KairoDataAssets.h"
#include "Core/KairoSaveGame.h"
#include "KAIROSTASIS.h"
#include "Engine/AssetManager.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"

void UKairoGameInstance::Init()
{
	Super::Init();
	LoadProgressionFromSlot();
	ApplyGraphicsCVars(ActiveGraphicsProfile);
	UE_LOG(LogKAIROSTASIS, Log, TEXT("UKairoGameInstance initialized. Map=%d Profile=%d Archived=%d"),
		static_cast<int32>(ActiveMapId),
		static_cast<int32>(ActiveGraphicsProfile),
		ExtractedMoments.Num());
}

void UKairoGameInstance::Shutdown()
{
	if (ActiveModuleLoadHandle.IsValid())
	{
		ActiveModuleLoadHandle->CancelHandle();
		ActiveModuleLoadHandle.Reset();
	}
	Super::Shutdown();
}

void UKairoGameInstance::SetActiveMapId(EKairoMapId InMapId)
{
	ActiveMapId = InMapId;
}

void UKairoGameInstance::SetGraphicsProfile(EKairoGraphicsProfile InProfile)
{
	ActiveGraphicsProfile = InProfile;
	ApplyGraphicsCVars(InProfile);
	OnGraphicsProfileChanged.Broadcast(ActiveGraphicsProfile);
	SaveProgressionToSlot();
}

void UKairoGameInstance::ApplyGraphicsCVars(EKairoGraphicsProfile Profile)
{
	IConsoleManager& ConsoleMgr = IConsoleManager::Get();
	auto SetIntCVar = [&ConsoleMgr](const TCHAR* Name, int32 Value)
	{
		if (IConsoleVariable* CVar = ConsoleMgr.FindConsoleVariable(Name))
		{
			CVar->Set(Value, ECVF_SetByCode);
		}
	};

	if (Profile == EKairoGraphicsProfile::LumenHigh)
	{
		SetIntCVar(TEXT("r.DynamicGlobalIllumination.Method"), 1);
		SetIntCVar(TEXT("r.Lumen.HardwareRayTracing"), 1);
		SetIntCVar(TEXT("r.MegaLights.Allowed"), 1);
		SetIntCVar(TEXT("r.Shadow.Virtual.Enable"), 1);
		SetIntCVar(TEXT("r.DepthOfFieldQuality"), 4);
	}
	else
	{
		// Lumen Lite profile tuned for 60+ FPS performance
		SetIntCVar(TEXT("r.DynamicGlobalIllumination.Method"), 1);
		SetIntCVar(TEXT("r.Lumen.HardwareRayTracing"), 0);
		SetIntCVar(TEXT("r.MegaLights.Allowed"), 0);
		SetIntCVar(TEXT("r.DepthOfFieldQuality"), 2);
	}
}

void UKairoGameInstance::RecordExtractedAmberMoment(const FAmberMomentRecord& InRecord)
{
	const bool bAlreadyRecorded = ExtractedMoments.ContainsByPredicate([&InRecord](const FAmberMomentRecord& Existing)
	{
		return Existing.MomentId == InRecord.MomentId;
	});

	if (!bAlreadyRecorded)
	{
		ExtractedMoments.Add(InRecord);
		SuitUpgrades.RewindBufferCapacitySnapshots = FMath::Min(1800, SuitUpgrades.RewindBufferCapacitySnapshots + 150);
		SuitUpgrades.ThermalSinkDissipationMultiplier = FMath::Min(2.5f, SuitUpgrades.ThermalSinkDissipationMultiplier + 0.15f);
		if (ExtractedMoments.Num() >= 1)
		{
			SuitUpgrades.bDualBeamStasisUnlocked = true;
		}
		OnSuitUpgradesChanged.Broadcast(SuitUpgrades);
	}

	OnAmberInventoryChanged.Broadcast(ExtractedMoments.Num());
	SaveProgressionToSlot();
}

void UKairoGameInstance::RequestAsyncSuitModuleInstall(const FSoftObjectPath& ModuleAssetPath)
{
	if (!ModuleAssetPath.IsValid() || !UAssetManager::IsInitialized())
	{
		return;
	}

	if (ActiveModuleLoadHandle.IsValid())
	{
		ActiveModuleLoadHandle->CancelHandle();
		ActiveModuleLoadHandle.Reset();
	}

	FStreamableManager& Streamable = UAssetManager::GetStreamableManager();
	ActiveModuleLoadHandle = Streamable.RequestAsyncLoad(
		ModuleAssetPath,
		FStreamableDelegate::CreateUObject(this, &UKairoGameInstance::OnSuitModuleAsyncLoaded, ModuleAssetPath));
}

void UKairoGameInstance::OnSuitModuleAsyncLoaded(FSoftObjectPath LoadedPath)
{
	if (const UKairoSuitModuleDataAsset* LoadedAsset = Cast<UKairoSuitModuleDataAsset>(LoadedPath.ResolveObject()))
	{
		ApplySuitModuleData(LoadedAsset);
	}
}

void UKairoGameInstance::ApplySuitModuleData(const UKairoSuitModuleDataAsset* ModuleData)
{
	if (!ModuleData)
	{
		return;
	}

	SuitUpgrades.RewindBufferCapacitySnapshots = FMath::Clamp(
		SuitUpgrades.RewindBufferCapacitySnapshots + ModuleData->RewindBufferBonusSnapshots,
		600,
		2400);
	SuitUpgrades.ThermalSinkDissipationMultiplier = FMath::Clamp(
		SuitUpgrades.ThermalSinkDissipationMultiplier + ModuleData->ThermalDissipationBonus,
		1.0f,
		3.0f);
	if (ModuleData->bEnablesDualBeamStasis)
	{
		SuitUpgrades.bDualBeamStasisUnlocked = true;
	}

	OnSuitUpgradesChanged.Broadcast(SuitUpgrades);
	SaveProgressionToSlot();
}

void UKairoGameInstance::InstallRuntimeSuitUpgrade(int32 RewindBufferBonus, float ThermalDissipationBonus, float HarmonicRadiusBonusCm, bool bUnlockDualBeam)
{
	SuitUpgrades.RewindBufferCapacitySnapshots = FMath::Clamp(
		SuitUpgrades.RewindBufferCapacitySnapshots + RewindBufferBonus,
		600,
		2400);
	SuitUpgrades.ThermalSinkDissipationMultiplier = FMath::Clamp(
		SuitUpgrades.ThermalSinkDissipationMultiplier + ThermalDissipationBonus,
		1.0f,
		3.0f);
	SuitUpgrades.HarmonicBubbleRadiusCm = FMath::Clamp(
		SuitUpgrades.HarmonicBubbleRadiusCm + HarmonicRadiusBonusCm,
		600.0f,
		1100.0f);
	if (bUnlockDualBeam)
	{
		SuitUpgrades.bDualBeamStasisUnlocked = true;
	}

	OnSuitUpgradesChanged.Broadcast(SuitUpgrades);
	SaveProgressionToSlot();
}

void UKairoGameInstance::RecordRunOutcome(bool bSucceeded, float ExtractionTimeSeconds, int32 SheltersCompromisedThisRun)
{
	TotalSurfaceSheltersDestabilized += FMath::Max(0, SheltersCompromisedThisRun);
	if (bSucceeded)
	{
		CompletedRunCount++;
		if (BestExtractionTimeSeconds <= 0.0f || ExtractionTimeSeconds < BestExtractionTimeSeconds)
		{
			BestExtractionTimeSeconds = ExtractionTimeSeconds;
		}
	}
	SaveProgressionToSlot();
}

bool UKairoGameInstance::SaveProgressionToSlot(const FString& SlotName)
{
	UKairoSaveGame* SaveObj = Cast<UKairoSaveGame>(UGameplayStatics::CreateSaveGameObject(UKairoSaveGame::StaticClass()));
	if (!SaveObj)
	{
		return false;
	}

	SaveObj->SavedSuitUpgrades = SuitUpgrades;
	SaveObj->SavedExtractedMoments = ExtractedMoments;
	SaveObj->SavedGraphicsProfile = ActiveGraphicsProfile;
	SaveObj->TotalSurfaceSheltersDestabilized = TotalSurfaceSheltersDestabilized;
	SaveObj->CompletedRunCount = CompletedRunCount;
	SaveObj->BestExtractionTimeSeconds = BestExtractionTimeSeconds;

	return UGameplayStatics::SaveGameToSlot(SaveObj, SlotName, 0);
}

bool UKairoGameInstance::LoadProgressionFromSlot(const FString& SlotName)
{
	if (!UGameplayStatics::DoesSaveGameExist(SlotName, 0))
	{
		return false;
	}

	const UKairoSaveGame* LoadedObj = Cast<UKairoSaveGame>(UGameplayStatics::LoadGameFromSlot(SlotName, 0));
	if (!LoadedObj)
	{
		return false;
	}

	SuitUpgrades = LoadedObj->SavedSuitUpgrades;
	ExtractedMoments = LoadedObj->SavedExtractedMoments;
	ActiveGraphicsProfile = LoadedObj->SavedGraphicsProfile;
	TotalSurfaceSheltersDestabilized = LoadedObj->TotalSurfaceSheltersDestabilized;
	CompletedRunCount = LoadedObj->CompletedRunCount;
	BestExtractionTimeSeconds = LoadedObj->BestExtractionTimeSeconds;
	return true;
}
