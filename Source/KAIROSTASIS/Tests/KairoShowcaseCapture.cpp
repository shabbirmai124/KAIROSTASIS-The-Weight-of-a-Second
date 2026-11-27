// Copyright KAIROSTASIS Studio. All Rights Reserved.

#include "CoreMinimal.h"
#include "Character/NullWalkerCharacter.h"
#include "Character/PhaseResonatorComponent.h"
#include "Core/KairoGameMode.h"
#include "Core/KairoPlayerController.h"
#include "Core/KairoTypes.h"
#include "Temporal/EntropyWorldSubsystem.h"
#include "CineCameraActor.h"
#include "CineCameraComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

namespace
{
	struct FKairoShowcaseShotSpec
	{
		const TCHAR* Filename;
		EKairoMapId MapId;
		FVector CameraLocation;
		FRotator CameraRotation;
		bool bShowUI;
		bool bShowDiagnostics;
		EPhaseResonatorMode ResonatorMode;
		bool bFireBeam;
		bool bActivateBubble;
		bool bCollapseShelter;
	};

	struct FKairoShowcaseCaptureState
	{
		int32 StageIndex = 0;
		int32 WarmupFrames = 0;
		int32 WaitFlushFrames = 0;
		bool bStageConfigured = false;
		bool bScreenshotRequested = false;
		FString PendingScreenshotPath;
		TWeakObjectPtr<ACineCameraActor> CineCamera;
		TArray<FKairoShowcaseShotSpec> Shots;
	};

	void BuildShowcaseShotList(TArray<FKairoShowcaseShotSpec>& OutShots)
	{
		OutShots.Reset();
		OutShots.Add({ TEXT("01_hero_megalopolis.png"), EKairoMapId::SuspendedMegalopolis, FVector(-2650.0, -720.0, 420.0), FRotator(-10.0f, 16.0f, 0.0f), false, false, EPhaseResonatorMode::StasisLock, false, false, false });
		OutShots.Add({ TEXT("02_stasis_lock_girders.png"), EKairoMapId::SuspendedMegalopolis, FVector(-1720.0, 0.0, 155.0), FRotator(-6.0f, 0.0f, 0.0f), true, false, EPhaseResonatorMode::StasisLock, true, false, false });
		OutShots.Add({ TEXT("03_deterministic_rewind_bridge.png"), EKairoMapId::ChronoTestArena, FVector(-180.0, -700.0, 220.0), FRotator(-12.0f, 0.0f, 0.0f), true, false, EPhaseResonatorMode::DeterministicRewind, true, false, false });
		OutShots.Add({ TEXT("04_hyper_entropy_bulkhead.png"), EKairoMapId::SuspendedMegalopolis, FVector(-140.0, 0.0, 175.0), FRotator(-2.0f, 0.0f, 0.0f), true, false, EPhaseResonatorMode::HyperEntropy, true, false, false });
		OutShots.Add({ TEXT("05_glass_rain_mass_ecs.png"), EKairoMapId::SuspendedMegalopolis, FVector(520.0, 0.0, 175.0), FRotator(5.0f, 4.0f, 0.0f), true, false, EPhaseResonatorMode::StasisLock, false, false, false });
		OutShots.Add({ TEXT("06_flash_rust_harmonic_bubble.png"), EKairoMapId::SuspendedMegalopolis, FVector(1680.0, 0.0, 160.0), FRotator(-4.0f, 0.0f, 0.0f), true, false, EPhaseResonatorMode::HarmonicBubble, false, true, false });
		OutShots.Add({ TEXT("07_amber_moment_vault.png"), EKairoMapId::SuspendedMegalopolis, FVector(2250.0, -210.0, 200.0), FRotator(-6.0f, 3.0f, 0.0f), false, false, EPhaseResonatorMode::StasisLock, false, false, true });
		OutShots.Add({ TEXT("08_diegetic_slate_visor_hud.png"), EKairoMapId::SuspendedMegalopolis, FVector(2450.0, 0.0, 165.0), FRotator(0.0f, 0.0f, 0.0f), true, false, EPhaseResonatorMode::HarmonicBubble, false, true, false });
		OutShots.Add({ TEXT("09_chrono_test_arena.png"), EKairoMapId::ChronoTestArena, FVector(-1650.0, -1450.0, 980.0), FRotator(-26.0f, 38.0f, 0.0f), false, false, EPhaseResonatorMode::StasisLock, false, false, false });
		OutShots.Add({ TEXT("10_architecture_and_telemetry.png"), EKairoMapId::SuspendedMegalopolis, FVector(-1550.0, 0.0, 185.0), FRotator(-4.0f, 4.0f, 0.0f), true, true, EPhaseResonatorMode::StasisLock, false, false, false });
	}

	void CleanupCaptureState(UWorld* World, const TSharedPtr<FKairoShowcaseCaptureState>& State)
	{
		if (State.IsValid() && State->CineCamera.IsValid())
		{
			State->CineCamera->Destroy();
			State->CineCamera.Reset();
		}

		if (World)
		{
			if (AKairoPlayerController* PC = Cast<AKairoPlayerController>(World->GetFirstPlayerController()))
			{
				PC->SetDiagnosticOverlayEnabled(false);
				if (ANullWalkerCharacter* Walker = Cast<ANullWalkerCharacter>(PC->GetPawn()))
				{
					PC->SetViewTarget(Walker);
					if (UPhaseResonatorComponent* Resonator = Walker->GetPhaseResonator())
					{
						Resonator->SetPrimaryTriggerHeld(false);
						Resonator->SetHarmonicBubbleHeld(false);
					}
				}
			}
		}
	}
}

