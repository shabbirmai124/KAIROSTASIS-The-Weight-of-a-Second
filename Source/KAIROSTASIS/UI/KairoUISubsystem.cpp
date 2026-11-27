// Copyright KAIROSTASIS Studio. All Rights Reserved.

#include "UI/KairoUISubsystem.h"
#include "Character/NullWalkerCharacter.h"
#include "Character/PhaseResonatorComponent.h"
#include "Core/KairoGameInstance.h"
#include "Core/KairoGameMode.h"
#include "Core/KairoPlayerController.h"
#include "MassSim/GlassRainSubsystem.h"
#include "Temporal/ChronoPhysicsComponent.h"
#include "Temporal/EntropyWorldSubsystem.h"
#include "UI/SChronoVisorWidget.h"
#include "UI/SKairoDebriefWidget.h"
#include "UI/SKairoDiagnosticOverlay.h"
#include "UI/SKairoMainMenuWidget.h"
#include "UI/SKairoPauseWidget.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "Kismet/KismetSystemLibrary.h"

void UKairoUISubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
}

void UKairoUISubsystem::Deinitialize()
{
	HideVisorHUD();
	HideMainMenu();
	HidePauseMenu();
	HideDebriefScreen();
	SetDiagnosticOverlayVisible(false);
	Super::Deinitialize();
}

void UKairoUISubsystem::AttachWidget(TSharedPtr<SWidget> Widget, int32 ZOrder)
{
	if (!Widget.IsValid() || !FSlateApplication::IsInitialized())
	{
		return;
	}

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UGameViewportClient* Viewport = GI->GetGameViewportClient())
		{
			Viewport->AddViewportWidgetContent(Widget.ToSharedRef(), ZOrder);
		}
	}
}

void UKairoUISubsystem::DetachWidget(TSharedPtr<SWidget>& Widget)
{
	if (!Widget.IsValid())
	{
		return;
	}

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UGameViewportClient* Viewport = GI->GetGameViewportClient())
		{
			Viewport->RemoveViewportWidgetContent(Widget.ToSharedRef());
		}
	}
	Widget.Reset();
}

void UKairoUISubsystem::ShowVisorHUD()
{
	if (!VisorWidget.IsValid())
	{
		TWeakObjectPtr<UKairoUISubsystem> WeakThis(this);
		SAssignNew(VisorWidget, SChronoVisorWidget)
			.Telemetry_Lambda([WeakThis]() { return WeakThis.IsValid() ? WeakThis->CachedTelemetry : FKairoVisorTelemetry(); });
		AttachWidget(VisorWidget, 5);
	}
}

void UKairoUISubsystem::HideVisorHUD()
{
	TSharedPtr<SWidget> BasePtr = VisorWidget;
	DetachWidget(BasePtr);
	VisorWidget.Reset();
}

void UKairoUISubsystem::ShowMainMenu()
{
	if (!MainMenuWidget.IsValid())
	{
		TWeakObjectPtr<UKairoUISubsystem> WeakThis(this);
		SAssignNew(MainMenuWidget, SKairoMainMenuWidget)
			.OnDeployMegalopolis(FSimpleDelegate::CreateUObject(this, &UKairoUISubsystem::HandleDeployMegalopolis))
			.OnLaunchTestArena(FSimpleDelegate::CreateUObject(this, &UKairoUISubsystem::HandleLaunchTestArena))
			.OnToggleGraphicsProfile(FSimpleDelegate::CreateUObject(this, &UKairoUISubsystem::HandleToggleGraphicsProfile))
			.OnQuitGame(FSimpleDelegate::CreateUObject(this, &UKairoUISubsystem::HandleQuitGame))
			.GraphicsProfileLabel_Lambda([WeakThis]() { return WeakThis.IsValid() ? WeakThis->GetGraphicsProfileText() : FText::GetEmpty(); })
			.ArchiveSummaryLabel_Lambda([WeakThis]() { return WeakThis.IsValid() ? WeakThis->GetArchiveSummaryText() : FText::GetEmpty(); });
		AttachWidget(MainMenuWidget, 20);
	}
}

void UKairoUISubsystem::HideMainMenu()
{
	TSharedPtr<SWidget> BasePtr = MainMenuWidget;
	DetachWidget(BasePtr);
	MainMenuWidget.Reset();
}

