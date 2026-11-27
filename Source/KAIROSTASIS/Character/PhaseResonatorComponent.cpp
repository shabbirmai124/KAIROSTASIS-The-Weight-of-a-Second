// Copyright KAIROSTASIS Studio. All Rights Reserved.

#include "Character/PhaseResonatorComponent.h"
#include "Environment/SuitModulePickupActor.h"
#include "Environment/SurfaceShelterActor.h"
#include "Rendering/KairoMaterialFactory.h"
#include "Temporal/AmberMomentActor.h"
#include "Temporal/ChronoPhysicsComponent.h"
#include "Temporal/EntropyWorldSubsystem.h"
#include "CollisionQueryParams.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/HitResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

UPhaseResonatorComponent::UPhaseResonatorComponent()
{
	PrimaryComponentTick.bCanEverTick = true;

	WristEmitterMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WristEmitterMesh"));
	WristEmitterMesh->SetupAttachment(this);
	WristEmitterMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WristEmitterMesh->SetCastShadow(false);
	WristEmitterMesh->SetRelativeScale3D(FVector(0.26, 0.09, 0.08));

	ModeDialRingMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ModeDialRingMesh"));
	ModeDialRingMesh->SetupAttachment(WristEmitterMesh);
	ModeDialRingMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ModeDialRingMesh->SetCastShadow(false);
	ModeDialRingMesh->SetRelativeLocation(FVector(25.0, 0.0, 48.0));
	ModeDialRingMesh->SetRelativeScale3D(FVector(0.32, 0.72, 0.25));

	CapacitorCoreMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CapacitorCoreMesh"));
	CapacitorCoreMesh->SetupAttachment(WristEmitterMesh);
	CapacitorCoreMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CapacitorCoreMesh->SetCastShadow(false);
	CapacitorCoreMesh->SetRelativeLocation(FVector(55.0, 0.0, 0.0));
	CapacitorCoreMesh->SetRelativeScale3D(FVector(0.28, 0.42, 0.42));

	ResonatorBeamMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ResonatorBeamMesh"));
	ResonatorBeamMesh->SetupAttachment(this);
	ResonatorBeamMesh->SetUsingAbsoluteLocation(true);
	ResonatorBeamMesh->SetUsingAbsoluteRotation(true);
	ResonatorBeamMesh->SetUsingAbsoluteScale(true);
	ResonatorBeamMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ResonatorBeamMesh->SetCastShadow(false);
	ResonatorBeamMesh->SetVisibility(false);

	BeamImpactOrbMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BeamImpactOrbMesh"));
	BeamImpactOrbMesh->SetupAttachment(this);
	BeamImpactOrbMesh->SetUsingAbsoluteLocation(true);
	BeamImpactOrbMesh->SetUsingAbsoluteRotation(true);
	BeamImpactOrbMesh->SetUsingAbsoluteScale(true);
	BeamImpactOrbMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BeamImpactOrbMesh->SetCastShadow(false);
	BeamImpactOrbMesh->SetWorldScale3D(FVector(0.45));
	BeamImpactOrbMesh->SetVisibility(false);

	SecondaryBeamMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SecondaryBeamMesh"));
	SecondaryBeamMesh->SetupAttachment(this);
	SecondaryBeamMesh->SetUsingAbsoluteLocation(true);
	SecondaryBeamMesh->SetUsingAbsoluteRotation(true);
	SecondaryBeamMesh->SetUsingAbsoluteScale(true);
	SecondaryBeamMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SecondaryBeamMesh->SetCastShadow(false);
	SecondaryBeamMesh->SetVisibility(false);

	SecondaryImpactOrbMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SecondaryImpactOrbMesh"));
	SecondaryImpactOrbMesh->SetupAttachment(this);
	SecondaryImpactOrbMesh->SetUsingAbsoluteLocation(true);
	SecondaryImpactOrbMesh->SetUsingAbsoluteRotation(true);
	SecondaryImpactOrbMesh->SetUsingAbsoluteScale(true);
	SecondaryImpactOrbMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SecondaryImpactOrbMesh->SetCastShadow(false);
	SecondaryImpactOrbMesh->SetWorldScale3D(FVector(0.38));
	SecondaryImpactOrbMesh->SetVisibility(false);

	HarmonicBubbleDomeMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HarmonicBubbleDomeMesh"));
	HarmonicBubbleDomeMesh->SetupAttachment(this);
	HarmonicBubbleDomeMesh->SetUsingAbsoluteLocation(true);
	HarmonicBubbleDomeMesh->SetUsingAbsoluteRotation(true);
	HarmonicBubbleDomeMesh->SetUsingAbsoluteScale(true);
	HarmonicBubbleDomeMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HarmonicBubbleDomeMesh->SetCastShadow(false);
	HarmonicBubbleDomeMesh->SetVisibility(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeFinder.Succeeded())
	{
		WristEmitterMesh->SetStaticMesh(CubeFinder.Object);
	}
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylFinder.Succeeded())
	{
		ModeDialRingMesh->SetStaticMesh(CylFinder.Object);
		ResonatorBeamMesh->SetStaticMesh(CylFinder.Object);
		SecondaryBeamMesh->SetStaticMesh(CylFinder.Object);
	}
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereFinder.Succeeded())
	{
		CapacitorCoreMesh->SetStaticMesh(SphereFinder.Object);
		BeamImpactOrbMesh->SetStaticMesh(SphereFinder.Object);
		SecondaryImpactOrbMesh->SetStaticMesh(SphereFinder.Object);
		HarmonicBubbleDomeMesh->SetStaticMesh(SphereFinder.Object);
	}

	EmitterGlowLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("EmitterGlowLight"));
	EmitterGlowLight->SetupAttachment(CapacitorCoreMesh);
	EmitterGlowLight->SetIntensity(650.0f);
	EmitterGlowLight->SetAttenuationRadius(260.0f);
	EmitterGlowLight->SetCastShadows(false);

	BeamImpactLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("BeamImpactLight"));
	BeamImpactLight->SetupAttachment(BeamImpactOrbMesh);
	BeamImpactLight->SetIntensity(0.0f);
	BeamImpactLight->SetAttenuationRadius(450.0f);
	BeamImpactLight->SetCastShadows(false);
}

