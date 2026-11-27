// Copyright KAIROSTASIS Studio. All Rights Reserved.

#include "Core/KairoPlayerController.h"
#include "Character/NullWalkerCharacter.h"
#include "Core/KairoGameInstance.h"
#include "UI/KairoUISubsystem.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "InputAction.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"

AKairoPlayerController::AKairoPlayerController()
{
	PrimaryActorTick.bCanEverTick = true;
	bShouldPerformFullTickWhenPaused = true;
}

void AKairoPlayerController::BeginPlay()
{
	Super::BeginPlay();

	BuildGlobalInputActions();

	if (ULocalPlayer* LocalPlayer = GetLocalPlayer())
	{
		if (UEnhancedInputLocalPlayerSubsystem* InputSub = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
		{
			if (GlobalInputContext)
			{
				InputSub->AddMappingContext(GlobalInputContext, 10);
			}
		}
	}

	EKairoMapId ActiveMap = EKairoMapId::MainMenu;
	if (const UKairoGameInstance* KairoGI = GetGameInstance<UKairoGameInstance>())
	{
		ActiveMap = KairoGI->GetActiveMapId();
	}
	SyncUIForActiveMap(ActiveMap);
}

void AKairoPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	EKairoMapId ActiveMap = EKairoMapId::MainMenu;
	if (const UKairoGameInstance* KairoGI = GetGameInstance<UKairoGameInstance>())
	{
		ActiveMap = KairoGI->GetActiveMapId();
	}

	const bool bShouldSuppressGameplay = bPauseMenuOpen || bDebriefOpen || (ActiveMap == EKairoMapId::MainMenu);
	if (ANullWalkerCharacter* Walker = Cast<ANullWalkerCharacter>(InPawn))
	{
		Walker->SetGameplayInputSuppressed(bShouldSuppressGameplay);
	}
	ResetIgnoreMoveInput();
	ResetIgnoreLookInput();
	if (bShouldSuppressGameplay)
	{
		SetIgnoreMoveInput(true);
		SetIgnoreLookInput(true);
	}
}

void AKairoPlayerController::BuildGlobalInputActions()
{
	if (GlobalInputContext)
	{
		return;
	}

	GlobalInputContext = NewObject<UInputMappingContext>(this, TEXT("IMC_KairoGlobal"));

	IA_Pause = NewObject<UInputAction>(this, TEXT("IA_GlobalPause"));
	IA_Pause->ValueType = EInputActionValueType::Boolean;
	IA_Pause->bTriggerWhenPaused = true;

	IA_ToggleDiagnostics = NewObject<UInputAction>(this, TEXT("IA_GlobalDiagnostics"));
	IA_ToggleDiagnostics->ValueType = EInputActionValueType::Boolean;
	IA_ToggleDiagnostics->bTriggerWhenPaused = true;

	IA_ToggleGraphicsProfile = NewObject<UInputAction>(this, TEXT("IA_GlobalGraphicsToggle"));
	IA_ToggleGraphicsProfile->ValueType = EInputActionValueType::Boolean;
	IA_ToggleGraphicsProfile->bTriggerWhenPaused = true;

	GlobalInputContext->MapKey(IA_Pause, EKeys::Escape);
	GlobalInputContext->MapKey(IA_Pause, EKeys::P);
	GlobalInputContext->MapKey(IA_ToggleDiagnostics, EKeys::Tab);
	GlobalInputContext->MapKey(IA_ToggleDiagnostics, EKeys::F3);
	GlobalInputContext->MapKey(IA_ToggleGraphicsProfile, EKeys::F8);
}

void AKairoPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	BuildGlobalInputActions();

	if (UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(InputComponent))
	{
		EnhancedInput->BindAction(IA_Pause, ETriggerEvent::Started, this, &AKairoPlayerController::OnPauseAction);
		EnhancedInput->BindAction(IA_ToggleDiagnostics, ETriggerEvent::Started, this, &AKairoPlayerController::OnDiagnosticsAction);
		EnhancedInput->BindAction(IA_ToggleGraphicsProfile, ETriggerEvent::Started, this, &AKairoPlayerController::OnGraphicsToggleAction);
	}
}

void AKairoPlayerController::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (ULocalPlayer* LocalPlayer = GetLocalPlayer())
	{
		if (UKairoUISubsystem* UISys = LocalPlayer->GetSubsystem<UKairoUISubsystem>())
		{
			if (const ANullWalkerCharacter* Walker = Cast<ANullWalkerCharacter>(GetPawn()))
			{
				UISys->UpdateVisorTelemetry(Walker->BuildVisorTelemetry());
			}
			UISys->TickDiagnostics(DeltaTime);
		}
	}
}

