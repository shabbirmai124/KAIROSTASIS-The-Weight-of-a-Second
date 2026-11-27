// Copyright KAIROSTASIS Studio. All Rights Reserved.

#include "CoreMinimal.h"
#include "Audio/KairoAcousticSubsystem.h"
#include "Audio/KairoProceduralAudioSynth.h"
#include "Character/PhaseResonatorComponent.h"
#include "Core/KairoGameInstance.h"
#include "Core/KairoGameMode.h"
#include "Core/KairoTypes.h"
#include "Environment/FlashRustHazardActor.h"
#include "Environment/FractureStructureActor.h"
#include "Environment/SurfaceShelterActor.h"
#include "MassSim/GlassRainSubsystem.h"
#include "Rendering/KairoProceduralMeshLib.h"
#include "Rendering/KairoProceduralTextureLib.h"
#include "ProceduralMeshComponent.h"
#include "Temporal/ChronoPhysicsComponent.h"
#include "Temporal/EntropyWorldSubsystem.h"
#include "UI/SChronoVisorWidget.h"
#include "UI/SKairoMainMenuWidget.h"
#include "UI/SKairoPauseWidget.h"
#include "UI/SKairoDebriefWidget.h"
#include "UI/SKairoDiagnosticOverlay.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"

#if WITH_EDITOR
#include "Tests/AutomationEditorCommon.h"
#endif

namespace
{
	UWorld* AcquireTestWorld(bool& bOutCreatedEditorMap)
	{
		bOutCreatedEditorMap = false;
#if WITH_EDITOR
		if (UWorld* EditorWorld = FAutomationEditorCommonUtils::CreateNewMap())
		{
			bOutCreatedEditorMap = true;
			return EditorWorld;
		}
#endif
		if (GEngine)
		{
			for (const FWorldContext& Ctx : GEngine->GetWorldContexts())
			{
				if (UWorld* Existing = Ctx.World())
				{
					return Existing;
				}
			}
		}
		return nullptr;
	}