void UPhaseResonatorComponent::BeginPlay()
{
	Super::BeginPlay();
	const FLinearColor ModeColor = GetModeIndicatorColor(ActiveMode);

	if (WristEmitterMesh)
	{
		if (UMaterialInstanceDynamic* ChassisMat = FKairoMaterialFactory::CreatePBRTemporalSurface(this, EKairoSurfaceKind::BrushedTitanium, FLinearColor(0.68f, 0.78f, 0.88f)))
		{
			WristEmitterMesh->SetMaterial(0, ChassisMat);
		}
	}
	if (ModeDialRingMesh)
	{
		if (UMaterialInstanceDynamic* DialMat = FKairoMaterialFactory::CreatePBRTemporalSurface(this, EKairoSurfaceKind::BrushedTitanium, FLinearColor(0.32f, 0.36f, 0.42f)))
		{
			ModeDialRingMesh->SetMaterial(0, DialMat);
		}
	}

	EmitterMaterial = FKairoMaterialFactory::CreateEmissiveAccentMaterial(this, ModeColor);
	if (CapacitorCoreMesh && EmitterMaterial)
	{
		CapacitorCoreMesh->SetMaterial(0, EmitterMaterial);
	}

	BeamMaterial = FKairoMaterialFactory::CreateEmissiveAccentMaterial(this, ModeColor);
	if (ResonatorBeamMesh && BeamMaterial)
	{
		ResonatorBeamMesh->SetMaterial(0, BeamMaterial);
	}
	if (BeamImpactOrbMesh && BeamMaterial)
	{
		BeamImpactOrbMesh->SetMaterial(0, BeamMaterial);
	}
	if (SecondaryBeamMesh && BeamMaterial)
	{
		SecondaryBeamMesh->SetMaterial(0, BeamMaterial);
	}
	if (SecondaryImpactOrbMesh && BeamMaterial)
	{
		SecondaryImpactOrbMesh->SetMaterial(0, BeamMaterial);
	}

	BubbleShellMaterial = FKairoMaterialFactory::CreateTemporalFieldShellMaterial(this, FLinearColor(0.22f, 0.96f, 0.62f, 1.0f), 0.32f, 2.5f);
	if (HarmonicBubbleDomeMesh && BubbleShellMaterial)
	{
		HarmonicBubbleDomeMesh->SetMaterial(0, BubbleShellMaterial);
	}

	if (EmitterGlowLight)
	{
		EmitterGlowLight->SetLightColor(ModeColor);
	}
}

void UPhaseResonatorComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ClearBeamZone();
	ClearSecondaryBeamZone();
	UpdateHarmonicBubbleZone(false);
	Super::EndPlay(EndPlayReason);
}

void UPhaseResonatorComponent::SetMode(EPhaseResonatorMode InMode)
{
	if (ActiveMode == InMode)
	{
		return;
	}

	ActiveMode = InMode;
	ClearBeamZone();
	if (ActiveMode != EPhaseResonatorMode::StasisLock)
	{
		ClearSecondaryBeamZone();
	}

	const FLinearColor ModeColor = GetModeIndicatorColor(ActiveMode);
	if (EmitterMaterial)
	{
		EmitterMaterial->SetVectorParameterValue(FName(TEXT("TintColor")), ModeColor);
		EmitterMaterial->SetVectorParameterValue(FName(TEXT("Color")), ModeColor);
	}
	if (BeamMaterial)
	{
		BeamMaterial->SetVectorParameterValue(FName(TEXT("TintColor")), ModeColor);
		BeamMaterial->SetVectorParameterValue(FName(TEXT("Color")), ModeColor);
	}
	if (EmitterGlowLight)
	{
		EmitterGlowLight->SetLightColor(ModeColor);
	}
	if (BeamImpactLight)
	{
		BeamImpactLight->SetLightColor(ModeColor);
	}
	OnResonatorModeChanged.Broadcast(ActiveMode);
}

void UPhaseResonatorComponent::CycleMode()
{
	const uint8 NextIndex = (static_cast<uint8>(ActiveMode) + 1) % 4;
	SetMode(static_cast<EPhaseResonatorMode>(NextIndex));
}

void UPhaseResonatorComponent::SetPrimaryTriggerHeld(bool bHeld)
{
	bPrimaryTriggerHeld = bHeld;
	if (!bHeld)
	{
		ClearBeamZone();
	}
}

void UPhaseResonatorComponent::SetHarmonicBubbleHeld(bool bHeld)
{
	bHarmonicBubbleHeld = bHeld;
}

void UPhaseResonatorComponent::ConfigureUpgradeState(const FExoSuitUpgradeState& InUpgrades)
{
	CachedUpgrades = InUpgrades;
}

void UPhaseResonatorComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	PulseClock += DeltaTime;

	const bool bBubbleRequested = bHarmonicBubbleHeld || (bPrimaryTriggerHeld && ActiveMode == EPhaseResonatorMode::HarmonicBubble);
	const bool bCanOperate = !bIsOverheated && CapacitorCharge > 0.5f;

	const bool bBubbleActive = bBubbleRequested && bCanOperate;
	const bool bBeamActive = bPrimaryTriggerHeld && ActiveMode != EPhaseResonatorMode::HarmonicBubble && bCanOperate;

	UpdateThermalAndCapacitor(DeltaTime, bBeamActive, bBubbleActive);
	UpdateHarmonicBubbleZone(bBubbleActive);
	UpdateCrosshairInspection();

	if (bBeamActive)
	{
		FVector TraceOrigin = GetComponentLocation();
		FVector TraceDir = GetForwardVector();

		if (const APawn* OwnerPawn = Cast<APawn>(GetOwner()))
		{
			FRotator ViewRot;
			OwnerPawn->GetActorEyesViewPoint(TraceOrigin, ViewRot);
			TraceDir = ViewRot.Vector();
		}

		FireResonatorBeam(TraceOrigin, TraceDir);
	}
	else
	{
		bHasBeamImpact = false;
		ClearBeamZone();
	}

	UpdateSecondaryStasisTarget(DeltaTime);
	UpdateGauntletVisuals(DeltaTime, bBeamActive, bBubbleActive);

	if (EmitterGlowLight)
	{
		const float TargetIntensity = (bBeamActive || bBubbleActive) ? 2800.0f : 650.0f;
		EmitterGlowLight->SetIntensity(TargetIntensity);
	}
}

