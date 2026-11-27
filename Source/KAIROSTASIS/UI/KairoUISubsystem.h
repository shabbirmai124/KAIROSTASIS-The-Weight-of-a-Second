// Copyright KAIROSTASIS Studio. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "Core/KairoTypes.h"
#include "UI/SKairoDiagnosticOverlay.h"
#include "KairoUISubsystem.generated.h"

class SChronoVisorWidget;
class SKairoMainMenuWidget;
class SKairoPauseWidget;
class SKairoDebriefWidget;
class SWidget;

/**
 * Pure C++ LocalPlayerSubsystem managing native Slate overlays directly via
 * UGameViewportClient::AddViewportWidgetContent without UMG Widget Blueprints.
 */
UCLASS()
class KAIROSTASIS_API UKairoUISubsystem : public ULocalPlayerSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	void ShowVisorHUD();
	void HideVisorHUD();

	void ShowMainMenu();
	void HideMainMenu();

	void ShowPauseMenu();
	void HidePauseMenu();

	void ShowDebriefScreen(const FMissionDebriefStats& Stats);
	void HideDebriefScreen();

	void SetDiagnosticOverlayVisible(bool bVisible);

	void UpdateVisorTelemetry(const FKairoVisorTelemetry& InTelemetry);
	void TickDiagnostics(float DeltaTime);

private:
	void AttachWidget(TSharedPtr<SWidget> Widget, int32 ZOrder);
	void DetachWidget(TSharedPtr<SWidget>& Widget);
	FText GetGraphicsProfileText() const;
	FText GetArchiveSummaryText() const;

	void HandleDeployMegalopolis();
	void HandleLaunchTestArena();
	void HandleToggleGraphicsProfile();
	void HandleResumeGame();
	void HandleRetryMission();
	void HandleReturnToMainMenu();
	void HandleQuitGame();

	TSharedPtr<SChronoVisorWidget> VisorWidget;
	TSharedPtr<SKairoMainMenuWidget> MainMenuWidget;
	TSharedPtr<SKairoPauseWidget> PauseWidget;
	TSharedPtr<SKairoDebriefWidget> DebriefWidget;
	TSharedPtr<SKairoDiagnosticOverlay> DiagnosticWidget;

	FKairoVisorTelemetry CachedTelemetry;
	FKairoDiagnosticStats CachedDiagStats;
};
