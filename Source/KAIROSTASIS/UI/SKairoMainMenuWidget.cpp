// Copyright KAIROSTASIS Studio. All Rights Reserved.

#include "UI/SKairoMainMenuWidget.h"
#include "UI/SKairoStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

void SKairoMainMenuWidget::Construct(const FArguments& InArgs)
{
	DeployMegalopolisDelegate = InArgs._OnDeployMegalopolis;
	LaunchTestArenaDelegate = InArgs._OnLaunchTestArena;
	ToggleGraphicsDelegate = InArgs._OnToggleGraphicsProfile;
	QuitGameDelegate = InArgs._OnQuitGame;
	GraphicsProfileLabelAttr = InArgs._GraphicsProfileLabel;
	ArchiveSummaryLabelAttr = InArgs._ArchiveSummaryLabel;

	ChildSlot
	[
		SNew(SOverlay)
		+ SOverlay::Slot()
		.HAlign(HAlign_Left)
		.VAlign(VAlign_Center)
		.Padding(FMargin(84.0f, 0.0f))
		[
			SNew(SBorder)
			.BorderImage(FKairoSlateStyle::WhiteBrush())
			.BorderBackgroundColor(FKairoSlateStyle::PanelBackground())
			.Padding(FMargin(36.0f, 32.0f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					SNew(STextBlock)
					.Text(FText::FromString(TEXT("KAIROSTASIS")))
					.Font(FKairoSlateStyle::TitleFont(38))
					.ColorAndOpacity(FKairoSlateStyle::AccentCyan())
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(FMargin(0.0f, 4.0f, 0.0f, 20.0f))
				[
					SNew(STextBlock)
					.Text(FText::FromString(TEXT("THE WEIGHT OF A SECOND — UE 5.8 PURE C++ ENGINE")))
					.Font(FKairoSlateStyle::HeaderFont(12))
					.ColorAndOpacity(FKairoSlateStyle::TextMuted())
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					FKairoSlateStyle::MakeActionButton(
						FText::FromString(TEXT("DEPLOY TO SUSPENDED MEGALOPOLIS")),
						FOnClicked::CreateLambda([Delegate = DeployMegalopolisDelegate]() { Delegate.ExecuteIfBound(); return FReply::Handled(); }),
						FKairoSlateStyle::AccentCyan())
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					FKairoSlateStyle::MakeActionButton(
						FText::FromString(TEXT("LAUNCH CHRONO TEST ARENA")),
						FOnClicked::CreateLambda([Delegate = LaunchTestArenaDelegate]() { Delegate.ExecuteIfBound(); return FReply::Handled(); }),
						FKairoSlateStyle::AccentAmber())
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					FKairoSlateStyle::MakeActionButton(
						FText::FromString(TEXT("TOGGLE GRAPHICS PROFILE (LUMEN HIGH / LITE)")),
						FOnClicked::CreateLambda([Delegate = ToggleGraphicsDelegate]() { Delegate.ExecuteIfBound(); return FReply::Handled(); }),
						FKairoSlateStyle::PanelBorderCyan())
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(FMargin(0.0f, 6.0f, 0.0f, 4.0f))
				[
					SNew(STextBlock)
					.Text(GraphicsProfileLabelAttr)
					.Font(FKairoSlateStyle::TelemetryFont(11))
					.ColorAndOpacity(FKairoSlateStyle::AccentEmerald())
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(FMargin(0.0f, 0.0f, 0.0f, 10.0f))
				[
					SNew(STextBlock)
					.Text(ArchiveSummaryLabelAttr)
					.Font(FKairoSlateStyle::TelemetryFont(10))
					.ColorAndOpacity(FKairoSlateStyle::AccentAmber())
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					FKairoSlateStyle::MakeActionButton(
						FText::FromString(TEXT("ABORT ORBITAL DROP (QUIT)")),
						FOnClicked::CreateLambda([Delegate = QuitGameDelegate]() { Delegate.ExecuteIfBound(); return FReply::Handled(); }),
						FKairoSlateStyle::AccentCrimson())
				]
			]
		]
	];
}