void UKairoUISubsystem::ShowPauseMenu()
{
	if (!PauseWidget.IsValid())
	{
		TWeakObjectPtr<UKairoUISubsystem> WeakThis(this);
		SAssignNew(PauseWidget, SKairoPauseWidget)
			.OnResume(FSimpleDelegate::CreateUObject(this, &UKairoUISubsystem::HandleResumeGame))
			.OnToggleGraphicsProfile(FSimpleDelegate::CreateUObject(this, &UKairoUISubsystem::HandleToggleGraphicsProfile))
			.OnReturnToMenu(FSimpleDelegate::CreateUObject(this, &UKairoUISubsystem::HandleReturnToMainMenu))
			.OnQuitGame(FSimpleDelegate::CreateUObject(this, &UKairoUISubsystem::HandleQuitGame))
			.GraphicsProfileLabel_Lambda([WeakThis]() { return WeakThis.IsValid() ? WeakThis->GetGraphicsProfileText() : FText::GetEmpty(); });
		AttachWidget(PauseWidget, 30);
	}
}

void UKairoUISubsystem::HidePauseMenu()
{
	TSharedPtr<SWidget> BasePtr = PauseWidget;
	DetachWidget(BasePtr);
	PauseWidget.Reset();
}

void UKairoUISubsystem::ShowDebriefScreen(const FMissionDebriefStats& Stats)
{
	HideDebriefScreen();
	SAssignNew(DebriefWidget, SKairoDebriefWidget)
		.Stats(Stats)
		.OnRetryMission(FSimpleDelegate::CreateUObject(this, &UKairoUISubsystem::HandleRetryMission))
		.OnSwitchToTestArena(FSimpleDelegate::CreateUObject(this, &UKairoUISubsystem::HandleLaunchTestArena))
		.OnReturnToMenu(FSimpleDelegate::CreateUObject(this, &UKairoUISubsystem::HandleReturnToMainMenu));
	AttachWidget(DebriefWidget, 35);
}

void UKairoUISubsystem::HideDebriefScreen()
{
	TSharedPtr<SWidget> BasePtr = DebriefWidget;
	DetachWidget(BasePtr);
	DebriefWidget.Reset();
}

void UKairoUISubsystem::SetDiagnosticOverlayVisible(bool bVisible)
{
	if (bVisible && !DiagnosticWidget.IsValid())
	{
		TWeakObjectPtr<UKairoUISubsystem> WeakThis(this);
		SAssignNew(DiagnosticWidget, SKairoDiagnosticOverlay)
			.Stats_Lambda([WeakThis]() { return WeakThis.IsValid() ? WeakThis->CachedDiagStats : FKairoDiagnosticStats(); });
		AttachWidget(DiagnosticWidget, 40);
	}
	else if (!bVisible && DiagnosticWidget.IsValid())
	{
		TSharedPtr<SWidget> BasePtr = DiagnosticWidget;
		DetachWidget(BasePtr);
		DiagnosticWidget.Reset();
	}
}

void UKairoUISubsystem::UpdateVisorTelemetry(const FKairoVisorTelemetry& InTelemetry)
{
	CachedTelemetry = InTelemetry;
}

void UKairoUISubsystem::TickDiagnostics(float DeltaTime)
{
	if (!DiagnosticWidget.IsValid())
	{
		return;
	}

	const float ClampedDelta = FMath::Max(0.0001f, DeltaTime);
	CachedDiagStats.FrameTimeMs = FMath::FInterpTo(CachedDiagStats.FrameTimeMs, ClampedDelta * 1000.0f, ClampedDelta, 5.0f);
	CachedDiagStats.FPS = 1000.0f / FMath::Max(0.1f, CachedDiagStats.FrameTimeMs);
	CachedDiagStats.ResonatorThermalLoad = CachedTelemetry.ThermalLoad;

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (const UEntropyWorldSubsystem* EntropySys = World->GetSubsystem<UEntropyWorldSubsystem>())
	{
		CachedDiagStats.ActiveTemporalZones = EntropySys->GetActiveZoneCount();
	}
	if (const UGlassRainSubsystem* RainSys = World->GetSubsystem<UGlassRainSubsystem>())
	{
		CachedDiagStats.ActiveMassDroplets = RainSys->GetActiveDropletCount();
	}

	int32 ChronoCount = 0;
	SIZE_T TotalRingBytes = 0;
	for (TActorIterator<AActor> It(World); It; ++It)
	{
		if (const UChronoPhysicsComponent* Chrono = It->FindComponentByClass<UChronoPhysicsComponent>())
		{
			ChronoCount++;
			TotalRingBytes += Chrono->GetRingBufferMemoryBytes();
		}
	}
	CachedDiagStats.ChronoPhysicsComponents = ChronoCount;
	CachedDiagStats.RewindRingBufferKB = static_cast<float>(TotalRingBytes) / 1024.0f;
}