bool UPhaseResonatorComponent::GetTargetedPhysicsTelemetry(FString& OutLabel, float& OutTimeScale, float& OutDecayPct, float& OutBufferSec) const
{
	OutLabel = CrosshairTargetLabel;
	OutTimeScale = CrosshairTargetTimeScale;
	OutDecayPct = CrosshairTargetDecayPct;
	OutBufferSec = CrosshairTargetBufferSec;
	return bHasCrosshairTarget;
}

void UPhaseResonatorComponent::UpdateCrosshairInspection()
{
	bHasCrosshairTarget = false;
	UWorld* World = GetWorld();
	const APawn* OwnerPawn = Cast<APawn>(GetOwner());
	if (!World || !OwnerPawn)
	{
		return;
	}

	FVector TraceStart;
	FRotator ViewRot;
	OwnerPawn->GetActorEyesViewPoint(TraceStart, ViewRot);
	const FVector TraceEnd = TraceStart + ViewRot.Vector() * BeamRangeCm;

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(ResonatorInspect), false, GetOwner());
	FHitResult Hit;
	if (!World->LineTraceSingleByChannel(Hit, TraceStart, TraceEnd, ECC_Visibility, QueryParams) || !Hit.GetActor())
	{
		return;
	}

	AActor* HitActor = Hit.GetActor();
	const UEntropyWorldSubsystem* EntropySys = World->GetSubsystem<UEntropyWorldSubsystem>();
	CrosshairTargetTimeScale = EntropySys ? EntropySys->GetLocalTimeScaleAt(Hit.ImpactPoint) : 1.0f;

	if (const UChronoPhysicsComponent* Chrono = HitActor->FindComponentByClass<UChronoPhysicsComponent>())
	{
		bHasCrosshairTarget = true;
		CrosshairTargetLabel = Chrono->GetOwner() && Chrono->GetOwner()->GetName().Contains(TEXT("Vault"))
			? TEXT("TITANIUM BULKHEAD")
			: TEXT("TEMPORAL STRUCTURE");
		CrosshairTargetDecayPct = Chrono->GetCurrentDecay() * 100.0f;
		CrosshairTargetBufferSec = static_cast<float>(Chrono->GetStoredSnapshotCount()) / 60.0f;
	}
	else if (const AAmberMomentActor* Amber = Cast<AAmberMomentActor>(HitActor))
	{
		bHasCrosshairTarget = true;
		CrosshairTargetLabel = FString::Printf(TEXT("AMBER MOMENT [HOLD E]: %s"), *Amber->GetMomentRecord().Title.ToString());
		CrosshairTargetDecayPct = 0.0f;
		CrosshairTargetBufferSec = 0.0f;
	}
	else if (const ASuitModulePickupActor* UpgradePod = Cast<ASuitModulePickupActor>(HitActor))
	{
		if (!UpgradePod->IsCollected())
		{
			bHasCrosshairTarget = true;
			CrosshairTargetLabel = FString::Printf(TEXT("SUIT MODULE [PRESS E]: %s"), *UpgradePod->GetModuleTitle());
			CrosshairTargetDecayPct = 0.0f;
			CrosshairTargetBufferSec = 0.0f;
		}
	}
	else if (const ASurfaceShelterActor* Shelter = Cast<ASurfaceShelterActor>(HitActor))
	{
		bHasCrosshairTarget = true;
		CrosshairTargetLabel = Shelter->IsShelterIntact()
			? FString::Printf(TEXT("%s (STABLE)"), *Shelter->GetShelterLabel())
			: FString::Printf(TEXT("%s (BREACHED)"), *Shelter->GetShelterLabel());
		CrosshairTargetDecayPct = Shelter->IsShelterIntact() ? 0.0f : 100.0f;
		CrosshairTargetBufferSec = 0.0f;
	}
}

