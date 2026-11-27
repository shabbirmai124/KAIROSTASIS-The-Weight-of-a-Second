// Copyright KAIROSTASIS Studio. All Rights Reserved.

#include "Character/NullWalkerCharacter.h"
#include "Audio/KairoAcousticSubsystem.h"
#include "Character/NullWalkerAnimInstance.h"
#include "Character/NullWalkerMovementComponent.h"
#include "Character/PhaseResonatorComponent.h"
#include "Core/KairoGameInstance.h"
#include "Core/KairoGameMode.h"
#include "Environment/SuitModulePickupActor.h"
#include "Environment/SurfaceShelterActor.h"
#include "Temporal/AmberMomentActor.h"
#include "Temporal/EntropyWorldSubsystem.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/HitResult.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"

ANullWalkerCharacter::ANullWalkerCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UNullWalkerMovementComponent>(ACharacter::CharacterMovementComponentName))
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(38.0f, 90.0f);
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = true;
	bUseControllerRotationRoll = false;

	CameraInertiaRoot = CreateDefaultSubobject<USceneComponent>(TEXT("CameraInertiaRoot"));
	CameraInertiaRoot->SetupAttachment(GetCapsuleComponent());
	CameraInertiaRoot->SetRelativeLocation(FVector(0.0, 0.0, 66.0));

	FirstPersonCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
	FirstPersonCamera->SetupAttachment(CameraInertiaRoot);
	FirstPersonCamera->bUsePawnControlRotation = true;
	FirstPersonCamera->SetFieldOfView(92.0f);

	PhaseResonator = CreateDefaultSubobject<UPhaseResonatorComponent>(TEXT("PhaseResonator"));
	PhaseResonator->SetupAttachment(FirstPersonCamera);
	PhaseResonator->SetRelativeLocation(FVector(36.0, 22.0, -18.0));

	if (USkeletalMeshComponent* CharacterMesh = GetMesh())
	{
		CharacterMesh->SetAnimInstanceClass(UNullWalkerAnimInstance::StaticClass());
		CharacterMesh->SetOwnerNoSee(true);
		CharacterMesh->SetCastShadow(true);
	}
}

void ANullWalkerCharacter::BeginPlay()
{
	Super::BeginPlay();

	BuildGameplayInputActions();
	RegisterGameplayInputMappingContext();

	if (UKairoGameInstance* KairoGI = GetGameInstance<UKairoGameInstance>())
	{
		if (PhaseResonator)
		{
			PhaseResonator->ConfigureUpgradeState(KairoGI->GetSuitUpgrades());
		}
		SuitUpgradesDelegateHandle = KairoGI->OnSuitUpgradesChanged.AddUObject(this, &ANullWalkerCharacter::HandleSuitUpgradesUpdated);
	}
}

void ANullWalkerCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (SuitUpgradesDelegateHandle.IsValid())
	{
		if (UKairoGameInstance* KairoGI = GetGameInstance<UKairoGameInstance>())
		{
			KairoGI->OnSuitUpgradesChanged.Remove(SuitUpgradesDelegateHandle);
		}
		SuitUpgradesDelegateHandle.Reset();
	}
	Super::EndPlay(EndPlayReason);
}

void ANullWalkerCharacter::PawnClientRestart()
{
	Super::PawnClientRestart();
	BuildGameplayInputActions();
	RegisterGameplayInputMappingContext();
}

