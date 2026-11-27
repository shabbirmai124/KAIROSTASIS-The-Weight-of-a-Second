// Copyright KAIROSTASIS Studio. All Rights Reserved.

#include "Temporal/ChronoPhysicsComponent.h"
#include "Temporal/EntropyWorldSubsystem.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"

UChronoPhysicsComponent::UChronoPhysicsComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	HistoryBuffer.SetNum(MaxSnapshots);
}

void UChronoPhysicsComponent::BeginPlay()
{
	Super::BeginPlay();

	if (HistoryBuffer.Num() != MaxSnapshots)
	{
		HistoryBuffer.SetNum(MaxSnapshots);
	}

	if (!TargetPrim && GetOwner())
	{
		SetTargetPrimitive(Cast<UPrimitiveComponent>(GetOwner()->GetRootComponent()));
	}
}

void UChronoPhysicsComponent::SetTargetPrimitive(UPrimitiveComponent* InPrimitive)
{
	TargetPrim = InPrimitive;
	WearMaterial = nullptr;
	bShouldSimulateInForwardTime = TargetPrim ? TargetPrim->IsSimulatingPhysics() : false;
	RefreshWearMaterial();
}

void UChronoPhysicsComponent::RefreshWearMaterial()
{
	if (!TargetPrim || TargetPrim->GetNumMaterials() <= 0)
	{
		return;
	}

	UMaterialInterface* CurrentSlotMat = TargetPrim->GetMaterial(0);
	if (CurrentSlotMat && CurrentSlotMat == WearMaterial)
	{
		return;
	}

	if (UMaterialInstanceDynamic* ExistingMID = Cast<UMaterialInstanceDynamic>(CurrentSlotMat))
	{
		WearMaterial = ExistingMID;
	}
	else
	{
		WearMaterial = TargetPrim->CreateDynamicMaterialInstance(0);
	}
}

void UChronoPhysicsComponent::SeedInitialSnapshot()
{
	if (TargetPrim)
	{
		bShouldSimulateInForwardTime = TargetPrim->IsSimulatingPhysics();
		RecordSnapshot();
	}
}

void UChronoPhysicsComponent::ConfigureRingBufferCapacity(int32 InNewCapacity)
{
	const int32 ClampedCapacity = FMath::Clamp(InNewCapacity, 60, 3600);
	if (ClampedCapacity == MaxSnapshots && HistoryBuffer.Num() == ClampedCapacity)
	{
		return;
	}

	TArray<FPhysicsSnapshot> NewBuffer;
	NewBuffer.SetNum(ClampedCapacity);

	const int32 PreservedCount = FMath::Min(StoredCount, ClampedCapacity);
	if (PreservedCount > 0 && MaxSnapshots > 0 && HistoryBuffer.Num() == MaxSnapshots)
	{
		const int32 OldestIndex = ((WriteIndex - PreservedCount) % MaxSnapshots + MaxSnapshots) % MaxSnapshots;
		for (int32 i = 0; i < PreservedCount; ++i)
		{
			NewBuffer[i] = HistoryBuffer[(OldestIndex + i) % MaxSnapshots];
		}
	}

	HistoryBuffer = MoveTemp(NewBuffer);
	MaxSnapshots = ClampedCapacity;
	StoredCount = PreservedCount;
	WriteIndex = PreservedCount % MaxSnapshots;
	RewindAccumulator = 0.0f;
}

void UChronoPhysicsComponent::ApplyResonatorOverride(float InOverrideScale, float InDurationSeconds)
{
	bHasResonatorOverride = true;
	ResonatorOverrideScale = InOverrideScale;
	ResonatorOverrideRemaining = FMath::Max(0.01f, InDurationSeconds);
}

void UChronoPhysicsComponent::ClearResonatorOverride()
{
	bHasResonatorOverride = false;
	ResonatorOverrideRemaining = 0.0f;
}

void UChronoPhysicsComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!TargetPrim || !GetOwner())
	{
		return;
	}

	float EffectiveScale = 1.0f;
	if (UWorld* World = GetWorld())
	{
		if (const UEntropyWorldSubsystem* EntropySys = World->GetSubsystem<UEntropyWorldSubsystem>())
		{
			EffectiveScale = EntropySys->GetLocalTimeScaleAt(GetOwner()->GetActorLocation());
		}
	}

	if (bHasResonatorOverride)
	{
		EffectiveScale = ResonatorOverrideScale;
		ResonatorOverrideRemaining -= DeltaTime;
		if (ResonatorOverrideRemaining <= 0.0f)
		{
			bHasResonatorOverride = false;
		}
	}

	EvaluateChronoStep(DeltaTime, EffectiveScale);
}

