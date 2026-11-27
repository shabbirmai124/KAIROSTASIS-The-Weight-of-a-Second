// Copyright KAIROSTASIS Studio. All Rights Reserved.

#include "Core/KairoGameMode.h"
#include "Character/NullWalkerCharacter.h"
#include "Core/KairoGameInstance.h"
#include "Core/KairoPlayerController.h"
#include "Environment/SurfaceShelterActor.h"
#include "Maps/KairoLevelBootstrapper.h"
#include "Engine/World.h"
#include "EngineUtils.h"

AKairoGameMode::AKairoGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	DefaultPawnClass = ANullWalkerCharacter::StaticClass();
	PlayerControllerClass = AKairoPlayerController::StaticClass();
	HUDClass = nullptr; // Diegetic Slate UI managed natively by UKairoUISubsystem
}

void AKairoGameMode::StartPlay()
{
	const EKairoMapId StartupMap = ResolveStartupMapId();
	if (UKairoGameInstance* KairoGI = GetGameInstance<UKairoGameInstance>())
	{
		KairoGI->SetActiveMapId(StartupMap);
	}

	if (AKairoLevelBootstrapper* Bootstrapper = EnsureBootstrapper())
	{
		Bootstrapper->BuildMapLayout(StartupMap);
	}

	CalibrationElapsedSeconds = 0.0f;
	MissionElapsedSeconds = 0.0f;
	EscapeRemainingSeconds = 0.0f;
	SheltersCompromisedThisRun = 0;
	SetMissionState(StartupMap == EKairoMapId::SuspendedMegalopolis
		? EMissionState::OrbitalDropCalibration
		: EMissionState::ActiveInvestigation);

	Super::StartPlay();
}

void AKairoGameMode::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (DeltaTime <= 0.0f)
	{
		return;
	}

	if (CurrentMissionState == EMissionState::OrbitalDropCalibration)
	{
		CalibrationElapsedSeconds += DeltaTime;
		if (CalibrationElapsedSeconds >= CalibrationDurationSeconds)
		{
			SetMissionState(EMissionState::ActiveInvestigation);
		}
		return;
	}

	if (CurrentMissionState == EMissionState::ActiveInvestigation || CurrentMissionState == EMissionState::ExtractionEscape)
	{
		MissionElapsedSeconds += DeltaTime;
	}

	if (CurrentMissionState == EMissionState::ExtractionEscape)
	{
		EscapeRemainingSeconds = FMath::Max(0.0f, EscapeRemainingSeconds - DeltaTime);
		if (EscapeRemainingSeconds <= 0.0f)
		{
			CompleteMission(false, TEXT("TEMPORAL COLLAPSE OVERWHELMED THE SECTOR BEFORE EXTRACTION"));
		}
	}
}

void AKairoGameMode::RequestMapTransition(EKairoMapId TargetMap)
{
	if (UKairoGameInstance* KairoGI = GetGameInstance<UKairoGameInstance>())
	{
		KairoGI->SetActiveMapId(TargetMap);
	}

	AKairoLevelBootstrapper* Bootstrapper = EnsureBootstrapper();
	if (Bootstrapper)
	{
		Bootstrapper->BuildMapLayout(TargetMap);
	}

	CalibrationElapsedSeconds = 0.0f;
	MissionElapsedSeconds = 0.0f;
	EscapeRemainingSeconds = 0.0f;
	SheltersCompromisedThisRun = 0;
	SetMissionState(TargetMap == EKairoMapId::SuspendedMegalopolis
		? EMissionState::OrbitalDropCalibration
		: EMissionState::ActiveInvestigation);

	if (UWorld* World = GetWorld())
	{
		if (APlayerController* PC = World->GetFirstPlayerController())
		{
			if (APawn* ExistingPawn = PC->GetPawn())
			{
				ExistingPawn->Destroy();
			}
			if (Bootstrapper && IsValid(Bootstrapper->GetLastSpawnedPlayerStart()))
			{
				RestartPlayerAtPlayerStart(PC, Bootstrapper->GetLastSpawnedPlayerStart());
			}
			else
			{
				RestartPlayer(PC);
			}
			if (TargetMap != EKairoMapId::MainMenu && PC->GetPawn())
			{
				PC->SetViewTarget(PC->GetPawn());
			}
			if (AKairoPlayerController* KairoPC = Cast<AKairoPlayerController>(PC))
			{
				KairoPC->SyncUIForActiveMap(TargetMap);
			}
		}
	}
}

void AKairoGameMode::NotifyAmberMomentExtracted(float EscapeDurationSeconds)
{
	if (CurrentMissionState == EMissionState::MissionComplete || CurrentMissionState == EMissionState::MissionFailed)
	{
		return;
	}

	EscapeRemainingSeconds = FMath::Max(5.0f, EscapeDurationSeconds);
	SetMissionState(EMissionState::ExtractionEscape);

	if (ActiveBootstrapper)
	{
		ActiveBootstrapper->TriggerExtractionAftershock();
	}

	if (const UWorld* World = GetWorld())
	{
		int32 CollapsedNow = 0;
		for (TActorIterator<ASurfaceShelterActor> It(World); It; ++It)
		{
			if (IsValid(*It) && !It->IsShelterIntact())
			{
				CollapsedNow++;
			}
		}
		SheltersCompromisedThisRun = FMath::Max(SheltersCompromisedThisRun, CollapsedNow);
	}
}