void ANullWalkerCharacter::BuildGameplayInputActions()
{
	if (GameplayInputContext)
	{
		return;
	}

	GameplayInputContext = NewObject<UInputMappingContext>(this, TEXT("IMC_NullWalker"));

	auto MakeBoolAction = [this](const TCHAR* Name) -> UInputAction*
	{
		UInputAction* Action = NewObject<UInputAction>(this, Name);
		Action->ValueType = EInputActionValueType::Boolean;
		return Action;
	};

	IA_Move = NewObject<UInputAction>(this, TEXT("IA_Move"));
	IA_Move->ValueType = EInputActionValueType::Axis2D;

	IA_Look = NewObject<UInputAction>(this, TEXT("IA_Look"));
	IA_Look->ValueType = EInputActionValueType::Axis2D;

	IA_Jump = MakeBoolAction(TEXT("IA_Jump"));
	IA_Sprint = MakeBoolAction(TEXT("IA_Sprint"));
	IA_SlowStride = MakeBoolAction(TEXT("IA_SlowStride"));
	IA_FireResonator = MakeBoolAction(TEXT("IA_FireResonator"));
	IA_HarmonicBubble = MakeBoolAction(TEXT("IA_HarmonicBubble"));
	IA_Interact = MakeBoolAction(TEXT("IA_Interact"));
	IA_Mode1 = MakeBoolAction(TEXT("IA_Mode1"));
	IA_Mode2 = MakeBoolAction(TEXT("IA_Mode2"));
	IA_Mode3 = MakeBoolAction(TEXT("IA_Mode3"));
	IA_Mode4 = MakeBoolAction(TEXT("IA_Mode4"));
	IA_CycleMode = MakeBoolAction(TEXT("IA_CycleMode"));
	IA_ToggleControlsGuide = MakeBoolAction(TEXT("IA_ToggleControlsGuide"));

	{
		FEnhancedActionKeyMapping& MapW = GameplayInputContext->MapKey(IA_Move, EKeys::W);
		UInputModifierSwizzleAxis* SwizzleW = NewObject<UInputModifierSwizzleAxis>(GameplayInputContext);
		SwizzleW->Order = EInputAxisSwizzle::YXZ;
		MapW.Modifiers.Add(SwizzleW);

		FEnhancedActionKeyMapping& MapS = GameplayInputContext->MapKey(IA_Move, EKeys::S);
		UInputModifierSwizzleAxis* SwizzleS = NewObject<UInputModifierSwizzleAxis>(GameplayInputContext);
		SwizzleS->Order = EInputAxisSwizzle::YXZ;
		MapS.Modifiers.Add(SwizzleS);
		MapS.Modifiers.Add(NewObject<UInputModifierNegate>(GameplayInputContext));

		FEnhancedActionKeyMapping& MapA = GameplayInputContext->MapKey(IA_Move, EKeys::A);
		MapA.Modifiers.Add(NewObject<UInputModifierNegate>(GameplayInputContext));

		GameplayInputContext->MapKey(IA_Move, EKeys::D);
	}

	{
		FEnhancedActionKeyMapping& MapLook = GameplayInputContext->MapKey(IA_Look, EKeys::Mouse2D);
		UInputModifierNegate* InvertY = NewObject<UInputModifierNegate>(GameplayInputContext);
		InvertY->bX = false;
		InvertY->bY = true;
		InvertY->bZ = false;
		MapLook.Modifiers.Add(InvertY);
	}

	GameplayInputContext->MapKey(IA_Jump, EKeys::SpaceBar);
	GameplayInputContext->MapKey(IA_Sprint, EKeys::LeftShift);
	GameplayInputContext->MapKey(IA_SlowStride, EKeys::LeftControl);
	GameplayInputContext->MapKey(IA_FireResonator, EKeys::LeftMouseButton);
	GameplayInputContext->MapKey(IA_HarmonicBubble, EKeys::RightMouseButton);
	GameplayInputContext->MapKey(IA_Interact, EKeys::E);
	GameplayInputContext->MapKey(IA_Mode1, EKeys::One);
	GameplayInputContext->MapKey(IA_Mode2, EKeys::Two);
	GameplayInputContext->MapKey(IA_Mode3, EKeys::Three);
	GameplayInputContext->MapKey(IA_Mode4, EKeys::Four);
	GameplayInputContext->MapKey(IA_CycleMode, EKeys::Q);
	GameplayInputContext->MapKey(IA_ToggleControlsGuide, EKeys::H);
}

