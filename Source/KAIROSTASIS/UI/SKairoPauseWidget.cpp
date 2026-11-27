// Copyright KAIROSTASIS Studio. All Rights Reserved.

#include "UI/SKairoPauseWidget.h"
#include "UI/SKairoStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

void SKairoPauseWidget::Construct(const FArguments& InArgs)
{
	ResumeDelegate = InArgs._OnResume;
	ToggleGraphicsDelegate = InArgs._OnToggleGraphicsProfile;
	ReturnToMenuDelegate = InArgs._OnReturnToMenu;
	QuitGameDelegate = InArgs._OnQuitGame;
	GraphicsProfileLabelAttr = InArgs._GraphicsProfileLabel;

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
			.Padding(FMargin(36.0f, 28.0f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot()
				.AutoHeight()
				.HAlign(HAlign_Center)
				.Padding(FMargin(0.0f, 0.0f, 0.0f, 16.0f))
				[
					SNew(STextBlock)
					.Text(FText::FromString(TEXT("CHRONO-STASIS PAUSED")))
					.Font(FKairoSlateStyle::TitleFont(24))
					.ColorAndOpacity(FKairoSlateStyle::AccentCyan())
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					FKairoSlateStyle::MakeActionButton(
						FText::FromString(TEXT("RESUME SURFACE DEPLOYMENT")),
						FOnClicked::CreateLambda([Delegate = ResumeDelegate]() { Delegate.ExecuteIfBound(); return FReply::Handled(); }),
						FKairoSlateStyle::AccentCyan())
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					FKairoSlateStyle::MakeActionButton(
						FText::FromString(TEXT("TOGGLE GRAPHICS PROFILE")),
						FOnClicked::CreateLambda([Delegate = ToggleGraphicsDelegate]() { Delegate.ExecuteIfBound(); return FReply::Handled(); }),
						FKairoSlateStyle::AccentAmber())
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.HAlign(HAlign_Center)
				.Padding(FMargin(0.0f, 4.0f, 0.0f, 8.0f))
				[
					SNew(STextBlock)
					.Text(GraphicsProfileLabelAttr)
					.Font(FKairoSlateStyle::TelemetryFont(11))
					.ColorAndOpacity(FKairoSlateStyle::AccentEmerald())
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					FKairoSlateStyle::MakeActionButton(
						FText::FromString(TEXT("RETURN TO ORBITAL MENU")),
						FOnClicked::CreateLambda([Delegate = ReturnToMenuDelegate]() { Delegate.ExecuteIfBound(); return FReply::Handled(); }),
						FKairoSlateStyle::PanelBorderCyan())
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					FKairoSlateStyle::MakeActionButton(
						FText::FromString(TEXT("QUIT TO DESKTOP")),
						FOnClicked::CreateLambda([Delegate = QuitGameDelegate]() { Delegate.ExecuteIfBound(); return FReply::Handled(); }),
						FKairoSlateStyle::AccentCrimson())
				]
			]
		]
	];
}