FText UKairoUISubsystem::GetGraphicsProfileText() const
{
	const UKairoGameInstance* GI = Cast<UKairoGameInstance>(GetGameInstance());
	const bool bHigh = (!GI || GI->GetGraphicsProfile() == EKairoGraphicsProfile::LumenHigh);
	return FText::FromString(bHigh ? TEXT("ACTIVE PROFILE: LUMEN ULTRA + MEGALIGHTS") : TEXT("ACTIVE PROFILE: LUMEN LITE (60 FPS)"));
}

FText UKairoUISubsystem::GetArchiveSummaryText() const
{
	if (const UKairoGameInstance* GI = Cast<UKairoGameInstance>(GetGameInstance()))
	{
		return FText::FromString(FString::Printf(
			TEXT("ORBITAL ARCHIVE: %d AMBER | REWIND BUFFER: %.1fs | ENCLAVES LOST: %d"),
			GI->GetExtractedMoments().Num(),
			static_cast<float>(GI->GetSuitUpgrades().RewindBufferCapacitySnapshots) / 60.0f,
			GI->GetTotalSurfaceSheltersDestabilized()));
	}
	return FText::FromString(TEXT("ORBITAL ARCHIVE: 0 AMBER | BUFFER: 10.0s"));
}

void UKairoUISubsystem::HandleDeployMegalopolis()
{
	if (UWorld* World = GetWorld())
	{
		if (AKairoGameMode* GM = World->GetAuthGameMode<AKairoGameMode>())
		{
			GM->RequestMapTransition(EKairoMapId::SuspendedMegalopolis);
		}
	}
}

void UKairoUISubsystem::HandleLaunchTestArena()
{
	if (UWorld* World = GetWorld())
	{
		if (AKairoGameMode* GM = World->GetAuthGameMode<AKairoGameMode>())
		{
			GM->RequestMapTransition(EKairoMapId::ChronoTestArena);
		}
	}
}

void UKairoUISubsystem::HandleToggleGraphicsProfile()
{
	if (UKairoGameInstance* GI = Cast<UKairoGameInstance>(GetGameInstance()))
	{
		const EKairoGraphicsProfile NextProfile = (GI->GetGraphicsProfile() == EKairoGraphicsProfile::LumenHigh)
			? EKairoGraphicsProfile::LumenLite
			: EKairoGraphicsProfile::LumenHigh;
		GI->SetGraphicsProfile(NextProfile);
	}
}

void UKairoUISubsystem::HandleResumeGame()
{
	if (const ULocalPlayer* LP = GetLocalPlayer())
	{
		if (AKairoPlayerController* PC = Cast<AKairoPlayerController>(LP->GetPlayerController(GetWorld())))
		{
			PC->TogglePauseMenu();
		}
	}
}

void UKairoUISubsystem::HandleRetryMission()
{
	if (UWorld* World = GetWorld())
	{
		if (AKairoGameMode* GM = World->GetAuthGameMode<AKairoGameMode>())
		{
			GM->RestartActiveMission();
		}
	}
}

void UKairoUISubsystem::HandleReturnToMainMenu()
{
	if (UWorld* World = GetWorld())
	{
		if (AKairoGameMode* GM = World->GetAuthGameMode<AKairoGameMode>())
		{
			GM->RequestMapTransition(EKairoMapId::MainMenu);
		}
	}
}

void UKairoUISubsystem::HandleQuitGame()
{
	if (const ULocalPlayer* LP = GetLocalPlayer())
	{
		UKismetSystemLibrary::QuitGame(GetWorld(), LP->GetPlayerController(GetWorld()), EQuitPreference::Quit, false);
	}
}