void ANullWalkerCharacter::RegisterGameplayInputMappingContext()
{
	if (!GameplayInputContext)
	{
		return;
	}

	if (const APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (const ULocalPlayer* LocalPlayer = PC->GetLocalPlayer())
		{
			if (UEnhancedInputLocalPlayerSubsystem* InputSub = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
			{
				InputSub->RemoveMappingContext(GameplayInputContext);
				InputSub->AddMappingContext(GameplayInputContext, 0);
			}
		}
	}
}

void ANullWalkerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	BuildGameplayInputActions();

	UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!EnhancedInput)
	{
		return;
	}

	EnhancedInput->BindAction(IA_Move, ETriggerEvent::Triggered, this, &ANullWalkerCharacter::OnMoveInput);
	EnhancedInput->BindAction(IA_Look, ETriggerEvent::Triggered, this, &ANullWalkerCharacter::OnLookInput);
	EnhancedInput->BindAction(IA_Jump, ETriggerEvent::Started, this, &ANullWalkerCharacter::OnJumpStarted);
	EnhancedInput->BindAction(IA_Jump, ETriggerEvent::Completed, this, &ANullWalkerCharacter::OnJumpCompleted);
	EnhancedInput->BindAction(IA_Sprint, ETriggerEvent::Started, this, &ANullWalkerCharacter::OnSprintStarted);
	EnhancedInput->BindAction(IA_Sprint, ETriggerEvent::Completed, this, &ANullWalkerCharacter::OnSprintCompleted);
	EnhancedInput->BindAction(IA_SlowStride, ETriggerEvent::Started, this, &ANullWalkerCharacter::OnSlowStrideStarted);
	EnhancedInput->BindAction(IA_SlowStride, ETriggerEvent::Completed, this, &ANullWalkerCharacter::OnSlowStrideCompleted);
	EnhancedInput->BindAction(IA_FireResonator, ETriggerEvent::Started, this, &ANullWalkerCharacter::OnFireStarted);
	EnhancedInput->BindAction(IA_FireResonator, ETriggerEvent::Completed, this, &ANullWalkerCharacter::OnFireCompleted);
	EnhancedInput->BindAction(IA_HarmonicBubble, ETriggerEvent::Started, this, &ANullWalkerCharacter::OnBubbleStarted);
	EnhancedInput->BindAction(IA_HarmonicBubble, ETriggerEvent::Completed, this, &ANullWalkerCharacter::OnBubbleCompleted);
	EnhancedInput->BindAction(IA_Interact, ETriggerEvent::Started, this, &ANullWalkerCharacter::OnInteractStarted);
	EnhancedInput->BindAction(IA_Interact, ETriggerEvent::Completed, this, &ANullWalkerCharacter::OnInteractCompleted);
	EnhancedInput->BindAction(IA_Mode1, ETriggerEvent::Started, this, &ANullWalkerCharacter::OnSelectMode1);
	EnhancedInput->BindAction(IA_Mode2, ETriggerEvent::Started, this, &ANullWalkerCharacter::OnSelectMode2);
	EnhancedInput->BindAction(IA_Mode3, ETriggerEvent::Started, this, &ANullWalkerCharacter::OnSelectMode3);
	EnhancedInput->BindAction(IA_Mode4, ETriggerEvent::Started, this, &ANullWalkerCharacter::OnSelectMode4);
	EnhancedInput->BindAction(IA_CycleMode, ETriggerEvent::Started, this, &ANullWalkerCharacter::OnCycleMode);
	EnhancedInput->BindAction(IA_ToggleControlsGuide, ETriggerEvent::Started, this, &ANullWalkerCharacter::OnToggleControlsGuide);
}

void ANullWalkerCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UpdateCameraInertia(DeltaTime);
	UpdateLocalTemporalState(DeltaTime);
	UpdateExtractionInteraction(DeltaTime);
	UpdateAcousticAndFootstepSignals(DeltaTime);

	if (PhaseResonator && PhaseResonator->IsPrimaryFiring() && PhaseResonator->GetActiveMode() == EPhaseResonatorMode::DeterministicRewind)
	{
		RewindSecondsManipulated += DeltaTime;
	}

	if (GlassRainWarningCooldown > 0.0f)
	{
		GlassRainWarningCooldown = FMath::Max(0.0f, GlassRainWarningCooldown - DeltaTime);
	}

	if (StatusBannerTimer > 0.0f)
	{
		StatusBannerTimer = FMath::Max(0.0f, StatusBannerTimer - DeltaTime);
		if (StatusBannerTimer <= 0.0f)
		{
			ActiveStatusBanner.Reset();
		}
	}

	if (SuitSealIntegrity <= 0.0f && !bTriggeredSealFailure)
	{
		bTriggeredSealFailure = true;
		if (UWorld* World = GetWorld())
		{
			if (AKairoGameMode* GM = World->GetAuthGameMode<AKairoGameMode>())
			{
				GM->CompleteMission(false, TEXT("EXO-SUIT SEALS BREACHED BY TEMPORAL SHEAR"));
			}
		}
	}
}

