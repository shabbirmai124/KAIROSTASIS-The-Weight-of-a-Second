// Copyright KAIROSTASIS Studio. All Rights Reserved.

#include "UI/SKairoDebriefWidget.h"
#include "UI/SKairoStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

void SKairoDebriefWidget::Construct(const FArguments& InArgs)
{
	const FMissionDebriefStats Stats = InArgs._Stats;
	RetryDelegate = InArgs._OnRetryMission;
	TestArenaDelegate = InArgs._OnSwitchToTestArena;
	MenuDelegate = InArgs._OnReturnToMenu;

	const FLinearColor HeaderColor = Stats.bMissionSucceeded ? FKairoSlateStyle::AccentEmerald() : FKairoSlateStyle::AccentCrimson();
	const FString TitleText = Stats.bMissionSucceeded ? TEXT("EXTRACTION COMPLETE") : TEXT("SURFACE SIGNAL LOST");

	ChildSlot
	[
		SNew(SOverlay)
		+ SOverlay::Slot()
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(SBorder)
			.BorderImage(FKairoSlateStyle::WhiteBrush())
			.BorderBackgroundColor(FKairoSlateStyle::PanelBackground())
			.Padding(FMargin(40.0f, 32.0f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(FMargin(0.0f, 0.0f, 0.0f, 6.0f))
				[
					SNew(STextBlock)
					.Text(FText::FromString(TitleText))
					.Font(FKairoSlateStyle::TitleFont(28))
					.ColorAndOpacity(HeaderColor)
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(FMargin(0.0f, 0.0f, 0.0f, 18.0f))
				[
					SNew(STextBlock)
					.Text(FText::FromString(Stats.FailureOrCompletionReason))
					.Font(FKairoSlateStyle::HeaderFont(12))
					.ColorAndOpacity(FKairoSlateStyle::TextMuted())
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(FMargin(0.0f, 2.0f))
				[
					SNew(STextBlock)
					.Text(FText::FromString(FString::Printf(TEXT("EXTRACTION TIME: %.1f s"), Stats.ExtractionTimeSeconds)))
					.Font(FKairoSlateStyle::TelemetryFont(13))
					.ColorAndOpacity(FLinearColor::White)
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(FMargin(0.0f, 2.0f))
				[
					SNew(STextBlock)
					.Text(FText::FromString(FString::Printf(TEXT("SUIT SEAL INTEGRITY: %.0f%%"), Stats.SuitSealIntegrityRemaining)))
					.Font(FKairoSlateStyle::TelemetryFont(13))
					.ColorAndOpacity(FLinearColor::White)
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(FMargin(0.0f, 2.0f))
				[
					SNew(STextBlock)
					.Text(FText::FromString(FString::Printf(TEXT("REWIND TIME MANIPULATED: %.2f s"), Stats.RewindSecondsManipulated)))
					.Font(FKairoSlateStyle::TelemetryFont(13))
					.ColorAndOpacity(FLinearColor::White)
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(FMargin(0.0f, 2.0f, 0.0f, 6.0f))
				[
					SNew(STextBlock)
					.Text(FText::FromString(FString::Printf(TEXT("PEAK GLASS-RAIN VELOCITY: %.0f cm/s"), Stats.PeakGlassRainSpeedCmPerSec)))
					.Font(FKairoSlateStyle::TelemetryFont(13))
					.ColorAndOpacity(FLinearColor::White)
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(FMargin(0.0f, 2.0f))
				[
					SNew(STextBlock)
					.Text(FText::FromString(FString::Printf(TEXT("SURFACE ENCLAVES DESTABILIZED: %d"), Stats.SheltersCompromisedThisRun)))
					.Font(FKairoSlateStyle::TelemetryFont(12))
					.ColorAndOpacity(Stats.SheltersCompromisedThisRun > 0 ? FKairoSlateStyle::AccentCrimson() : FKairoSlateStyle::AccentEmerald())
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(FMargin(0.0f, 2.0f, 0.0f, 18.0f))
				[
					SNew(STextBlock)
					.Text(FText::FromString(FString::Printf(TEXT("ORBITAL ARCHIVE: %d AMBER MOMENTS | BEST: %.1f s"), Stats.TotalAmberMomentsArchived, Stats.BestExtractionTimeSeconds)))
					.Font(FKairoSlateStyle::TelemetryFont(12))
					.ColorAndOpacity(FKairoSlateStyle::AccentAmber())
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					FKairoSlateStyle::MakeActionButton(
						FText::FromString(TEXT("RETRY DEPLOYMENT")),
						FOnClicked::CreateLambda([Delegate = RetryDelegate]() { Delegate.ExecuteIfBound(); return FReply::Handled(); }),
						FKairoSlateStyle::AccentCyan())
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					FKairoSlateStyle::MakeActionButton(
						FText::FromString(TEXT("SWITCH TO CHRONO TEST ARENA")),
						FOnClicked::CreateLambda([Delegate = TestArenaDelegate]() { Delegate.ExecuteIfBound(); return FReply::Handled(); }),
						FKairoSlateStyle::AccentAmber())
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					FKairoSlateStyle::MakeActionButton(
						FText::FromString(TEXT("RETURN TO ORBITAL MENU")),
						FOnClicked::CreateLambda([Delegate = MenuDelegate]() { Delegate.ExecuteIfBound(); return FReply::Handled(); }),
						FKairoSlateStyle::PanelBorderCyan())
				]
			]
		]
	];
}