void UChronoPhysicsComponent::EvaluateChronoStep(float DeltaTime, float EffectiveTimeScale)
{
	if (!TargetPrim || DeltaTime <= 0.0f)
	{
		return;
	}

	LastEvaluatedTimeScale = EffectiveTimeScale;

	// 1. Stasis Lock (0.0x Time)
	if (FMath::IsNearlyZero(EffectiveTimeScale, 0.01f))
	{
		EnterStasisLock();
		CurrentTemperatureKelvin = FMath::FInterpTo(CurrentTemperatureKelvin, 77.0f, DeltaTime, 4.0f);
		PushMaterialParameters();
		OnChronoStateUpdated.Broadcast(EffectiveTimeScale, CurrentDecay);
		return;
	}

	// Transition out of Stasis Lock when resuming non-zero time flow
	if (bIsStasisLocked && EffectiveTimeScale > 0.01f)
	{
		ExitStasisLock();
	}

	// 2. Deterministic Rewind (< 0.0x Time)
	if (EffectiveTimeScale < 0.0f)
	{
		if (bIsStasisLocked)
		{
			bIsStasisLocked = false;
		}
		else if (TargetPrim->IsSimulatingPhysics())
		{
			bShouldSimulateInForwardTime = true;
		}
		if (TargetPrim->IsSimulatingPhysics())
		{
			TargetPrim->SetSimulatePhysics(false);
		}
		StepRewind(DeltaTime, FMath::Abs(EffectiveTimeScale));
		OnChronoStateUpdated.Broadcast(EffectiveTimeScale, CurrentDecay);
		return;
	}

	// 3. Normal or Hyper-Decay Forward Time (> 0.0x Time)
	if (bShouldSimulateInForwardTime && TargetPrim->GetCollisionEnabled() != ECollisionEnabled::NoCollision && !TargetPrim->IsSimulatingPhysics())
	{
		TargetPrim->SetSimulatePhysics(true);
		TargetPrim->SetPhysicsLinearVelocity(SavedStasisLinearVelocity);
		TargetPrim->SetPhysicsAngularVelocityInDegrees(SavedStasisAngularVelocity);
	}
	RewindAccumulator = 0.0f;
	RecordSnapshot();

	if (EffectiveTimeScale > 10.0f)
	{
		ApplyHyperDecay(DeltaTime * EffectiveTimeScale);
	}
	else
	{
		CurrentTemperatureKelvin = FMath::FInterpTo(CurrentTemperatureKelvin, 293.15f, DeltaTime, 2.0f);
		PushMaterialParameters();
	}

	OnChronoStateUpdated.Broadcast(EffectiveTimeScale, CurrentDecay);
}

void UChronoPhysicsComponent::EnterStasisLock()
{
	if (bIsStasisLocked || !TargetPrim)
	{
		return;
	}

	bIsStasisLocked = true;
	const bool bSimNow = TargetPrim->IsSimulatingPhysics();
	if (bSimNow)
	{
		bShouldSimulateInForwardTime = true;
		SavedStasisLinearVelocity = TargetPrim->GetPhysicsLinearVelocity();
		SavedStasisAngularVelocity = TargetPrim->GetPhysicsAngularVelocityInDegrees();
		TargetPrim->SetSimulatePhysics(false);
	}
}

void UChronoPhysicsComponent::ExitStasisLock()
{
	if (!bIsStasisLocked || !TargetPrim)
	{
		return;
	}

	bIsStasisLocked = false;
	if (bShouldSimulateInForwardTime)
	{
		TargetPrim->SetSimulatePhysics(true);
		TargetPrim->SetPhysicsLinearVelocity(SavedStasisLinearVelocity);
		TargetPrim->SetPhysicsAngularVelocityInDegrees(SavedStasisAngularVelocity);
	}
}

void UChronoPhysicsComponent::RecordSnapshot()
{
	if (!TargetPrim || HistoryBuffer.Num() != MaxSnapshots || MaxSnapshots <= 0)
	{
		return;
	}

	FPhysicsSnapshot& Snap = HistoryBuffer[WriteIndex];
	Snap.Transform = TargetPrim->GetComponentTransform();
	if (TargetPrim->IsSimulatingPhysics())
	{
		Snap.LinearVelocity = TargetPrim->GetPhysicsLinearVelocity();
		Snap.AngularVelocity = TargetPrim->GetPhysicsAngularVelocityInDegrees();
	}
	else if (bIsStasisLocked)
	{
		Snap.LinearVelocity = SavedStasisLinearVelocity;
		Snap.AngularVelocity = SavedStasisAngularVelocity;
	}
	else
	{
		Snap.LinearVelocity = FVector::ZeroVector;
		Snap.AngularVelocity = FVector::ZeroVector;
	}
	Snap.DecayLevel = CurrentDecay;
	Snap.TemperatureKelvin = CurrentTemperatureKelvin;

	WriteIndex = (WriteIndex + 1) % MaxSnapshots;
	StoredCount = FMath::Min(StoredCount + 1, MaxSnapshots);
}

