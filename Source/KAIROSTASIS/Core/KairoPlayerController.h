// Copyright KAIROSTASIS Studio. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Core/KairoTypes.h"
#include "KairoPlayerController.generated.h"

class UInputMappingContext;
class UInputAction;
struct FInputActionValue;

/**
 * Pure C++ PlayerController managing global Enhanced Input bindings (Pause, Diagnostics [Tab/F3],
 * Graphics Profile [F8]), cursor capture, and UKairoUISubsystem Slate lifecycle.
 */
UCLASS()
class KAIROSTASIS_API AKairoPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AKairoPlayerController();

	virtual void BeginPlay() override;
	virtual void OnPossess(APawn* InPawn) override;
	virtual void SetupInputComponent() override;
	virtual void Tick(float DeltaTime) override;

	/** Synchronizes Slate viewport overlays when transitioning between maps. */
	void SyncUIForActiveMap(EKairoMapId ActiveMap);

	/** Presents mission victory or death debrief screen and pauses simulation. */
	void PresentMissionDebrief(const FMissionDebriefStats& DebriefStats);

	/** Toggles pause menu and cursor capture cleanly. */
	void TogglePauseMenu();

	/** Toggles the real-time diagnostic performance/physics overlay. */
	void ToggleDiagnosticOverlay();

	/** Explicitly enables or disables the real-time diagnostic overlay. */
	void SetDiagnosticOverlayEnabled(bool bEnable);

	/** Switches graphics profile between Lumen High and Lumen Lite. */
	void ToggleGraphicsProfile();

private:
	void BuildGlobalInputActions();
	void ApplyGameInputMode(bool bShowCursorUI);
	void OnPauseAction(const FInputActionValue& Value);
	void OnDiagnosticsAction(const FInputActionValue& Value);
	void OnGraphicsToggleAction(const FInputActionValue& Value);

	UPROPERTY()
	TObjectPtr<UInputMappingContext> GlobalInputContext = nullptr;

	UPROPERTY()
	TObjectPtr<UInputAction> IA_Pause = nullptr;

	UPROPERTY()
	TObjectPtr<UInputAction> IA_ToggleDiagnostics = nullptr;

	UPROPERTY()
	TObjectPtr<UInputAction> IA_ToggleGraphicsProfile = nullptr;

	bool bPauseMenuOpen = false;
	bool bDiagnosticsVisible = false;
	bool bDebriefOpen = false;
};