void UPhaseResonatorComponent::UpdateGauntletVisuals(float DeltaTime, bool bBeamActive, bool bBubbleActive)
{
	// Smoothly rotate wrist dial toward active mode index
	const float TargetDialYaw = static_cast<float>(ActiveMode) * 90.0f;
	DialCurrentYawDeg = FMath::FInterpTo(DialCurrentYawDeg, TargetDialYaw, DeltaTime, 12.0f);
	if (ModeDialRingMesh)
	{
		ModeDialRingMesh->SetRelativeRotation(FRotator(0.0f, DialCurrentYawDeg, 0.0f));
	}

	// Recoil & idle harmonic tremor
	const float TargetRecoil = bBeamActive ? (-2.8f - 0.8f * FMath::Sin(PulseClock * 24.0f)) : 0.0f;
	RecoilOffsetCm = FMath::FInterpTo(RecoilOffsetCm, TargetRecoil, DeltaTime, 14.0f);
	if (WristEmitterMesh)
	{
		WristEmitterMesh->SetRelativeLocation(FVector(static_cast<double>(RecoilOffsetCm), 0.0, 0.0));
	}

	// Capacitor coil glow reacts to overheating vs charge level
	if (EmitterMaterial)
	{
		const FLinearColor ActiveColor = bIsOverheated
			? FLinearColor(1.0f, 0.16f, 0.06f, 1.0f)
			: GetModeIndicatorColor(ActiveMode) * (0.4f + 0.6f * (CapacitorCharge / 100.0f));
		EmitterMaterial->SetVectorParameterValue(FName(TEXT("TintColor")), ActiveColor);
		EmitterMaterial->SetVectorParameterValue(FName(TEXT("Color")), ActiveColor);
	}

	// Visible beam cylinder & impact orb between wrist nozzle and hit point
	if (ResonatorBeamMesh && BeamImpactOrbMesh)
	{
		if (bBeamActive && bHasBeamImpact)
		{
			const FVector StartPos = CapacitorCoreMesh ? CapacitorCoreMesh->GetComponentLocation() : GetComponentLocation();
			const FVector DeltaVec = LastBeamImpactPoint - StartPos;
			const double LengthCm = FMath::Max(10.0, DeltaVec.Size());
			const FVector MidPos = (StartPos + LastBeamImpactPoint) * 0.5;
			const FRotator BeamRot = FRotationMatrix::MakeFromZ(DeltaVec.GetSafeNormal()).Rotator();
			const float RadiusScale = 0.045f + 0.015f * FMath::Sin(PulseClock * 30.0f);

			ResonatorBeamMesh->SetVisibility(true);
			ResonatorBeamMesh->SetWorldLocationAndRotation(MidPos, BeamRot);
			ResonatorBeamMesh->SetWorldScale3D(FVector(static_cast<double>(RadiusScale), static_cast<double>(RadiusScale), LengthCm / 100.0));

			BeamImpactOrbMesh->SetVisibility(true);
			BeamImpactOrbMesh->SetWorldLocation(LastBeamImpactPoint);
			BeamImpactOrbMesh->SetWorldScale3D(FVector(0.45 + 0.14 * static_cast<double>(FMath::Sin(PulseClock * 18.0f))));

			if (BeamImpactLight)
			{
				BeamImpactLight->SetIntensity(3600.0f);
			}
		}
		else
		{
			ResonatorBeamMesh->SetVisibility(false);
			BeamImpactOrbMesh->SetVisibility(false);
			if (BeamImpactLight)
			{
				BeamImpactLight->SetIntensity(0.0f);
			}
		}
	}

	// Visible secondary stasis tether beam when Dual-Beam Stasis holds a second target simultaneously
	if (SecondaryBeamMesh && SecondaryImpactOrbMesh)
	{
		if (HasActiveSecondaryStasis() && ActiveMode == EPhaseResonatorMode::StasisLock)
		{
			const FVector StartPos = CapacitorCoreMesh ? CapacitorCoreMesh->GetComponentLocation() : GetComponentLocation();
			const FVector SecondaryPos = LockedSecondaryTarget->GetActorLocation();
			const FVector DeltaVec = SecondaryPos - StartPos;
			const double LengthCm = FMath::Max(10.0, DeltaVec.Size());
			const FVector MidPos = (StartPos + SecondaryPos) * 0.5;
			const FRotator BeamRot = FRotationMatrix::MakeFromZ(DeltaVec.GetSafeNormal()).Rotator();
			const float RadiusScale = 0.032f + 0.010f * FMath::Sin(PulseClock * 26.0f + 1.2f);

			SecondaryBeamMesh->SetVisibility(true);
			SecondaryBeamMesh->SetWorldLocationAndRotation(MidPos, BeamRot);
			SecondaryBeamMesh->SetWorldScale3D(FVector(static_cast<double>(RadiusScale), static_cast<double>(RadiusScale), LengthCm / 100.0));

			SecondaryImpactOrbMesh->SetVisibility(true);
			SecondaryImpactOrbMesh->SetWorldLocation(SecondaryPos);
			SecondaryImpactOrbMesh->SetWorldScale3D(FVector(0.38 + 0.10 * static_cast<double>(FMath::Sin(PulseClock * 16.0f))));
		}
		else
		{
			SecondaryBeamMesh->SetVisibility(false);
			SecondaryImpactOrbMesh->SetVisibility(false);
		}
	}

	// Visible Harmonic Bubble translucent dome smoothly expands around player
	BubbleVisualAlpha = FMath::FInterpTo(BubbleVisualAlpha, bBubbleActive ? 1.0f : 0.0f, DeltaTime, 10.0f);
	if (HarmonicBubbleDomeMesh)
	{
		if (BubbleVisualAlpha > 0.02f && GetOwner())
		{
			const float BubbleRadius = FMath::Max(300.0f, CachedUpgrades.HarmonicBubbleRadiusCm);
			const float DomeScale = (BubbleRadius / 50.0f) * BubbleVisualAlpha;
			HarmonicBubbleDomeMesh->SetVisibility(true);
			HarmonicBubbleDomeMesh->SetWorldLocation(GetOwner()->GetActorLocation());
			HarmonicBubbleDomeMesh->SetWorldScale3D(FVector(static_cast<double>(DomeScale)));
		}
		else
		{
			HarmonicBubbleDomeMesh->SetVisibility(false);
		}
	}
}