void UChronoPhysicsComponent::StepRewind(float DeltaTime, float RewindSpeedMultiplier)
{
	if (!TargetPrim || StoredCount <= 0 || MaxSnapshots <= 0)
	{
		return;
	}

	const float StepsToAdvance = FMath::Max(1.0f, (DeltaTime * 60.0f) * FMath::Max(0.1f, RewindSpeedMultiplier));
	RewindAccumulator += StepsToAdvance;

	const int32 WholeSteps = FMath::FloorToInt(RewindAccumulator);
	RewindAccumulator -= static_cast<float>(WholeSteps);

	const int32 StepsExecuted = FMath::Min(WholeSteps, StoredCount);
	if (StepsExecuted <= 0)
	{
		return;
	}

	WriteIndex = ((WriteIndex - StepsExecuted) % MaxSnapshots + MaxSnapshots) % MaxSnapshots;
	StoredCount -= StepsExecuted;

	const FPhysicsSnapshot& TargetSnap = HistoryBuffer[WriteIndex];
	FTransform BlendedTransform = TargetSnap.Transform;

	if (StoredCount > 0 && RewindAccumulator > KINDA_SMALL_NUMBER)
	{
		const int32 OlderIndex = (WriteIndex - 1 + MaxSnapshots) % MaxSnapshots;
		const FPhysicsSnapshot& OlderSnap = HistoryBuffer[OlderIndex];
		const float Alpha = FMath::Clamp(RewindAccumulator, 0.0f, 1.0f);

		BlendedTransform.SetLocation(FMath::Lerp(TargetSnap.Transform.GetLocation(), OlderSnap.Transform.GetLocation(), static_cast<double>(Alpha)));
		BlendedTransform.SetRotation(FQuat::Slerp(TargetSnap.Transform.GetRotation(), OlderSnap.Transform.GetRotation(), static_cast<double>(Alpha)));
		BlendedTransform.SetScale3D(FMath::Lerp(TargetSnap.Transform.GetScale3D(), OlderSnap.Transform.GetScale3D(), static_cast<double>(Alpha)));
	}

	TargetPrim->SetWorldTransform(BlendedTransform, false, nullptr, ETeleportType::TeleportPhysics);
	SavedStasisLinearVelocity = TargetSnap.LinearVelocity;
	SavedStasisAngularVelocity = TargetSnap.AngularVelocity;
	CurrentDecay = TargetSnap.DecayLevel;
	CurrentTemperatureKelvin = TargetSnap.TemperatureKelvin;

	if (bAllowRewindRestorationAfterCollapse && bHasCollapsed && CurrentDecay < 0.85f)
	{
		bHasCollapsed = false;
	}

	PushMaterialParameters();
}

void UChronoPhysicsComponent::ApplyHyperDecay(float EffectiveDeltaSeconds)
{
	if (EffectiveDeltaSeconds <= 0.0f)
	{
		return;
	}

	CurrentDecay = FMath::Clamp(CurrentDecay + (EffectiveDeltaSeconds * DecayRatePerSecondAtHyperTime), 0.0f, 1.0f);
	CurrentTemperatureKelvin = FMath::Clamp(CurrentTemperatureKelvin + (EffectiveDeltaSeconds * 0.02f), 293.15f, 1200.0f);
	PushMaterialParameters();

	if (CurrentDecay >= 1.0f && !bHasCollapsed)
	{
		bHasCollapsed = true;
		OnStructuralCollapse.Broadcast(GetOwner());
	}
}

void UChronoPhysicsComponent::PushMaterialParameters()
{
	RefreshWearMaterial();
	if (!WearMaterial)
	{
		return;
	}

	const float StasisFrostAlpha = bIsStasisLocked ? 1.0f : FMath::Clamp((293.15f - CurrentTemperatureKelvin) / 216.15f, 0.0f, 1.0f);
	const float DistortionAlpha = FMath::Clamp(FMath::Abs(LastEvaluatedTimeScale - 1.0f) / 100.0f, 0.0f, 1.0f);

	WearMaterial->SetScalarParameterValue(FName(TEXT("RustProgress")), CurrentDecay);
	WearMaterial->SetScalarParameterValue(FName(TEXT("StasisFrost")), StasisFrostAlpha);
	WearMaterial->SetScalarParameterValue(FName(TEXT("ChronoDistortion")), DistortionAlpha);
}