void ANullWalkerCharacter::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);
	const float FallSpeed = static_cast<float>(FMath::Abs(GetVelocity().Z));
	LandingDipOffset = -FMath::Clamp(FallSpeed / 45.0f, 2.0f, 18.0f);

	if (UWorld* World = GetWorld())
	{
		if (UKairoAcousticSubsystem* AudioSys = World->GetSubsystem<UKairoAcousticSubsystem>())
		{
			AudioSys->TriggerFootstepImpulse(FMath::Clamp(FallSpeed / 550.0f, 0.3f, 1.0f));
		}
	}
}

void ANullWalkerCharacter::UpdateCameraInertia(float DeltaTime)
{
	if (!CameraInertiaRoot || DeltaTime <= 0.0f)
	{
		return;
	}

	const FVector LocalVel = GetActorTransform().InverseTransformVectorNoScale(GetVelocity());
	SmoothedLocalVelocity = FMath::VInterpTo(SmoothedLocalVelocity, LocalVel, DeltaTime, 8.0f);
	LandingDipOffset = FMath::FInterpTo(LandingDipOffset, 0.0f, DeltaTime, 10.0f);

	const float HorizontalSpeed = static_cast<float>(GetVelocity().Size2D());
	float BobZ = 0.0f;
	float BobY = 0.0f;
	if (HorizontalSpeed > 15.0f && GetCharacterMovement() && !GetCharacterMovement()->IsFalling())
	{
		HeadBobPhase += DeltaTime * (HorizontalSpeed / 48.0f);
		const float BobAmplitude = FMath::Clamp(HorizontalSpeed / 360.0f, 0.25f, 1.5f);
		BobZ = FMath::Sin(HeadBobPhase * 2.0f) * 2.2f * BobAmplitude;
		BobY = FMath::Cos(HeadBobPhase) * 1.1f * BobAmplitude;
	}

	const double InertiaBack = FMath::Clamp(-SmoothedLocalVelocity.X * 0.008, -4.0, 4.0);
	const double InertiaStrafe = FMath::Clamp(-SmoothedLocalVelocity.Y * 0.008, -4.0, 4.0) + static_cast<double>(BobY);
	const double TargetZ = 66.0 + static_cast<double>(LandingDipOffset + BobZ);

	CameraInertiaRoot->SetRelativeLocation(FVector(InertiaBack, InertiaStrafe, TargetZ));

	if (FirstPersonCamera)
	{
		const float RollTilt = static_cast<float>(FMath::Clamp(SmoothedLocalVelocity.Y * 0.0035, -1.6, 1.6));
		FirstPersonCamera->SetRelativeRotation(FRotator(0.0f, 0.0f, RollTilt));
	}
}

void ANullWalkerCharacter::UpdateLocalTemporalState(float DeltaTime)
{
	if (const UWorld* World = GetWorld())
	{
		if (const UEntropyWorldSubsystem* EntropySys = World->GetSubsystem<UEntropyWorldSubsystem>())
		{
			CachedLocalTimeScale = EntropySys->GetLocalTimeScaleAt(GetActorLocation());
		}
	}

	if ((IsInsideHarmonicBubble() || IsInsideSafeHarmonicShelter()) && SuitSealIntegrity < 100.0f)
	{
		RepairSuitSeals(DeltaTime * 3.5f);
	}
}