void UPhaseResonatorComponent::UpdateThermalAndCapacitor(float DeltaTime, bool bDrainingPrimary, bool bDrainingBubble)
{
	if (DeltaTime <= 0.0f)
	{
		return;
	}

	if (bDrainingPrimary || bDrainingBubble)
	{
		const float DrainRate = (bDrainingPrimary ? 11.0f : 0.0f) + (bDrainingBubble ? 14.0f : 0.0f);
		const float HeatRate = (bDrainingPrimary ? 15.0f : 0.0f) + (bDrainingBubble ? 19.0f : 0.0f);

		CapacitorCharge = FMath::Max(0.0f, CapacitorCharge - DrainRate * DeltaTime);
		ThermalLoad = FMath::Min(100.0f, ThermalLoad + HeatRate * DeltaTime);

		if (ThermalLoad >= 100.0f)
		{
			bIsOverheated = true;
		}
	}
	else
	{
		const float RechargeRate = 18.0f;
		const float CoolRate = 24.0f * FMath::Max(1.0f, CachedUpgrades.ThermalSinkDissipationMultiplier);

		CapacitorCharge = FMath::Min(100.0f, CapacitorCharge + RechargeRate * DeltaTime);
		ThermalLoad = FMath::Max(0.0f, ThermalLoad - CoolRate * DeltaTime);

		if (bIsOverheated && ThermalLoad <= 30.0f)
		{
			bIsOverheated = false;
		}
	}
}