void AKairoPlayerController::SyncUIForActiveMap(EKairoMapId ActiveMap)
{
	ULocalPlayer* LocalPlayer = GetLocalPlayer();
	if (!LocalPlayer)
	{
		return;
	}

	UKairoUISubsystem* UISys = LocalPlayer->GetSubsystem<UKairoUISubsystem>();
	if (!UISys)
	{
		return;
	}

	bPauseMenuOpen = false;
	bDebriefOpen = false;
	SetPause(false);

	UISys->HideDebriefScreen();
	UISys->HidePauseMenu();

	if (ActiveMap == EKairoMapId::MainMenu)
	{
		UISys->HideVisorHUD();
		UISys->ShowMainMenu();
		ApplyGameInputMode(true);
	}
	else
	{
		UISys->HideMainMenu();
		UISys->ShowVisorHUD();
		ApplyGameInputMode(false);
	}
}

void AKairoPlayerController::PresentMissionDebrief(const FMissionDebriefStats& DebriefStats)
{
	ULocalPlayer* LocalPlayer = GetLocalPlayer();
	UKairoUISubsystem* UISys = LocalPlayer ? LocalPlayer->GetSubsystem<UKairoUISubsystem>() : nullptr;
	if (!UISys)
	{
		return;
	}

	bDebriefOpen = true;
	bPauseMenuOpen = false;
	SetPause(true);

	UISys->HidePauseMenu();
	UISys->ShowDebriefScreen(DebriefStats);
	ApplyGameInputMode(true);
}

void AKairoPlayerController::TogglePauseMenu()
{
	if (bDebriefOpen)
	{
		return;
	}

	const UKairoGameInstance* KairoGI = GetGameInstance<UKairoGameInstance>();
	if (KairoGI && KairoGI->GetActiveMapId() == EKairoMapId::MainMenu)
	{
		return;
	}

	ULocalPlayer* LocalPlayer = GetLocalPlayer();
	UKairoUISubsystem* UISys = LocalPlayer ? LocalPlayer->GetSubsystem<UKairoUISubsystem>() : nullptr;
	if (!UISys)
	{
		return;
	}

	bPauseMenuOpen = !bPauseMenuOpen;
	SetPause(bPauseMenuOpen);

	if (bPauseMenuOpen)
	{
		UISys->ShowPauseMenu();
		ApplyGameInputMode(true);
	}
	else
	{
		UISys->HidePauseMenu();
		ApplyGameInputMode(false);
	}
}

void AKairoPlayerController::ToggleDiagnosticOverlay()
{
	SetDiagnosticOverlayEnabled(!bDiagnosticsVisible);
}

void AKairoPlayerController::SetDiagnosticOverlayEnabled(bool bEnable)
{
	if (ULocalPlayer* LocalPlayer = GetLocalPlayer())
	{
		if (UKairoUISubsystem* UISys = LocalPlayer->GetSubsystem<UKairoUISubsystem>())
		{
			bDiagnosticsVisible = bEnable;
			UISys->SetDiagnosticOverlayVisible(bDiagnosticsVisible);
		}
	}
}

void AKairoPlayerController::ToggleGraphicsProfile()
{
	if (UKairoGameInstance* KairoGI = GetGameInstance<UKairoGameInstance>())
	{
		const EKairoGraphicsProfile NextProfile = (KairoGI->GetGraphicsProfile() == EKairoGraphicsProfile::LumenHigh)
			? EKairoGraphicsProfile::LumenLite
			: EKairoGraphicsProfile::LumenHigh;
		KairoGI->SetGraphicsProfile(NextProfile);
	}
}

void AKairoPlayerController::ApplyGameInputMode(bool bShowCursorUI)
{
	SetShowMouseCursor(bShowCursorUI);
	ResetIgnoreMoveInput();
	ResetIgnoreLookInput();
	if (bShowCursorUI)
	{
		SetIgnoreMoveInput(true);
		SetIgnoreLookInput(true);
	}

	if (ANullWalkerCharacter* Walker = Cast<ANullWalkerCharacter>(GetPawn()))
	{
		Walker->SetGameplayInputSuppressed(bShowCursorUI);
	}

	if (bShowCursorUI)
	{
		FInputModeGameAndUI Mode;
		Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		SetInputMode(Mode);
	}
	else
	{
		FInputModeGameOnly Mode;
		SetInputMode(Mode);
	}
}

void AKairoPlayerController::OnPauseAction(const FInputActionValue& Value)
{
	(void)Value;
	TogglePauseMenu();
}

void AKairoPlayerController::OnDiagnosticsAction(const FInputActionValue& Value)
{
	(void)Value;
	ToggleDiagnosticOverlay();
}

void AKairoPlayerController::OnGraphicsToggleAction(const FInputActionValue& Value)
{
	(void)Value;
	ToggleGraphicsProfile();
}