void ANullWalkerCharacter::UpdateExtractionInteraction(float DeltaTime)
{
	if (!bInteractHeld)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	AAmberMomentActor* NearestMoment = nullptr;
	double BestDistSq = TNumericLimits<double>::Max();

	for (TActorIterator<AAmberMomentActor> It(World); It; ++It)
	{
		AAmberMomentActor* Candidate = *It;
		if (!IsValid(Candidate) || Candidate->IsExtracted())
		{
			continue;
		}

		const double DistSq = FVector::DistSquared(GetActorLocation(), Candidate->GetActorLocation());
		const double MaxDistSq = FMath::Square(static_cast<double>(Candidate->GetInteractRadiusCm()));
		if (DistSq <= MaxDistSq && DistSq < BestDistSq)
		{
			BestDistSq = DistSq;
			NearestMoment = Candidate;
		}
	}

	// Also allow [E] pickup of nearby Exo-Suit hardware upgrade modules
	for (TActorIterator<ASuitModulePickupActor> It(World); It; ++It)
	{
		ASuitModulePickupActor* UpgradePod = *It;
		if (!IsValid(UpgradePod) || UpgradePod->IsCollected())
		{
			continue;
		}

		const double DistSq = FVector::DistSquared(GetActorLocation(), UpgradePod->GetActorLocation());
		const double MaxDistSq = FMath::Square(static_cast<double>(UpgradePod->GetInteractRadiusCm()));
		if (DistSq <= MaxDistSq && UpgradePod->CollectUpgradeModule())
		{
			bInteractHeld = false;
			RepairSuitSeals(25.0f);
			ActiveStatusBanner = FString::Printf(TEXT("EXO-SUIT UPGRADE INSTALLED: %s"), *UpgradePod->GetModuleTitle());
			StatusBannerTimer = 4.5f;
			return;
		}
	}

	if (NearestMoment)
	{
		if (NearestMoment->AdvanceExtraction(DeltaTime))
		{
			bInteractHeld = false;
			ActiveStatusBanner = FString::Printf(TEXT("AMBER MOMENT PRESERVED: %s"), *NearestMoment->GetMomentRecord().Title.ToString());
			StatusBannerTimer = 5.0f;

			if (AKairoGameMode* GM = World->GetAuthGameMode<AKairoGameMode>())
			{
				GM->NotifyAmberMomentExtracted(NearestMoment->GetEscapeSequenceDurationSeconds());
			}
		}
		else
		{
			const int32 Pct = FMath::RoundToInt(NearestMoment->GetExtractionProgressAlpha() * 100.0f);
			ActiveStatusBanner = FString::Printf(TEXT("EXTRACTING AMBER MOMENT... %d%%"), Pct);
			StatusBannerTimer = 0.25f;
		}
	}
	else
	{
		for (TActorIterator<AAmberMomentActor> It(World); It; ++It)
		{
			if (IsValid(*It) && !It->IsExtracted() && It->GetExtractionProgressAlpha() > 0.0f)
			{
				It->CancelExtractionProgress();
			}
		}
	}
}

void ANullWalkerCharacter::UpdateAcousticAndFootstepSignals(float DeltaTime)
{
	UWorld* World = GetWorld();
	UKairoAcousticSubsystem* AudioSys = World ? World->GetSubsystem<UKairoAcousticSubsystem>() : nullptr;
	if (!AudioSys)
	{
		return;
	}

	const float HorizontalSpeed = static_cast<float>(GetVelocity().Size2D());
	if (HorizontalSpeed > 20.0f && GetCharacterMovement() && !GetCharacterMovement()->IsFalling())
	{
		FootstepDistanceAccum += HorizontalSpeed * DeltaTime;
		if (FootstepDistanceAccum >= 135.0f)
		{
			FootstepDistanceAccum = 0.0f;
			AudioSys->TriggerFootstepImpulse(FMath::Clamp(HorizontalSpeed / 500.0f, 0.25f, 1.0f));
		}
	}

	if (PhaseResonator)
	{
		const bool bOverheatedNow = PhaseResonator->IsOverheated();
		if (bOverheatedNow && !bWasOverheatedLastTick)
		{
			AudioSys->TriggerThermalSteamVentImpulse();
		}
		bWasOverheatedLastTick = bOverheatedNow;

		AudioSys->UpdateResonatorChannelState(
			PhaseResonator->GetActiveMode(),
			PhaseResonator->IsPrimaryFiring(),
			PhaseResonator->IsHarmonicBubbleActive(),
			CachedLocalTimeScale,
			PhaseResonator->GetThermalLoad() / 100.0f);
	}
}