void UPhaseResonatorComponent::FireResonatorBeam(const FVector& TraceStart, const FVector& TraceDir)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(PhaseResonatorTrace), false, GetOwner());
	FHitResult Hit;
	const FVector TraceEnd = TraceStart + TraceDir * BeamRangeCm;

	const bool bHit = World->LineTraceSingleByChannel(Hit, TraceStart, TraceEnd, ECC_Visibility, QueryParams);
	LastBeamImpactPoint = bHit ? Hit.ImpactPoint : TraceEnd;
	bHasBeamImpact = true;

	float ZoneScale = 0.0f;
	float ZoneRadius = 220.0f;
	float OverrideDuration = 0.22f;
	switch (ActiveMode)
	{
	case EPhaseResonatorMode::StasisLock:
		ZoneScale = 0.0f;
		ZoneRadius = CachedUpgrades.bDualBeamStasisUnlocked ? 340.0f : 210.0f;
		OverrideDuration = CachedUpgrades.bDualBeamStasisUnlocked ? 0.45f : 0.22f;
		break;
	case EPhaseResonatorMode::DeterministicRewind:
		ZoneScale = -2.5f;
		ZoneRadius = 240.0f;
		break;
	case EPhaseResonatorMode::HyperEntropy:
		ZoneScale = 10000.0f;
		ZoneRadius = 220.0f;
		break;
	default:
		return;
	}

	AActor* PrimaryHitActor = bHit ? Hit.GetActor() : nullptr;
	if (PrimaryHitActor)
	{
		if (UChronoPhysicsComponent* ChronoComp = PrimaryHitActor->FindComponentByClass<UChronoPhysicsComponent>())
		{
			if (ActiveMode == EPhaseResonatorMode::StasisLock && CachedUpgrades.bDualBeamStasisUnlocked)
			{
				AActor* PreviousPrimary = LockedPrimaryTarget.Get();
				if (IsValid(PreviousPrimary) && PreviousPrimary != PrimaryHitActor)
				{
					LockedSecondaryTarget = PreviousPrimary;
					SecondaryStasisRemaining = 8.0f;
				}
				LockedPrimaryTarget = PrimaryHitActor;
			}
			ChronoComp->ApplyResonatorOverride(ZoneScale, OverrideDuration);
		}
	}

	if (ActiveMode == EPhaseResonatorMode::StasisLock && CachedUpgrades.bDualBeamStasisUnlocked && !LockedSecondaryTarget.IsValid())
	{
		const double DualRadiusSq = FMath::Square(static_cast<double>(ZoneRadius));
		for (TActorIterator<AActor> It(World); It; ++It)
		{
			AActor* Candidate = *It;
			if (!IsValid(Candidate) || Candidate == PrimaryHitActor)
			{
				continue;
			}
			if (FVector::DistSquared(Candidate->GetActorLocation(), LastBeamImpactPoint) <= DualRadiusSq)
			{
				if (UChronoPhysicsComponent* SecondaryChrono = Candidate->FindComponentByClass<UChronoPhysicsComponent>())
				{
					LockedSecondaryTarget = Candidate;
					SecondaryStasisRemaining = 6.0f;
					SecondaryChrono->ApplyResonatorOverride(ZoneScale, OverrideDuration);
					break;
				}
			}
		}
	}

	if (UEntropyWorldSubsystem* EntropySys = World->GetSubsystem<UEntropyWorldSubsystem>())
	{
		if (ActiveBeamZoneId == INDEX_NONE)
		{
			ActiveBeamZoneId = EntropySys->RegisterTemporalZone(LastBeamImpactPoint, ZoneRadius, ZoneScale, 20, 45.0f);
		}
		else
		{
			EntropySys->UpdateTemporalZone(ActiveBeamZoneId, LastBeamImpactPoint, ZoneRadius, ZoneScale);
		}
	}
}