	void ReleaseTestWorld(bool bCreatedEditorMap)
	{
#if WITH_EDITOR
		if (bCreatedEditorMap)
		{
			FAutomationEditorCommonUtils::DestroyCurrentWorld();
		}
#else
		(void)bCreatedEditorMap;
#endif
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FKairoTemporalZonePriorityTest,
	"Kairo.Temporal.ZonePriorityAndFalloff",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FKairoTemporalZonePriorityTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	bool bCreatedMap = false;
	UWorld* World = AcquireTestWorld(bCreatedMap);
	TestNotNull(TEXT("Valid test world required"), World);
	if (!World)
	{
		return false;
	}

	UEntropyWorldSubsystem* EntropySys = World->GetSubsystem<UEntropyWorldSubsystem>();
	TestNotNull(TEXT("EntropyWorldSubsystem available"), EntropySys);
	if (!EntropySys)
	{
		ReleaseTestWorld(bCreatedMap);
		return false;
	}

	EntropySys->ClearAllTemporalZones();
	const int32 RustZoneId = EntropySys->RegisterTemporalZone(FVector::ZeroVector, 600.0f, 5000.0f, 5, 50.0f);
	const int32 BubbleZoneId = EntropySys->RegisterTemporalZone(FVector::ZeroVector, 300.0f, 1.0f, 100, 20.0f);

	const float InsideBubbleScale = EntropySys->GetLocalTimeScaleAt(FVector(50.0, 0.0, 0.0));
	const float OutsideBubbleInsideRustScale = EntropySys->GetLocalTimeScaleAt(FVector(450.0, 0.0, 0.0));
	const float FarAmbientScale = EntropySys->GetLocalTimeScaleAt(FVector(2500.0, 0.0, 0.0));

	TestEqual(TEXT("High-priority Harmonic Bubble overrides Flash-Rust"), InsideBubbleScale, 1.0f, 0.01f);
	TestEqual(TEXT("Outside bubble inside Flash-Rust evaluates 5000x"), OutsideBubbleInsideRustScale, 5000.0f, 1.0f);
	TestEqual(TEXT("Far ambient world returns 1.0x"), FarAmbientScale, 1.0f, 0.001f);

	EntropySys->RemoveTemporalZone(BubbleZoneId);
	EntropySys->RemoveTemporalZone(RustZoneId);
	ReleaseTestWorld(bCreatedMap);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FKairoRingBufferRewindTest,
	"Kairo.Physics.RingBufferZeroAllocAndRewindPrecision",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FKairoRingBufferRewindTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	bool bCreatedMap = false;
	UWorld* World = AcquireTestWorld(bCreatedMap);
	TestNotNull(TEXT("Valid test world required"), World);
	if (!World)
	{
		return false;
	}

	AActor* TestActor = World->SpawnActor<AActor>(AActor::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
	TestNotNull(TEXT("TestActor spawned"), TestActor);
	if (!TestActor)
	{
		ReleaseTestWorld(bCreatedMap);
		return false;
	}

	UStaticMeshComponent* MeshComp = NewObject<UStaticMeshComponent>(TestActor);
	TestActor->SetRootComponent(MeshComp);
	MeshComp->RegisterComponent();

	UChronoPhysicsComponent* Chrono = NewObject<UChronoPhysicsComponent>(TestActor);
	Chrono->RegisterComponent();
	Chrono->SetTargetPrimitive(MeshComp);

	const SIZE_T InitialBytes = Chrono->GetRingBufferMemoryBytes();
	TestTrue(TEXT("Ring-buffer pre-allocated"), InitialBytes > 0);

	for (int32 Step = 0; Step < 30; ++Step)
	{
		MeshComp->SetWorldLocation(FVector(static_cast<double>(Step) * 10.0, 0.0, 0.0));
		Chrono->EvaluateChronoStep(1.0f / 60.0f, 1.0f);
	}

	const SIZE_T PostRecordBytes = Chrono->GetRingBufferMemoryBytes();
	TestEqual(TEXT("Zero heap allocations during snapshot recording"), PostRecordBytes, InitialBytes);
	TestEqual(TEXT("30 snapshots recorded"), Chrono->GetStoredSnapshotCount(), 30);

	// Step rewind backwards ~15 frames
	Chrono->EvaluateChronoStep(0.25f, -1.0f);
	const double RewoundX = MeshComp->GetComponentLocation().X;
	TestTrue(TEXT("Rewind pulls primitive backwards along recorded trajectory"), RewoundX < 280.0 && RewoundX >= 0.0);

	TestActor->Destroy();
	ReleaseTestWorld(bCreatedMap);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FKairoStasisMomentumTest,
	"Kairo.Physics.StasisMomentumSaveAndRestore",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FKairoStasisMomentumTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	bool bCreatedMap = false;
	UWorld* World = AcquireTestWorld(bCreatedMap);
	if (!World)
	{
		return false;
	}

	AActor* TestActor = World->SpawnActor<AActor>(AActor::StaticClass(), FVector(0.0, 0.0, 300.0), FRotator::ZeroRotator);
	UStaticMeshComponent* MeshComp = NewObject<UStaticMeshComponent>(TestActor);
	TestActor->SetRootComponent(MeshComp);
	if (UStaticMesh* CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")))
	{
		MeshComp->SetStaticMesh(CubeMesh);
	}
	MeshComp->SetMobility(EComponentMobility::Movable);
	MeshComp->RegisterComponent();
	MeshComp->SetCollisionProfileName(TEXT("PhysicsActor"));
	MeshComp->SetSimulatePhysics(true);
	MeshComp->SetPhysicsLinearVelocity(FVector(120.0, 0.0, -340.0));

	UChronoPhysicsComponent* Chrono = NewObject<UChronoPhysicsComponent>(TestActor);
	Chrono->RegisterComponent();
	Chrono->SetTargetPrimitive(MeshComp);

	Chrono->EvaluateChronoStep(1.0f / 60.0f, 0.0f);
	TestTrue(TEXT("Chrono component enters Stasis Lock"), Chrono->IsInStasisLock());
	TestFalse(TEXT("Physics simulation paused during Stasis Lock"), MeshComp->IsSimulatingPhysics());

	Chrono->EvaluateChronoStep(1.0f / 60.0f, 1.0f);
	TestFalse(TEXT("Chrono component exits Stasis Lock"), Chrono->IsInStasisLock());
	TestTrue(TEXT("Physics simulation restored on Stasis release"), MeshComp->IsSimulatingPhysics());

	TestActor->Destroy();
	ReleaseTestWorld(bCreatedMap);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FKairoHyperEntropyCollapseTest,
	"Kairo.Physics.HyperEntropyDecayAndCollapse",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FKairoHyperEntropyCollapseTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	bool bCreatedMap = false;
	UWorld* World = AcquireTestWorld(bCreatedMap);
	if (!World)
	{
		return false;
	}

	AActor* TestActor = World->SpawnActor<AActor>(AActor::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
	UStaticMeshComponent* MeshComp = NewObject<UStaticMeshComponent>(TestActor);
	TestActor->SetRootComponent(MeshComp);
	MeshComp->RegisterComponent();

	UChronoPhysicsComponent* Chrono = NewObject<UChronoPhysicsComponent>(TestActor);
	Chrono->RegisterComponent();
	Chrono->SetTargetPrimitive(MeshComp);

	bool bCollapseBroadcasted = false;
	Chrono->OnStructuralCollapse.AddLambda([&bCollapseBroadcasted](AActor*) { bCollapseBroadcasted = true; });

	for (int32 i = 0; i < 240; ++i)
	{
		Chrono->EvaluateChronoStep(1.0f / 60.0f, 10000.0f);
	}

	TestEqual(TEXT("Decay reaches 1.0 under Hyper-Entropy"), Chrono->GetCurrentDecay(), 1.0f, 0.001f);
	TestTrue(TEXT("HasCollapsed flag raised"), Chrono->HasCollapsed());
	TestTrue(TEXT("OnStructuralCollapse delegate broadcast"), bCollapseBroadcasted);

	TestActor->Destroy();
	ReleaseTestWorld(bCreatedMap);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FKairoGlassRainThresholdTest,
	"Kairo.MassSim.GlassRainRelativeVelocityDamage",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FKairoGlassRainThresholdTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	const float SlowStrideDmg = UGlassRainSubsystem::EvaluateRelativeImpactDamage(155.0f, 0.0f, 0.016f, 280.0f);
	const float SprintDmg = UGlassRainSubsystem::EvaluateRelativeImpactDamage(640.0f, 0.0f, 0.016f, 280.0f);
	const float UnfrozenRainDmg = UGlassRainSubsystem::EvaluateRelativeImpactDamage(640.0f, 1.0f, 0.016f, 280.0f);

	TestEqual(TEXT("Slow-stride below 280 cm/s takes zero laceration damage"), SlowStrideDmg, 0.0f, 0.0001f);
	TestTrue(TEXT("Sprinting above 280 cm/s through frozen 0.0x rain deals kinetic damage"), SprintDmg > 0.0f);
	TestEqual(TEXT("Normal 1.0x unfrozen rain does not deal frozen-needle laceration"), UnfrozenRainDmg, 0.0f, 0.0001f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FKairoProceduralPBRTexturesTest,
	"Kairo.Rendering.ProceduralPBRTexturesValid",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FKairoProceduralPBRTexturesTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	const FKairoPBRTextureSet ConcreteSet = FKairoProceduralTextureLib::GenerateSurfaceTextureSet(GetTransientPackage(), EKairoSurfaceKind::BrutalistConcrete, 64);
	const FKairoPBRTextureSet TitaniumSet = FKairoProceduralTextureLib::GenerateSurfaceTextureSet(GetTransientPackage(), EKairoSurfaceKind::BrushedTitanium, 64);

	TestNotNull(TEXT("Concrete BaseColor generated"), ConcreteSet.BaseColor);
	TestNotNull(TEXT("Concrete NormalMap generated"), ConcreteSet.NormalMap);
	TestNotNull(TEXT("Concrete PackedORM generated"), ConcreteSet.PackedORM);
	TestNotNull(TEXT("Titanium BaseColor generated"), TitaniumSet.BaseColor);

	const float FbmVal = FKairoProceduralTextureLib::EvaluateTileableFBM(0.25f, 0.75f, 8, 3, 42u);
	TestTrue(TEXT("Tileable FBM stays bounded in [0, 1]"), FbmVal >= 0.0f && FbmVal <= 1.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FKairoAcousticDilationTest,
	"Kairo.Audio.AcousticDilationRatioBounds",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FKairoAcousticDilationTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	float SlowPitch = 0.0f;
	float SlowLowPass = 0.0f;
	UKairoAcousticSubsystem::ComputeAcousticDilationParameters(0.05f, 1.0f, SlowPitch, SlowLowPass);

	float FastPitch = 0.0f;
	float FastLowPass = 0.0f;
	UKairoAcousticSubsystem::ComputeAcousticDilationParameters(500.0f, 1.0f, FastPitch, FastLowPass);

	TestTrue(TEXT("Slow-time source lowers pitch below normal"), SlowPitch < 1.0f && SlowPitch >= 0.25f);
	TestTrue(TEXT("Hyper-time source raises pitch above normal"), FastPitch > 1.0f && FastPitch <= 3.0f);
	TestTrue(TEXT("Low-pass cutoff scales monotonically with dilation"), SlowLowPass < FastLowPass);

	TArray<uint8> PCMBytes;
	FKairoProceduralAudioSynth::SynthesizePCMBuffer(EKairoSynthSoundKind::ResonatorStasis, 24000, 0.1f, PCMBytes);
	TestTrue(TEXT("Procedural PCM synthesizer emits valid 16-bit audio bytes"), PCMBytes.Num() >= 4000);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FKairoSlateWidgetsTest,
	"Kairo.UI.SlateWidgetsConstructAndTeardownClean",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FKairoSlateWidgetsTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	if (!FSlateApplication::IsInitialized())
	{
		AddInfo(TEXT("SlateApplication not initialized in headless runner; skipping Slate widget allocation."));
		return true;
	}

	TSharedRef<SChronoVisorWidget> Visor = SNew(SChronoVisorWidget);
	TSharedRef<SKairoMainMenuWidget> Menu = SNew(SKairoMainMenuWidget);
	TSharedRef<SKairoPauseWidget> Pause = SNew(SKairoPauseWidget);
	TSharedRef<SKairoDebriefWidget> Debrief = SNew(SKairoDebriefWidget);
	TSharedRef<SKairoDiagnosticOverlay> Diag = SNew(SKairoDiagnosticOverlay);

	TestTrue(TEXT("All 5 pure C++ Slate widgets constructed safely"),
		Visor->GetType() != NAME_None &&
		Menu->GetType() != NAME_None &&
		Pause->GetType() != NAME_None &&
		Debrief->GetType() != NAME_None &&
		Diag->GetType() != NAME_None);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FKairoMissionStateMachineTest,
	"Kairo.Gameplay.FullVerticalSliceMissionStateMachine",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FKairoMissionStateMachineTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	bool bCreatedMap = false;
	UWorld* World = AcquireTestWorld(bCreatedMap);
	if (!World)
	{
		return false;
	}

	AKairoGameMode* GM = World->SpawnActor<AKairoGameMode>(AKairoGameMode::StaticClass(), FTransform::Identity);
	TestNotNull(TEXT("AKairoGameMode spawned"), GM);
	if (!GM)
	{
		ReleaseTestWorld(bCreatedMap);
		return false;
	}

	GM->NotifyAmberMomentExtracted(45.0f);
	TestEqual(TEXT("Amber extraction transitions mission into ExtractionEscape"), GM->GetMissionState(), EMissionState::ExtractionEscape);
	TestEqual(TEXT("Escape timer initialized to 45s"), GM->GetEscapeRemainingSeconds(), 45.0f, 0.1f);

	GM->CompleteMission(true, TEXT("TEST_COMPLETE"));
	TestEqual(TEXT("Reaching beacon transitions mission into MissionComplete"), GM->GetMissionState(), EMissionState::MissionComplete);

	GM->Destroy();
	ReleaseTestWorld(bCreatedMap);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FKairoVaultDoorCollapseTest,
	"Kairo.Environment.VaultDoorCollapseUnblocksPath",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FKairoVaultDoorCollapseTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	bool bCreatedMap = false;
	UWorld* World = AcquireTestWorld(bCreatedMap);
	if (!World)
	{
		return false;
	}

	AFractureStructureActor* VaultDoor = World->SpawnActor<AFractureStructureActor>(FVector::ZeroVector, FRotator::ZeroRotator);
	TestNotNull(TEXT("VaultDoor spawned"), VaultDoor);
	if (!VaultDoor)
	{
		ReleaseTestWorld(bCreatedMap);
		return false;
	}

	VaultDoor->ConfigureStructure(FVector(0.55, 4.2, 3.8), false, 3.0f);
	UChronoPhysicsComponent* Chrono = VaultDoor->GetChronoPhysicsComponent();
	TestNotNull(TEXT("ChronoPhysicsComponent active on VaultDoor"), Chrono);

	if (Chrono)
	{
		for (int32 Step = 0; Step < 240; ++Step)
		{
			Chrono->EvaluateChronoStep(1.0f / 60.0f, 10000.0f);
		}
		TestTrue(TEXT("VaultDoor transitions to collapsed state under Hyper-Entropy"), Chrono->HasCollapsed());
	}

	if (UStaticMeshComponent* BlockerMesh = VaultDoor->GetFallbackMeshComponent())
	{
		TestEqual(TEXT("Main resting barrier disables blocking collision after shattering into debris"),
			static_cast<int32>(BlockerMesh->GetCollisionEnabled()),
			static_cast<int32>(ECollisionEnabled::NoCollision));
	}

	VaultDoor->Destroy();
	ReleaseTestWorld(bCreatedMap);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FKairoProceduralMeshLibTest,
	"Kairo.Rendering.ProceduralMeshGeometryValid",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FKairoProceduralMeshLibTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	bool bCreatedMap = false;
	UWorld* World = AcquireTestWorld(bCreatedMap);
	if (!World)
	{
		return false;
	}

	AActor* HostActor = World->SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity);
	UProceduralMeshComponent* ProcMesh = NewObject<UProceduralMeshComponent>(HostActor);
	HostActor->SetRootComponent(ProcMesh);
	ProcMesh->RegisterComponent();

	FKairoProceduralMeshLib::BuildIBeamGirderMesh(ProcMesh, FVector(200.0, 60.0, 30.0), 160.0f, true, nullptr);
	TestTrue(TEXT("I-beam girder generates valid mesh section"), ProcMesh->GetNumSections() > 0 && ProcMesh->GetProcMeshSection(0) != nullptr && ProcMesh->GetProcMeshSection(0)->ProcVertexBuffer.Num() >= 24);

	FKairoProceduralMeshLib::BuildFlutedButtressMesh(ProcMesh, FVector(80.0, 80.0, 300.0), 200.0f, true, nullptr);
	TestTrue(TEXT("Fluted buttress generates valid multi-rib vertices"), ProcMesh->GetProcMeshSection(0) != nullptr && ProcMesh->GetProcMeshSection(0)->ProcVertexBuffer.Num() >= 48);

	HostActor->Destroy();
	ReleaseTestWorld(bCreatedMap);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FKairoSurfaceShelterMoralTest,
	"Kairo.Environment.SurfaceShelterMoralDestabilization",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FKairoSurfaceShelterMoralTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	bool bCreatedMap = false;
	UWorld* World = AcquireTestWorld(bCreatedMap);
	if (!World)
	{
		return false;
	}

	UEntropyWorldSubsystem* EntropySys = World->GetSubsystem<UEntropyWorldSubsystem>();
	TestNotNull(TEXT("EntropyWorldSubsystem available"), EntropySys);

	ASurfaceShelterActor* Shelter = World->SpawnActor<ASurfaceShelterActor>(FVector(500.0, 0.0, 0.0), FRotator::ZeroRotator);
	TestNotNull(TEXT("SurfaceShelterActor spawned"), Shelter);
	if (!Shelter || !EntropySys)
	{
		ReleaseTestWorld(bCreatedMap);
		return false;
	}

	TestTrue(TEXT("Surface shelter initially intact"), Shelter->IsShelterIntact());
	TestEqual(TEXT("Intact shelter projects 1.0x safe time"), EntropySys->GetLocalTimeScaleAt(FVector(500.0, 0.0, 0.0)), 1.0f, 0.01f);

	EntropySys->TriggerDestabilizationWave(FVector(700.0, 0.0, 0.0), 1200.0f, 4500.0f, 30.0f);
	TestFalse(TEXT("Destabilization wave compromises habitable shelter shield"), Shelter->IsShelterIntact());

	Shelter->Destroy();
	ReleaseTestWorld(bCreatedMap);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FKairoSaveGameRoundTripTest,
	"Kairo.Save.SaveGameRoundTrip",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FKairoSaveGameRoundTripTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	UKairoGameInstance* GI = NewObject<UKairoGameInstance>(GetTransientPackage());
	TestNotNull(TEXT("KairoGameInstance constructed"), GI);
	if (!GI)
	{
		return false;
	}

	GI->InstallRuntimeSuitUpgrade(300, 0.45f, 150.0f, true);
	TestTrue(TEXT("Runtime upgrade increases buffer beyond default 600"), GI->GetSuitUpgrades().RewindBufferCapacitySnapshots >= 900);
	TestTrue(TEXT("Dual-beam stasis unlocked by upgrade"), GI->GetSuitUpgrades().bDualBeamStasisUnlocked);

	const FString TestSlot(TEXT("KairoUnitTestTempSlot"));
	const bool bSaved = GI->SaveProgressionToSlot(TestSlot);
	TestTrue(TEXT("SaveProgressionToSlot succeeds cleanly"), bSaved);

	UKairoGameInstance* ReloadedGI = NewObject<UKairoGameInstance>(GetTransientPackage());
	const bool bLoaded = ReloadedGI->LoadProgressionFromSlot(TestSlot);
	TestTrue(TEXT("LoadProgressionFromSlot succeeds cleanly"), bLoaded);
	TestEqual(TEXT("Loaded buffer capacity matches saved upgrade"), ReloadedGI->GetSuitUpgrades().RewindBufferCapacitySnapshots, GI->GetSuitUpgrades().RewindBufferCapacitySnapshots);

	UGameplayStatics::DeleteGameInSlot(TestSlot, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FKairoBoxZoneAndBufferResizeTest,
	"Kairo.Temporal.BoxZoneUpdateAndRingBufferResize",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FKairoBoxZoneAndBufferResizeTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	bool bCreatedMap = false;
	UWorld* World = AcquireTestWorld(bCreatedMap);
	if (!World)
	{
		return false;
	}

	UEntropyWorldSubsystem* EntropySys = World->GetSubsystem<UEntropyWorldSubsystem>();
	TestNotNull(TEXT("EntropyWorldSubsystem available"), EntropySys);
	if (EntropySys)
	{
		EntropySys->ClearAllTemporalZones();
		const int32 BoxId = EntropySys->RegisterBoxTemporalZone(FVector::ZeroVector, FVector(500.0, 500.0, 500.0), -1.0f, 3, 20.0f);
		TestEqual(TEXT("Point at X=400 is initially inside 500cm box"), EntropySys->GetLocalTimeScaleAt(FVector(400.0, 0.0, 0.0)), -1.0f, 0.01f);

		EntropySys->UpdateBoxTemporalZone(BoxId, FVector::ZeroVector, FVector(250.0, 250.0, 250.0), -2.0f);
		TestEqual(TEXT("Point at X=100 receives updated -2.0x scale"), EntropySys->GetLocalTimeScaleAt(FVector(100.0, 0.0, 0.0)), -2.0f, 0.01f);
		TestEqual(TEXT("Point at X=400 is now outside resized 250cm box"), EntropySys->GetLocalTimeScaleAt(FVector(400.0, 0.0, 0.0)), 1.0f, 0.01f);
		EntropySys->RemoveTemporalZone(BoxId);
	}

	AActor* TestActor = World->SpawnActor<AActor>(AActor::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
	UStaticMeshComponent* MeshComp = NewObject<UStaticMeshComponent>(TestActor);
	TestActor->SetRootComponent(MeshComp);
	MeshComp->RegisterComponent();

	UChronoPhysicsComponent* Chrono = NewObject<UChronoPhysicsComponent>(TestActor);
	Chrono->RegisterComponent();
	Chrono->SetTargetPrimitive(MeshComp);
	for (int32 i = 0; i < 12; ++i)
	{
		MeshComp->SetWorldLocation(FVector(static_cast<double>(i) * 15.0, 0.0, 0.0));
		Chrono->EvaluateChronoStep(1.0f / 60.0f, 1.0f);
	}
	Chrono->ConfigureRingBufferCapacity(900);
	TestEqual(TEXT("Resizing ring-buffer preserves recorded snapshots"), Chrono->GetStoredSnapshotCount(), 12);
	TestEqual(TEXT("Ring-buffer capacity updated to 900"), Chrono->GetMaxSnapshotCapacity(), 900);

	TestActor->Destroy();
	ReleaseTestWorld(bCreatedMap);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FKairoShelterFlashRustAndDualBeamTest,
	"Kairo.Environment.ShelterBlocksFlashRustAndDualBeamReady",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FKairoShelterFlashRustAndDualBeamTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	bool bCreatedMap = false;
	UWorld* World = AcquireTestWorld(bCreatedMap);
	if (!World)
	{
		return false;
	}

	UEntropyWorldSubsystem* EntropySys = World->GetSubsystem<UEntropyWorldSubsystem>();
	TestNotNull(TEXT("EntropyWorldSubsystem available"), EntropySys);

	AFlashRustHazardActor* FlashRust = World->SpawnActor<AFlashRustHazardActor>(FVector(1000.0, 0.0, 0.0), FRotator::ZeroRotator);
	ASurfaceShelterActor* Shelter = World->SpawnActor<ASurfaceShelterActor>(FVector(1000.0, 0.0, 0.0), FRotator::ZeroRotator);
	TestNotNull(TEXT("FlashRustHazardActor spawned"), FlashRust);
	TestNotNull(TEXT("SurfaceShelterActor spawned"), Shelter);

	if (EntropySys && FlashRust && Shelter)
	{
		FlashRust->ConfigureHazard(600.0f, 5000.0f, 9.0f);
		Shelter->ConfigureShelter(320.0f, TEXT("Enclave-Test"));

		TestEqual(TEXT("Intact shelter overrides overlapping Flash-Rust at center to 1.0x"), EntropySys->GetLocalTimeScaleAt(FVector(1000.0, 0.0, 0.0)), 1.0f, 0.01f);
		TestTrue(TEXT("Outside shelter radius remains Flash-Rust accelerated (> 1000x)"), EntropySys->GetLocalTimeScaleAt(FVector(1450.0, 0.0, 0.0)) > 1000.0f);
	}

	AActor* HostActor = World->SpawnActor<AActor>(AActor::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
	UPhaseResonatorComponent* Resonator = NewObject<UPhaseResonatorComponent>(HostActor);
	HostActor->SetRootComponent(Resonator);
	Resonator->RegisterComponent();

	FExoSuitUpgradeState Upgrades;
	Upgrades.bDualBeamStasisUnlocked = true;
	Upgrades.ThermalCoolingRateMultiplier = 1.45f;
	Resonator->ConfigureUpgradeState(Upgrades);
	Resonator->SetMode(EPhaseResonatorMode::StasisLock);
	TestEqual(TEXT("Resonator active mode set to StasisLock"), Resonator->GetActiveMode(), EPhaseResonatorMode::StasisLock);
	TestFalse(TEXT("Secondary stasis tether starts inactive before firing"), Resonator->HasActiveSecondaryStasis());

	HostActor->Destroy();
	if (Shelter)
	{
		Shelter->Destroy();
	}
	if (FlashRust)
	{
		FlashRust->Destroy();
	}
	ReleaseTestWorld(bCreatedMap);
	return true;
}