void ANullWalkerCharacter::HandleSuitUpgradesUpdated(const FExoSuitUpgradeState& Upgrades)
{
	if (PhaseResonator)
	{
		PhaseResonator->ConfigureUpgradeState(Upgrades);
	}
}

void ANullWalkerCharacter::ApplyGlassRainKineticDamage(float DamageAmount, float ImpactSpeedCmPerSec)
{
	PeakGlassRainSpeedCmPerSec = FMath::Max(PeakGlassRainSpeedCmPerSec, ImpactSpeedCmPerSec);
	if (IsInsideHarmonicBubble() || IsInsideSafeHarmonicShelter() || DamageAmount <= 0.0f)
	{
		return;
	}

	SuitSealIntegrity = FMath::Max(0.0f, SuitSealIntegrity - DamageAmount);
	if (GlassRainWarningCooldown <= 0.0f)
	{
		GlassRainWarningCooldown = 0.9f;
		if (UWorld* World = GetWorld())
		{
			if (UKairoAcousticSubsystem* AudioSys = World->GetSubsystem<UKairoAcousticSubsystem>())
			{
				AudioSys->TriggerGlassNeedleImpact();
			}
		}
	}

	ActiveStatusBanner = FString::Printf(TEXT("GLASS-RAIN LACERATION (%.0f cm/s) — HOLD CTRL TO SLOW STRIDE"), ImpactSpeedCmPerSec);
	StatusBannerTimer = 1.5f;
}

void ANullWalkerCharacter::ApplyFlashRustDamage(float DamageAmount)
{
	if (IsInsideHarmonicBubble() || IsInsideSafeHarmonicShelter() || DamageAmount <= 0.0f)
	{
		return;
	}

	SuitSealIntegrity = FMath::Max(0.0f, SuitSealIntegrity - DamageAmount);
	ActiveStatusBanner = TEXT("FLASH-RUST CORROSION — DEPLOY HARMONIC BUBBLE [RMB]");
	StatusBannerTimer = 1.0f;
}

void ANullWalkerCharacter::RepairSuitSeals(float Amount)
{
	if (Amount > 0.0f)
	{
		SuitSealIntegrity = FMath::Min(100.0f, SuitSealIntegrity + Amount);
	}
}

bool ANullWalkerCharacter::IsInsideHarmonicBubble() const
{
	return PhaseResonator && PhaseResonator->IsHarmonicBubbleActive();
}

bool ANullWalkerCharacter::IsInsideSafeHarmonicShelter() const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	const FVector MyLoc = GetActorLocation();
	for (TActorIterator<ASurfaceShelterActor> It(World); It; ++It)
	{
		const ASurfaceShelterActor* Shelter = *It;
		if (!IsValid(Shelter) || !Shelter->IsShelterIntact())
		{
			continue;
		}
		const double SafeRadiusSq = FMath::Square(static_cast<double>(Shelter->GetShelterRadiusCm()));
		if (FVector::DistSquared(MyLoc, Shelter->GetActorLocation()) <= SafeRadiusSq)
		{
			return true;
		}
	}
	return false;
}

