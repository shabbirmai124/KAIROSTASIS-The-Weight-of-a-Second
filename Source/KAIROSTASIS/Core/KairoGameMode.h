// Copyright KAIROSTASIS Studio. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Core/KairoTypes.h"
#include "KairoGameMode.generated.h"

class AKairoLevelBootstrapper;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnKairoMissionStateChanged, EMissionState /*NewState*/);

/**
 * Pure C++ GameMode wiring Null-Walker pawn, PlayerController, procedural level
 * bootstrapping, and the start-to-finish mission state machine.
 */
UCLASS()
class KAIROSTASIS_API AKairoGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AKairoGameMode();

	virtual void StartPlay() override;
	virtual void Tick(float DeltaTime) override;

	/** Rebuilds the active world into the requested procedural/data-driven map layout. */
	void RequestMapTransition(EKairoMapId TargetMap);

	/** Advances mission state into timed escape phase upon Amber Moment extraction. */
	void NotifyAmberMomentExtracted(float EscapeDurationSeconds);

	/** Finalizes run as victory or failure and displays Slate debrief overlay. */
	void CompleteMission(bool bSucceeded, const FString& ReasonText);

	/** Resets mission timers and reloads the current active map cleanly. */
	void RestartActiveMission();

	EMissionState GetMissionState() const { return CurrentMissionState; }
	float GetMissionElapsedSeconds() const { return MissionElapsedSeconds; }
	float GetEscapeRemainingSeconds() const { return EscapeRemainingSeconds; }
	float GetCalibrationProgressAlpha() const;
	FString GetCurrentObjectivePrompt() const;
	AKairoLevelBootstrapper* GetLevelBootstrapper() const { return ActiveBootstrapper; }

	FOnKairoMissionStateChanged OnMissionStateChanged;

private:
	EKairoMapId ResolveStartupMapId() const;
	AKairoLevelBootstrapper* EnsureBootstrapper();
	void SetMissionState(EMissionState NewState);

	UPROPERTY()
	TObjectPtr<AKairoLevelBootstrapper> ActiveBootstrapper = nullptr;

	EMissionState CurrentMissionState = EMissionState::OrbitalDropCalibration;
	float CalibrationElapsedSeconds = 0.0f;
	float CalibrationDurationSeconds = 2.5f;
	float MissionElapsedSeconds = 0.0f;
	float EscapeRemainingSeconds = 0.0f;
	int32 SheltersCompromisedThisRun = 0;
};