DEFINE_LATENT_AUTOMATION_COMMAND_ONE_PARAMETER(FKairoRunShowcaseCaptureCommand, TSharedPtr<FKairoShowcaseCaptureState>, State);

bool FKairoRunShowcaseCaptureCommand::Update()
{
	UWorld* World = nullptr;
	if (GEngine)
	{
		for (const FWorldContext& Ctx : GEngine->GetWorldContexts())
		{
			if (Ctx.World() && Ctx.World()->IsGameWorld())
			{
				World = Ctx.World();
				break;
			}
		}
	}

	if (!State.IsValid() || !World || State->StageIndex >= State->Shots.Num())
	{
		CleanupCaptureState(World, State);
		return true;
	}

	const FKairoShowcaseShotSpec& Shot = State->Shots[State->StageIndex];
	if (!State->bStageConfigured)
	{
		if (AKairoGameMode* GM = World->GetAuthGameMode<AKairoGameMode>())
		{
			GM->RequestMapTransition(Shot.MapId);
		}

		AKairoPlayerController* PC = Cast<AKairoPlayerController>(World->GetFirstPlayerController());
		ANullWalkerCharacter* Walker = PC ? Cast<ANullWalkerCharacter>(PC->GetPawn()) : nullptr;
		if (Walker)
		{
			Walker->SetGameplayInputSuppressed(false);
			Walker->SetActorLocationAndRotation(Shot.CameraLocation, Shot.CameraRotation);
			PC->SetControlRotation(Shot.CameraRotation);

			if (UPhaseResonatorComponent* Resonator = Walker->GetPhaseResonator())
			{
				Resonator->SetMode(Shot.ResonatorMode);
				Resonator->SetPrimaryTriggerHeld(Shot.bFireBeam);
				Resonator->SetHarmonicBubbleHeld(Shot.bActivateBubble);
			}
		}

		if (Shot.bCollapseShelter)
		{
			if (UEntropyWorldSubsystem* EntropySys = World->GetSubsystem<UEntropyWorldSubsystem>())
			{
				EntropySys->TriggerDestabilizationWave(FVector(2850.0, 0.0, 150.0), 3200.0f, 4500.0f, 45.0f);
			}
			if (AKairoGameMode* GM = World->GetAuthGameMode<AKairoGameMode>())
			{
				GM->NotifyAmberMomentExtracted(45.0f);
			}
		}

		if (PC)
		{
			PC->SetDiagnosticOverlayEnabled(Shot.bShowDiagnostics);

			if (!Shot.bShowUI)
			{
				ACineCameraActor* Cam = State->CineCamera.Get();
				if (!IsValid(Cam))
				{
					Cam = World->SpawnActor<ACineCameraActor>(Shot.CameraLocation, Shot.CameraRotation);
					State->CineCamera = Cam;
					if (Cam && Cam->GetCineCameraComponent())
					{
						Cam->GetCineCameraComponent()->CurrentFocalLength = 35.0f;
						Cam->GetCineCameraComponent()->CurrentAperture = 2.8f;
					}
				}
				else
				{
					Cam->SetActorLocationAndRotation(Shot.CameraLocation, Shot.CameraRotation);
				}

				if (IsValid(Cam))
				{
					PC->SetViewTarget(Cam);
				}
			}
			else if (Walker)
			{
				PC->SetViewTarget(Walker);
			}
		}

		State->bStageConfigured = true;
		State->WarmupFrames = 0;
		State->WaitFlushFrames = 0;
		State->bScreenshotRequested = false;
		State->PendingScreenshotPath.Reset();
		return false;
	}

	// Wait 15 rendered frames so Lumen GI, volumetric fog, Harmonic Bubble dome & beam impacts settle
	State->WarmupFrames++;
	if (!State->bScreenshotRequested && State->WarmupFrames >= 15 && !FScreenshotRequest::IsScreenshotRequested())
	{
		const FString OutputDir = FPaths::Combine(FPaths::ProjectDir(), TEXT("docs"), TEXT("images"));
		IFileManager::Get().MakeDirectory(*OutputDir, true);
		FString OutputPath = FPaths::Combine(OutputDir, Shot.Filename);
		FPaths::NormalizeFilename(OutputPath);

		State->PendingScreenshotPath = OutputPath;
		FScreenshotRequest::RequestScreenshot(OutputPath, Shot.bShowUI, false);
		State->bScreenshotRequested = true;
		return false;
	}

	if (State->bScreenshotRequested)
	{
		State->WaitFlushFrames++;
		const bool bRequestIdle = !FScreenshotRequest::IsScreenshotRequested();
		const bool bFilePresent = !State->PendingScreenshotPath.IsEmpty() && IFileManager::Get().FileExists(*State->PendingScreenshotPath);
		if ((bRequestIdle && bFilePresent) || State->WaitFlushFrames >= 120)
		{
			State->StageIndex++;
			State->bStageConfigured = false;
			State->bScreenshotRequested = false;
		}
	}

	const bool bDone = (State->StageIndex >= State->Shots.Num());
	if (bDone)
	{
		CleanupCaptureState(World, State);
	}
	return bDone;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FKairoShowcaseCaptureTest,
	"Kairo.QA.CaptureShowcase10Images",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FKairoShowcaseCaptureTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	if (!GEngine || !GEngine->GameViewport || IsRunningDedicatedServer() || GIsBuildMachine)
	{
		AddInfo(TEXT("No active GPU GameViewport (e.g. -NullRHI); skipping live 10-image screenshot capture."));
		return true;
	}

	TSharedPtr<FKairoShowcaseCaptureState> State = MakeShared<FKairoShowcaseCaptureState>();
	BuildShowcaseShotList(State->Shots);
	ADD_LATENT_AUTOMATION_COMMAND(FKairoRunShowcaseCaptureCommand(State));
	return true;
}