FKairoVisorTelemetry ANullWalkerCharacter::BuildVisorTelemetry() const
{
	FKairoVisorTelemetry Out;
	Out.LocalTimeScale = CachedLocalTimeScale;
	Out.SuitSealIntegrity = SuitSealIntegrity;
	Out.PlayerSpeedCmPerSec = static_cast<float>(GetVelocity().Size2D());

	if (const UNullWalkerMovementComponent* MoveComp = Cast<UNullWalkerMovementComponent>(GetCharacterMovement()))
	{
		Out.GlassRainDangerThresholdCmPerSec = MoveComp->GetSafeGlassRainThresholdSpeed();
	}

	if (PhaseResonator)
	{
		Out.CapacitorCharge = PhaseResonator->GetCapacitorCharge();
		Out.ThermalLoad = PhaseResonator->GetThermalLoad();
		Out.bIsOverheated = PhaseResonator->IsOverheated();
		Out.bInsideHarmonicBubble = PhaseResonator->IsHarmonicBubbleActive();
		Out.ActiveMode = PhaseResonator->GetActiveMode();
		Out.bResonatorFiring = PhaseResonator->IsPrimaryFiring();
		Out.bHasBeamTargetLock = PhaseResonator->HasActiveBeamImpact();
		Out.bHasTargetInfo = PhaseResonator->GetTargetedPhysicsTelemetry(
			Out.TargetLabel,
			Out.TargetTimeScale,
			Out.TargetDecayPercent,
			Out.TargetBufferSeconds);
	}

	if (const UWorld* World = GetWorld())
	{
		if (const AKairoGameMode* GM = World->GetAuthGameMode<AKairoGameMode>())
		{
			Out.MissionState = GM->GetMissionState();
			Out.bEscapeCountdownActive = (Out.MissionState == EMissionState::ExtractionEscape);
			Out.EscapeRemainingSeconds = GM->GetEscapeRemainingSeconds();
			Out.CalibrationProgressAlpha = GM->GetCalibrationProgressAlpha();
			Out.ObjectivePrompt = GM->GetCurrentObjectivePrompt();
		}
	}

	Out.bControlsGuideVisible = bControlsGuideVisible;
	Out.bGlassRainSpeedHazard = (GlassRainWarningCooldown > 0.0f);
	Out.StatusBanner = ActiveStatusBanner;
	return Out;
}

void ANullWalkerCharacter::SetGameplayInputSuppressed(bool bSuppressed)
{
	bGameplayInputSuppressed = bSuppressed;
	if (bSuppressed)
	{
		bInteractHeld = false;
		if (PhaseResonator)
		{
			PhaseResonator->SetPrimaryTriggerHeld(false);
			PhaseResonator->SetHarmonicBubbleHeld(false);
		}
		if (UNullWalkerMovementComponent* MoveComp = Cast<UNullWalkerMovementComponent>(GetCharacterMovement()))
		{
			MoveComp->StopMovementImmediately();
			MoveComp->SetSprintActive(false);
			MoveComp->SetSlowStrideActive(false);
			MoveComp->SetMovementMode(MOVE_None);
		}
	}
	else if (UNullWalkerMovementComponent* MoveComp = Cast<UNullWalkerMovementComponent>(GetCharacterMovement()))
	{
		if (MoveComp->MovementMode == MOVE_None)
		{
			MoveComp->SetMovementMode(MOVE_Walking);
		}
	}
}

void ANullWalkerCharacter::OnMoveInput(const FInputActionValue& Value)
{
	if (bGameplayInputSuppressed || !Controller)
	{
		return;
	}
	const FVector2D MoveVec = Value.Get<FVector2D>();

	const FRotator YawRot(0.0f, Controller->GetControlRotation().Yaw, 0.0f);
	const FVector ForwardDir = FRotationMatrix(YawRot).GetUnitAxis(EAxis::X);
	const FVector RightDir = FRotationMatrix(YawRot).GetUnitAxis(EAxis::Y);

	if (!FMath::IsNearlyZero(MoveVec.Y))
	{
		AddMovementInput(ForwardDir, static_cast<float>(MoveVec.Y));
	}
	if (!FMath::IsNearlyZero(MoveVec.X))
	{
		AddMovementInput(RightDir, static_cast<float>(MoveVec.X));
	}
}

void ANullWalkerCharacter::OnLookInput(const FInputActionValue& Value)
{
	if (bGameplayInputSuppressed)
	{
		return;
	}
	const FVector2D LookVec = Value.Get<FVector2D>();
	AddControllerYawInput(static_cast<float>(LookVec.X));
	AddControllerPitchInput(static_cast<float>(LookVec.Y));
}

void ANullWalkerCharacter::OnJumpStarted(const FInputActionValue& Value)
{
	(void)Value;
	if (!bGameplayInputSuppressed)
	{
		Jump();
	}
}

void ANullWalkerCharacter::OnJumpCompleted(const FInputActionValue& Value)
{
	(void)Value;
	StopJumping();
}

void ANullWalkerCharacter::OnSprintStarted(const FInputActionValue& Value)
{
	(void)Value;
	if (!bGameplayInputSuppressed)
	{
		if (UNullWalkerMovementComponent* MoveComp = Cast<UNullWalkerMovementComponent>(GetCharacterMovement()))
		{
			MoveComp->SetSprintActive(true);
		}
	}
}

