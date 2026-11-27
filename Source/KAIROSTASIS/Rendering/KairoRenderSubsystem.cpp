// Copyright KAIROSTASIS Studio. All Rights Reserved.

#include "Rendering/KairoRenderSubsystem.h"
#include "Character/NullWalkerCharacter.h"
#include "Character/PhaseResonatorComponent.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"

void UKairoRenderSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	CreateRuntimeTemporalMPC();
}

void UKairoRenderSubsystem::Deinitialize()
{
	TemporalMPC = nullptr;
	GlobalPostProcessVolume = nullptr;
	Super::Deinitialize();
}

TStatId UKairoRenderSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UKairoRenderSubsystem, STATGROUP_Tickables);
}

void UKairoRenderSubsystem::EnsureVisualPipelineInitialized()
{
	if (!TemporalMPC)
	{
		CreateRuntimeTemporalMPC();
	}
	EnsureGlobalPostProcessVolume();
}

void UKairoRenderSubsystem::CreateRuntimeTemporalMPC()
{
	TemporalMPC = NewObject<UMaterialParameterCollection>(this, TEXT("MPC_KairoTemporal"));
	if (!TemporalMPC)
	{
		return;
	}
	TemporalMPC->StateId = FGuid::NewGuid();

	auto AddScalar = [this](const TCHAR* Name, float DefaultVal)
	{
		FCollectionScalarParameter Param;
		Param.ParameterName = FName(Name);
		Param.DefaultValue = DefaultVal;
		Param.Id = FGuid::NewGuid();
		TemporalMPC->ScalarParameters.Add(Param);
	};

	auto AddVector = [this](const TCHAR* Name, const FLinearColor& DefaultVal)
	{
		FCollectionVectorParameter Param;
		Param.ParameterName = FName(Name);
		Param.DefaultValue = DefaultVal;
		Param.Id = FGuid::NewGuid();
		TemporalMPC->VectorParameters.Add(Param);
	};

	AddScalar(TEXT("VisorCondensation"), 0.0f);
	AddScalar(TEXT("SuitHeatShimmer"), 0.0f);
	AddScalar(TEXT("ActiveLocalTimeScale"), 1.0f);
	AddScalar(TEXT("ActiveDistortionRadius"), 0.0f);
	AddScalar(TEXT("AccumulationDoFFocalDistance"), 1200.0f);
	AddVector(TEXT("ActiveDistortionCenter"), FLinearColor::Black);
}

void UKairoRenderSubsystem::EnsureGlobalPostProcessVolume()
{
	if (IsValid(GlobalPostProcessVolume))
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World || !World->IsGameWorld())
	{
		return;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	GlobalPostProcessVolume = World->SpawnActor<APostProcessVolume>(APostProcessVolume::StaticClass(), FTransform::Identity, Params);
	if (!GlobalPostProcessVolume)
	{
		return;
	}

	GlobalPostProcessVolume->bUnbound = true;
	FPostProcessSettings& PP = GlobalPostProcessVolume->Settings;
	PP.bOverride_AutoExposureMinBrightness = true;
	PP.AutoExposureMinBrightness = 0.08f;
	PP.bOverride_AutoExposureMaxBrightness = true;
	PP.AutoExposureMaxBrightness = 4.5f;
	PP.bOverride_BloomIntensity = true;
	PP.BloomIntensity = 0.65f;
	PP.bOverride_DepthOfFieldFocalDistance = true;
	PP.DepthOfFieldFocalDistance = 1200.0f;
	PP.bOverride_DepthOfFieldFstop = true;
	PP.DepthOfFieldFstop = 4.0f;
	PP.bOverride_SceneFringeIntensity = true;
	PP.SceneFringeIntensity = 0.25f;
	PP.bOverride_VignetteIntensity = true;
	PP.VignetteIntensity = 0.32f;
}

void UKairoRenderSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UWorld* World = GetWorld();
	if (!World || !World->IsGameWorld())
	{
		return;
	}

	EnsureVisualPipelineInitialized();

	ANullWalkerCharacter* Walker = nullptr;
	for (TActorIterator<ANullWalkerCharacter> It(World); It; ++It)
	{
		if (IsValid(*It))
		{
			Walker = *It;
			break;
		}
	}

	if (!Walker)
	{
		return;
	}

	const float LocalScale = Walker->GetCurrentLocalTimeScale();
	const float SealDamageAlpha = 1.0f - (Walker->GetSuitSealIntegrity() / 100.0f);
	float HeatAlpha = 0.0f;
	FVector BeamCenter = Walker->GetActorLocation();
	float BeamRadius = 0.0f;

	if (const UPhaseResonatorComponent* Resonator = Walker->GetPhaseResonator())
	{
		HeatAlpha = Resonator->GetThermalLoad() / 100.0f;
		if (Resonator->HasActiveBeamImpact())
		{
			BeamCenter = Resonator->GetLastBeamImpactPoint();
			BeamRadius = 240.0f;
		}
	}

	const float TargetCondensation = FMath::Clamp(HeatAlpha * 0.65f + SealDamageAlpha * 0.55f, 0.0f, 1.0f);
	CurrentVisorCondensation = FMath::FInterpTo(CurrentVisorCondensation, TargetCondensation, DeltaTime, 3.0f);

	const float ShearMagnitude = FMath::Clamp(FMath::Abs(FMath::LogX(10.0f, FMath::Max(0.001f, FMath::Abs(LocalScale)))) / 4.0f, 0.0f, 1.0f);
	CurrentChromaticAberration = FMath::FInterpTo(CurrentChromaticAberration, 0.2f + ShearMagnitude * 2.2f + SealDamageAlpha * 1.5f, DeltaTime, 6.0f);

	if (TemporalMPC)
	{
		if (UMaterialParameterCollectionInstance* MPCInst = World->GetParameterCollectionInstance(TemporalMPC))
		{
			MPCInst->SetScalarParameterValue(FName(TEXT("VisorCondensation")), CurrentVisorCondensation);
			MPCInst->SetScalarParameterValue(FName(TEXT("SuitHeatShimmer")), HeatAlpha);
			MPCInst->SetScalarParameterValue(FName(TEXT("ActiveLocalTimeScale")), LocalScale);
			MPCInst->SetScalarParameterValue(FName(TEXT("ActiveDistortionRadius")), BeamRadius);
			MPCInst->SetScalarParameterValue(FName(TEXT("AccumulationDoFFocalDistance")), 1200.0f);
			MPCInst->SetVectorParameterValue(FName(TEXT("ActiveDistortionCenter")), FLinearColor(static_cast<float>(BeamCenter.X), static_cast<float>(BeamCenter.Y), static_cast<float>(BeamCenter.Z), 1.0f));
		}
	}

	if (IsValid(GlobalPostProcessVolume))
	{
		GlobalPostProcessVolume->Settings.SceneFringeIntensity = CurrentChromaticAberration;
		GlobalPostProcessVolume->Settings.VignetteIntensity = 0.30f + SealDamageAlpha * 0.45f;
	}
}