void UPhaseResonatorComponent::UpdateSecondaryStasisTarget(float DeltaTime)
{
	if (!CachedUpgrades.bDualBeamStasisUnlocked || ActiveMode != EPhaseResonatorMode::StasisLock || bIsOverheated)
	{
		ClearSecondaryBeamZone();
		return;
	}

	AActor* SecondaryActor = LockedSecondaryTarget.Get();
	if (!IsValid(SecondaryActor) || SecondaryStasisRemaining <= 0.0f)
	{
		ClearSecondaryBeamZone();
		return;
	}

	SecondaryStasisRemaining = FMath::Max(0.0f, SecondaryStasisRemaining - DeltaTime);
	if (SecondaryStasisRemaining <= 0.0f)
	{
		ClearSecondaryBeamZone();
		return;
	}

	if (UChronoPhysicsComponent* SecondaryChrono = SecondaryActor->FindComponentByClass<UChronoPhysicsComponent>())
	{
		SecondaryChrono->ApplyResonatorOverride(0.0f, 0.35f);
	}

	if (UWorld* World = GetWorld())
	{
		if (UEntropyWorldSubsystem* EntropySys = World->GetSubsystem<UEntropyWorldSubsystem>())
		{
			const FVector SecondaryPos = SecondaryActor->GetActorLocation();
			if (ActiveSecondaryBeamZoneId == INDEX_NONE)
			{
				ActiveSecondaryBeamZoneId = EntropySys->RegisterTemporalZone(SecondaryPos, 210.0f, 0.0f, 20, 45.0f);
			}
			else
			{
				EntropySys->UpdateTemporalZone(ActiveSecondaryBeamZoneId, SecondaryPos, 210.0f, 0.0f);
			}
		}
	}
}

void UPhaseResonatorComponent::UpdateHarmonicBubbleZone(bool bShouldBeActive)
{
	UWorld* World = GetWorld();
	UEntropyWorldSubsystem* EntropySys = World ? World->GetSubsystem<UEntropyWorldSubsystem>() : nullptr;
	if (!EntropySys)
	{
		return;
	}

	if (bShouldBeActive && GetOwner())
	{
		const FVector OwnerPos = GetOwner()->GetActorLocation();
		const float Radius = FMath::Max(300.0f, CachedUpgrades.HarmonicBubbleRadiusCm);
		if (ActiveHarmonicZoneId == INDEX_NONE)
		{
			ActiveHarmonicZoneId = EntropySys->RegisterTemporalZone(OwnerPos, Radius, 1.0f, 100, 75.0f);
		}
		else
		{
			EntropySys->UpdateTemporalZone(ActiveHarmonicZoneId, OwnerPos, Radius, 1.0f);
		}
	}
	else if (ActiveHarmonicZoneId != INDEX_NONE)
	{
		EntropySys->RemoveTemporalZone(ActiveHarmonicZoneId);
		ActiveHarmonicZoneId = INDEX_NONE;
	}
}

void UPhaseResonatorComponent::ClearBeamZone()
{
	if (ActiveBeamZoneId == INDEX_NONE)
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		if (UEntropyWorldSubsystem* EntropySys = World->GetSubsystem<UEntropyWorldSubsystem>())
		{
			EntropySys->RemoveTemporalZone(ActiveBeamZoneId);
		}
	}
	ActiveBeamZoneId = INDEX_NONE;
}

void UPhaseResonatorComponent::ClearSecondaryBeamZone()
{
	if (ActiveSecondaryBeamZoneId != INDEX_NONE)
	{
		if (UWorld* World = GetWorld())
		{
			if (UEntropyWorldSubsystem* EntropySys = World->GetSubsystem<UEntropyWorldSubsystem>())
			{
				EntropySys->RemoveTemporalZone(ActiveSecondaryBeamZoneId);
			}
		}
		ActiveSecondaryBeamZoneId = INDEX_NONE;
	}
	LockedSecondaryTarget.Reset();
	SecondaryStasisRemaining = 0.0f;
}

FLinearColor UPhaseResonatorComponent::GetModeIndicatorColor(EPhaseResonatorMode Mode) const
{
	switch (Mode)
	{
	case EPhaseResonatorMode::StasisLock:
		return FLinearColor(0.15f, 0.88f, 1.0f);
	case EPhaseResonatorMode::DeterministicRewind:
		return FLinearColor(0.68f, 0.35f, 1.0f);
	case EPhaseResonatorMode::HyperEntropy:
		return FLinearColor(1.0f, 0.32f, 0.08f);
	case EPhaseResonatorMode::HarmonicBubble:
		return FLinearColor(0.25f, 1.0f, 0.65f);
	default:
		return FLinearColor::White;
	}
}