void AKairoGameMode::CompleteMission(bool bSucceeded, const FString& ReasonText)
{
	if (CurrentMissionState == EMissionState::MissionComplete || CurrentMissionState == EMissionState::MissionFailed)
	{
		return;
	}

	SetMissionState(bSucceeded ? EMissionState::MissionComplete : EMissionState::MissionFailed);

	if (const UWorld* World = GetWorld())
	{
		int32 CollapsedNow = 0;
		for (TActorIterator<ASurfaceShelterActor> It(World); It; ++It)
		{
			if (IsValid(*It) && !It->IsShelterIntact())
			{
				CollapsedNow++;
			}
		}
		SheltersCompromisedThisRun = FMath::Max(SheltersCompromisedThisRun, CollapsedNow);
	}

	FMissionDebriefStats DebriefStats;
	DebriefStats.bMissionSucceeded = bSucceeded;
	DebriefStats.ExtractionTimeSeconds = MissionElapsedSeconds;
	DebriefStats.SheltersCompromisedThisRun = SheltersCompromisedThisRun;
	DebriefStats.FailureOrCompletionReason = ReasonText;

	if (UKairoGameInstance* KairoGI = GetGameInstance<UKairoGameInstance>())
	{
		KairoGI->RecordRunOutcome(bSucceeded, MissionElapsedSeconds, SheltersCompromisedThisRun);
		DebriefStats.TotalAmberMomentsArchived = KairoGI->GetExtractedMoments().Num();
		DebriefStats.BestExtractionTimeSeconds = KairoGI->GetBestExtractionTimeSeconds();
	}

	if (UWorld* World = GetWorld())
	{
		if (AKairoPlayerController* KairoPC = Cast<AKairoPlayerController>(World->GetFirstPlayerController()))
		{
			if (const ANullWalkerCharacter* Walker = Cast<ANullWalkerCharacter>(KairoPC->GetPawn()))
			{
				DebriefStats.SuitSealIntegrityRemaining = Walker->GetSuitSealIntegrity();
				DebriefStats.RewindSecondsManipulated = Walker->GetRewindSecondsManipulated();
				DebriefStats.PeakGlassRainSpeedCmPerSec = Walker->GetPeakGlassRainSpeedCmPerSec();
			}
			KairoPC->PresentMissionDebrief(DebriefStats);
		}
	}
}

void AKairoGameMode::RestartActiveMission()
{
	EKairoMapId CurrentMap = EKairoMapId::SuspendedMegalopolis;
	if (const UKairoGameInstance* KairoGI = GetGameInstance<UKairoGameInstance>())
	{
		CurrentMap = KairoGI->GetActiveMapId();
	}
	RequestMapTransition(CurrentMap);
}

float AKairoGameMode::GetCalibrationProgressAlpha() const
{
	return FMath::Clamp(CalibrationElapsedSeconds / FMath::Max(0.1f, CalibrationDurationSeconds), 0.0f, 1.0f);
}

FString AKairoGameMode::GetCurrentObjectivePrompt() const
{
	switch (CurrentMissionState)
	{
	case EMissionState::OrbitalDropCalibration:
		return TEXT("CALIBRATING CHRONO-STABILIZER EXO-SUIT VISOR...");
	case EMissionState::ActiveInvestigation:
		return TEXT("TRAVERSE FRACTURED SECTORS & EXTRACT AMBER MOMENT [E]");
	case EMissionState::ExtractionEscape:
		return TEXT("SECTOR DESTABILIZING — REACH ORBITAL TETHER BEACON");
	case EMissionState::MissionComplete:
		return TEXT("AMBER MOMENT ARCHIVED — ORBITAL ASCENT CONFIRMED");
	case EMissionState::MissionFailed:
		return TEXT("EXO-SUIT CRITICAL FAILURE — SIGNAL LOST");
	default:
		return TEXT("STANDBY");
	}
}

void AKairoGameMode::SetMissionState(EMissionState NewState)
{
	if (CurrentMissionState != NewState)
	{
		CurrentMissionState = NewState;
		OnMissionStateChanged.Broadcast(CurrentMissionState);
	}
}

EKairoMapId AKairoGameMode::ResolveStartupMapId() const
{
	if (const UKairoGameInstance* KairoGI = GetGameInstance<UKairoGameInstance>())
	{
		if (KairoGI->GetActiveMapId() != EKairoMapId::MainMenu)
		{
			return KairoGI->GetActiveMapId();
		}
	}

	if (const UWorld* World = GetWorld())
	{
		const FString MapName = World->GetMapName();
		if (MapName.Contains(TEXT("ChronoTestArena")))
		{
			return EKairoMapId::ChronoTestArena;
		}
		if (MapName.Contains(TEXT("SuspendedMegalopolis")))
		{
			return EKairoMapId::SuspendedMegalopolis;
		}
	}

	return EKairoMapId::MainMenu;
}

AKairoLevelBootstrapper* AKairoGameMode::EnsureBootstrapper()
{
	if (IsValid(ActiveBootstrapper))
	{
		return ActiveBootstrapper;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	for (TActorIterator<AKairoLevelBootstrapper> It(World); It; ++It)
	{
		if (IsValid(*It))
		{
			ActiveBootstrapper = *It;
			return ActiveBootstrapper;
		}
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ActiveBootstrapper = World->SpawnActor<AKairoLevelBootstrapper>(AKairoLevelBootstrapper::StaticClass(), FTransform::Identity, SpawnParams);
	return ActiveBootstrapper;
}