void ANullWalkerCharacter::OnSprintCompleted(const FInputActionValue& Value)
{
	(void)Value;
	if (UNullWalkerMovementComponent* MoveComp = Cast<UNullWalkerMovementComponent>(GetCharacterMovement()))
	{
		MoveComp->SetSprintActive(false);
	}
}

void ANullWalkerCharacter::OnSlowStrideStarted(const FInputActionValue& Value)
{
	(void)Value;
	if (!bGameplayInputSuppressed)
	{
		if (UNullWalkerMovementComponent* MoveComp = Cast<UNullWalkerMovementComponent>(GetCharacterMovement()))
		{
			MoveComp->SetSlowStrideActive(true);
		}
	}
}

void ANullWalkerCharacter::OnSlowStrideCompleted(const FInputActionValue& Value)
{
	(void)Value;
	if (UNullWalkerMovementComponent* MoveComp = Cast<UNullWalkerMovementComponent>(GetCharacterMovement()))
	{
		MoveComp->SetSlowStrideActive(false);
	}
}

void ANullWalkerCharacter::OnFireStarted(const FInputActionValue& Value)
{
	(void)Value;
	if (!bGameplayInputSuppressed && PhaseResonator)
	{
		PhaseResonator->SetPrimaryTriggerHeld(true);
	}
}

void ANullWalkerCharacter::OnFireCompleted(const FInputActionValue& Value)
{
	(void)Value;
	if (PhaseResonator)
	{
		PhaseResonator->SetPrimaryTriggerHeld(false);
	}
}

void ANullWalkerCharacter::OnBubbleStarted(const FInputActionValue& Value)
{
	(void)Value;
	if (!bGameplayInputSuppressed && PhaseResonator)
	{
		PhaseResonator->SetHarmonicBubbleHeld(true);
	}
}

void ANullWalkerCharacter::OnBubbleCompleted(const FInputActionValue& Value)
{
	(void)Value;
	if (PhaseResonator)
	{
		PhaseResonator->SetHarmonicBubbleHeld(false);
	}
}

void ANullWalkerCharacter::OnInteractStarted(const FInputActionValue& Value)
{
	(void)Value;
	bInteractHeld = !bGameplayInputSuppressed;
}

void ANullWalkerCharacter::OnInteractCompleted(const FInputActionValue& Value)
{
	(void)Value;
	bInteractHeld = false;
	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<AAmberMomentActor> It(World); It; ++It)
		{
			if (IsValid(*It) && !It->IsExtracted())
			{
				It->CancelExtractionProgress();
			}
		}
	}
}

void ANullWalkerCharacter::OnSelectMode1(const FInputActionValue& Value)
{
	(void)Value;
	if (!bGameplayInputSuppressed && PhaseResonator) { PhaseResonator->SetMode(EPhaseResonatorMode::StasisLock); }
}

void ANullWalkerCharacter::OnSelectMode2(const FInputActionValue& Value)
{
	(void)Value;
	if (!bGameplayInputSuppressed && PhaseResonator) { PhaseResonator->SetMode(EPhaseResonatorMode::DeterministicRewind); }
}

void ANullWalkerCharacter::OnSelectMode3(const FInputActionValue& Value)
{
	(void)Value;
	if (!bGameplayInputSuppressed && PhaseResonator) { PhaseResonator->SetMode(EPhaseResonatorMode::HyperEntropy); }
}

void ANullWalkerCharacter::OnSelectMode4(const FInputActionValue& Value)
{
	(void)Value;
	if (!bGameplayInputSuppressed && PhaseResonator) { PhaseResonator->SetMode(EPhaseResonatorMode::HarmonicBubble); }
}

void ANullWalkerCharacter::OnCycleMode(const FInputActionValue& Value)
{
	(void)Value;
	if (!bGameplayInputSuppressed && PhaseResonator) { PhaseResonator->CycleMode(); }
}

void ANullWalkerCharacter::OnToggleControlsGuide(const FInputActionValue& Value)
{
	(void)Value;
	if (!bGameplayInputSuppressed)
	{
		bControlsGuideVisible = !bControlsGuideVisible;
	}
}
