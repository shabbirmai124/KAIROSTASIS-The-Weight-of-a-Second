// Copyright KAIROSTASIS Studio. All Rights Reserved.

#include "UI/SChronoVisorWidget.h"
#include "UI/SKairoStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

void SChronoVisorWidget::Construct(const FArguments& InArgs)
{
	TelemetryAttr = InArgs._Telemetry;

	ChildSlot
	[
		SNew(SOverlay)

		// Top-Left: Objective & Orbital Drop Calibration Banner
		+ SOverlay::Slot()
		.HAlign(HAlign_Left)
		.VAlign(VAlign_Top)
		.Padding(FMargin(36.0f, 28.0f))
		[
			SNew(SBorder)
			.BorderImage(FKairoSlateStyle::WhiteBrush())
			.BorderBackgroundColor(FKairoSlateStyle::PanelBackground())
			.Padding(FMargin(16.0f, 10.0f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					SNew(STextBlock)
					.Text(FText::FromString(TEXT("NULL-WALKER TELEMETRY // SECTOR-09")))
					.Font(FKairoSlateStyle::TelemetryFont(10))
					.ColorAndOpacity(FKairoSlateStyle::AccentCyan())
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(FMargin(0.0f, 4.0f, 0.0f, 0.0f))
				[
					SNew(STextBlock)
					.Text(this, &SChronoVisorWidget::GetObjectiveText)
					.Font(FKairoSlateStyle::HeaderFont(13))
					.ColorAndOpacity(FLinearColor::White)
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(FMargin(0.0f, 6.0f, 0.0f, 0.0f))
				[
					SNew(SBox)
					.Visibility(this, &SChronoVisorWidget::GetCalibrationVisibility)
					.WidthOverride(320.0f)
					.HeightOverride(6.0f)
					[
						SNew(SProgressBar)
						.Percent_Lambda([this]() -> TOptional<float>
						{
							return TelemetryAttr.Get(FKairoVisorTelemetry()).CalibrationProgressAlpha;
						})
						.FillColorAndOpacity(FKairoSlateStyle::AccentAmber())
					]
				]
			]
		]

		// Top-Center: Amber Moment Collapse Escape Timer & Hazard Warnings
		+ SOverlay::Slot()
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Top)
		.Padding(FMargin(0.0f, 28.0f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot()
			.AutoHeight()
			.HAlign(HAlign_Center)
			[
				SNew(SBorder)
				.Visibility(this, &SChronoVisorWidget::GetEscapeCountdownVisibility)
				.BorderImage(FKairoSlateStyle::WhiteBrush())
				.BorderBackgroundColor(FLinearColor(0.32f, 0.04f, 0.04f, 0.90f))
				.Padding(FMargin(22.0f, 10.0f))
				[
					SNew(STextBlock)
					.Text(this, &SChronoVisorWidget::GetEscapeCountdownText)
					.Font(FKairoSlateStyle::TitleFont(20))
					.ColorAndOpacity(FKairoSlateStyle::AccentAmber())
				]
			]
			+ SVerticalBox::Slot()
			.AutoHeight()
			.HAlign(HAlign_Center)
			.Padding(FMargin(0.0f, 8.0f, 0.0f, 0.0f))
			[
				SNew(SBorder)
				.Visibility(this, &SChronoVisorWidget::GetStatusBannerVisibility)
				.BorderImage(FKairoSlateStyle::WhiteBrush())
				.BorderBackgroundColor(FKairoSlateStyle::PanelBackground())
				.Padding(FMargin(18.0f, 8.0f))
				[
					SNew(STextBlock)
					.Text(this, &SChronoVisorWidget::GetStatusBannerText)
					.Font(FKairoSlateStyle::HeaderFont(12))
					.ColorAndOpacity(FKairoSlateStyle::AccentAmber())
				]
			]
		]

		// Center Reticle: Phase Resonator Lock, Mode Ring & Target Physics Readout
		+ SOverlay::Slot()
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot()
			.AutoHeight()
			.HAlign(HAlign_Center)
			[
				SNew(SBox)
				.WidthOverride(18.0f)
				.HeightOverride(18.0f)
				[
					SNew(SBorder)
					.BorderImage(FKairoSlateStyle::WhiteBrush())
					.BorderBackgroundColor(this, &SChronoVisorWidget::GetModeAccentColor)
					.Padding(FMargin(6.0f))
					[
						SNew(SBorder)
						.BorderImage(FKairoSlateStyle::WhiteBrush())
						.BorderBackgroundColor(FLinearColor(0.02f, 0.04f, 0.06f, 0.85f))
					]
				]
			]
			+ SVerticalBox::Slot()
			.AutoHeight()
			.HAlign(HAlign_Center)
			.Padding(FMargin(0.0f, 18.0f, 0.0f, 0.0f))
			[
				SNew(SBorder)
				.Visibility(this, &SChronoVisorWidget::GetTargetInspectorVisibility)
				.BorderImage(FKairoSlateStyle::WhiteBrush())
				.BorderBackgroundColor(FKairoSlateStyle::PanelBackground())
				.Padding(FMargin(10.0f, 4.0f))
				[
					SNew(STextBlock)
					.Text(this, &SChronoVisorWidget::GetTargetInspectorText)
					.Font(FKairoSlateStyle::TelemetryFont(10))
					.ColorAndOpacity(FKairoSlateStyle::AccentCyan())
				]
			]
		]

		// Bottom-Center: Toggleable Keybind Reference Strip [H]
		+ SOverlay::Slot()
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Bottom)
		.Padding(FMargin(0.0f, 0.0f, 0.0f, 20.0f))
		[
			SNew(SBorder)
			.Visibility(this, &SChronoVisorWidget::GetControlsGuideVisibility)
			.BorderImage(FKairoSlateStyle::WhiteBrush())
			.BorderBackgroundColor(FKairoSlateStyle::PanelBackground())
			.Padding(FMargin(14.0f, 6.0f))
			[
				SNew(STextBlock)
				.Text(FText::FromString(TEXT("WASD Move | CTRL Slow-Stride (<280cm/s) | 1-4 / Q Mode | LMB Beam | RMB Bubble | E Extract | H Hide | TAB Diag | F8 Lumen")))
				.Font(FKairoSlateStyle::TelemetryFont(9))
				.ColorAndOpacity(FKairoSlateStyle::TextMuted())
			]
		]

		// Bottom-Left: Suit Seal Integrity & Glass-Rain Stride Safety
		+ SOverlay::Slot()
		.HAlign(HAlign_Left)
		.VAlign(VAlign_Bottom)
		.Padding(FMargin(36.0f, 0.0f, 0.0f, 36.0f))
		[
			SNew(SBorder)
			.BorderImage(FKairoSlateStyle::WhiteBrush())
			.BorderBackgroundColor(FKairoSlateStyle::PanelBackground())
			.Padding(FMargin(16.0f, 12.0f))
			[
				SNew(SBox)
				.WidthOverride(300.0f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot()
					.AutoHeight()
					[
						SNew(STextBlock)
						.Text(this, &SChronoVisorWidget::GetSuitSealText)
						.Font(FKairoSlateStyle::HeaderFont(12))
						.ColorAndOpacity(FLinearColor::White)
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					.Padding(FMargin(0.0f, 4.0f, 0.0f, 8.0f))
					[
						SNew(SBox)
						.HeightOverride(8.0f)
						[
							SNew(SProgressBar)
							.Percent(this, &SChronoVisorWidget::GetSuitSealFraction)
							.FillColorAndOpacity(this, &SChronoVisorWidget::GetSealBarColor)
						]
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					[
						SNew(STextBlock)
						.Text(this, &SChronoVisorWidget::GetSpeedSafetyText)
						.Font(FKairoSlateStyle::TelemetryFont(11))
						.ColorAndOpacity(this, &SChronoVisorWidget::GetSpeedSafetyColor)
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					.Padding(FMargin(0.0f, 4.0f, 0.0f, 0.0f))
					[
						SNew(SBox)
						.HeightOverride(6.0f)
						[
							SNew(SProgressBar)
							.Percent(this, &SChronoVisorWidget::GetSpeedFraction)
							.FillColorAndOpacity(this, &SChronoVisorWidget::GetSpeedSafetyColor)
						]
					]
				]
			]
		]

		// Bottom-Right: Local Entropy Readout, Resonator Mode, Capacitor & Thermal
		+ SOverlay::Slot()
		.HAlign(HAlign_Right)
		.VAlign(VAlign_Bottom)
		.Padding(FMargin(0.0f, 0.0f, 36.0f, 36.0f))
		[
			SNew(SBorder)
			.BorderImage(FKairoSlateStyle::WhiteBrush())
			.BorderBackgroundColor(FKairoSlateStyle::PanelBackground())
			.Padding(FMargin(18.0f, 12.0f))
			[
				SNew(SBox)
				.WidthOverride(330.0f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot()
					.AutoHeight()
					[
						SNew(STextBlock)
						.Text(this, &SChronoVisorWidget::GetLocalEntropyText)
						.Font(FKairoSlateStyle::TitleFont(18))
						.ColorAndOpacity(FKairoSlateStyle::AccentCyan())
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					.Padding(FMargin(0.0f, 4.0f, 0.0f, 8.0f))
					[
						SNew(STextBlock)
						.Text(this, &SChronoVisorWidget::GetActiveModeText)
						.Font(FKairoSlateStyle::HeaderFont(12))
						.ColorAndOpacity(this, &SChronoVisorWidget::GetModeAccentColor)
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					[
						SNew(STextBlock)
						.Text(FText::FromString(TEXT("CAPACITOR RESERVE")))
						.Font(FKairoSlateStyle::TelemetryFont(10))
						.ColorAndOpacity(FKairoSlateStyle::TextMuted())
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					.Padding(FMargin(0.0f, 2.0f, 0.0f, 6.0f))
					[
						SNew(SBox)
						.HeightOverride(7.0f)
						[
							SNew(SProgressBar)
							.Percent(this, &SChronoVisorWidget::GetCapacitorFraction)
							.FillColorAndOpacity(FKairoSlateStyle::AccentCyan())
						]
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					[
						SNew(STextBlock)
						.Text(this, &SChronoVisorWidget::GetThermalText)
						.Font(FKairoSlateStyle::TelemetryFont(10))
						.ColorAndOpacity(FKairoSlateStyle::AccentAmber())
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					.Padding(FMargin(0.0f, 2.0f, 0.0f, 0.0f))
					[
						SNew(SBox)
						.HeightOverride(7.0f)
						[
							SNew(SProgressBar)
							.Percent(this, &SChronoVisorWidget::GetThermalFraction)
							.FillColorAndOpacity(FKairoSlateStyle::AccentAmber())
						]
					]
				]
			]
		]
	];
}

FText SChronoVisorWidget::GetLocalEntropyText() const
{
	const FKairoVisorTelemetry T = TelemetryAttr.Get(FKairoVisorTelemetry());
	return FText::FromString(FString::Printf(TEXT("ENTROPY: %.3fx"), T.LocalTimeScale));
}

FText SChronoVisorWidget::GetActiveModeText() const
{
	const FKairoVisorTelemetry T = TelemetryAttr.Get(FKairoVisorTelemetry());
	const TCHAR* ModeLabel = TEXT("STASIS LOCK [0.0x]");
	switch (T.ActiveMode)
	{
	case EPhaseResonatorMode::StasisLock:
		ModeLabel = TEXT("[1] STASIS LOCK (0.0x)");
		break;
	case EPhaseResonatorMode::DeterministicRewind:
		ModeLabel = TEXT("[2] DETERMINISTIC REWIND (-2.5x)");
		break;
	case EPhaseResonatorMode::HyperEntropy:
		ModeLabel = TEXT("[3] HYPER-ENTROPY (+10,000x)");
		break;
	case EPhaseResonatorMode::HarmonicBubble:
		ModeLabel = TEXT("[4] HARMONIC BUBBLE (1.0x ANCHOR)");
		break;
	}

	return FText::FromString(FString::Printf(TEXT("%s%s"), ModeLabel, T.bInsideHarmonicBubble ? TEXT(" | ANCHOR ACTIVE") : TEXT("")));
}

FText SChronoVisorWidget::GetSuitSealText() const
{
	const FKairoVisorTelemetry T = TelemetryAttr.Get(FKairoVisorTelemetry());
	return FText::FromString(FString::Printf(TEXT("EXO-SUIT SEAL INTEGRITY: %.0f%%"), T.SuitSealIntegrity));
}

FText SChronoVisorWidget::GetThermalText() const
{
	const FKairoVisorTelemetry T = TelemetryAttr.Get(FKairoVisorTelemetry());
	return FText::FromString(FString::Printf(TEXT("RESONATOR THERMAL: %.0f%% %s"), T.ThermalLoad, T.bIsOverheated ? TEXT("[VENTING OVERHEAT]") : TEXT("")));
}

FText SChronoVisorWidget::GetSpeedSafetyText() const
{
	const FKairoVisorTelemetry T = TelemetryAttr.Get(FKairoVisorTelemetry());
	const TCHAR* RiskTag = (T.PlayerSpeedCmPerSec > T.GlassRainDangerThresholdCmPerSec) ? TEXT("LETHAL IN GLASS-RAIN [HOLD CTRL]") : TEXT("STRIDE SAFE");
	return FText::FromString(FString::Printf(TEXT("VELOCITY: %.0f / %.0f cm/s — %s"), T.PlayerSpeedCmPerSec, T.GlassRainDangerThresholdCmPerSec, RiskTag));
}

FText SChronoVisorWidget::GetObjectiveText() const
{
	const FKairoVisorTelemetry T = TelemetryAttr.Get(FKairoVisorTelemetry());
	return FText::FromString(T.ObjectivePrompt.IsEmpty() ? TEXT("EXPLORE TEMPORAL SECTOR [TAB: DIAGNOSTICS]") : T.ObjectivePrompt);
}

FText SChronoVisorWidget::GetStatusBannerText() const
{
	return FText::FromString(TelemetryAttr.Get(FKairoVisorTelemetry()).StatusBanner);
}

FText SChronoVisorWidget::GetEscapeCountdownText() const
{
	const FKairoVisorTelemetry T = TelemetryAttr.Get(FKairoVisorTelemetry());
	return FText::FromString(FString::Printf(TEXT("TIME-FIELD COLLAPSE: %.1f s"), T.EscapeRemainingSeconds));
}

TOptional<float> SChronoVisorWidget::GetSuitSealFraction() const
{
	return FMath::Clamp(TelemetryAttr.Get(FKairoVisorTelemetry()).SuitSealIntegrity / 100.0f, 0.0f, 1.0f);
}

TOptional<float> SChronoVisorWidget::GetCapacitorFraction() const
{
	return FMath::Clamp(TelemetryAttr.Get(FKairoVisorTelemetry()).CapacitorCharge / 100.0f, 0.0f, 1.0f);
}

TOptional<float> SChronoVisorWidget::GetThermalFraction() const
{
	return FMath::Clamp(TelemetryAttr.Get(FKairoVisorTelemetry()).ThermalLoad / 100.0f, 0.0f, 1.0f);
}

TOptional<float> SChronoVisorWidget::GetSpeedFraction() const
{
	const FKairoVisorTelemetry T = TelemetryAttr.Get(FKairoVisorTelemetry());
	return FMath::Clamp(T.PlayerSpeedCmPerSec / 620.0f, 0.0f, 1.0f);
}

FSlateColor SChronoVisorWidget::GetModeAccentColor() const
{
	switch (TelemetryAttr.Get(FKairoVisorTelemetry()).ActiveMode)
	{
	case EPhaseResonatorMode::StasisLock:
		return FKairoSlateStyle::AccentCyan();
	case EPhaseResonatorMode::DeterministicRewind:
		return FLinearColor(0.72f, 0.42f, 1.0f, 1.0f);
	case EPhaseResonatorMode::HyperEntropy:
		return FKairoSlateStyle::AccentAmber();
	case EPhaseResonatorMode::HarmonicBubble:
		return FKairoSlateStyle::AccentEmerald();
	default:
		return FKairoSlateStyle::AccentCyan();
	}
}

FSlateColor SChronoVisorWidget::GetSpeedSafetyColor() const
{
	const FKairoVisorTelemetry T = TelemetryAttr.Get(FKairoVisorTelemetry());
	if (T.bGlassRainSpeedHazard || T.PlayerSpeedCmPerSec > T.GlassRainDangerThresholdCmPerSec)
	{
		return FKairoSlateStyle::AccentCrimson();
	}
	if (T.PlayerSpeedCmPerSec > T.GlassRainDangerThresholdCmPerSec * 0.72f)
	{
		return FKairoSlateStyle::AccentAmber();
	}
	return FKairoSlateStyle::AccentEmerald();
}

FSlateColor SChronoVisorWidget::GetSealBarColor() const
{
	const float Seal = TelemetryAttr.Get(FKairoVisorTelemetry()).SuitSealIntegrity;
	if (Seal < 30.0f)
	{
		return FKairoSlateStyle::AccentCrimson();
	}
	if (Seal < 60.0f)
	{
		return FKairoSlateStyle::AccentAmber();
	}
	return FKairoSlateStyle::AccentEmerald();
}

EVisibility SChronoVisorWidget::GetStatusBannerVisibility() const
{
	return TelemetryAttr.Get(FKairoVisorTelemetry()).StatusBanner.IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible;
}

EVisibility SChronoVisorWidget::GetEscapeCountdownVisibility() const
{
	return TelemetryAttr.Get(FKairoVisorTelemetry()).bEscapeCountdownActive ? EVisibility::Visible : EVisibility::Collapsed;
}

EVisibility SChronoVisorWidget::GetCalibrationVisibility() const
{
	return (TelemetryAttr.Get(FKairoVisorTelemetry()).MissionState == EMissionState::OrbitalDropCalibration)
		? EVisibility::Visible
		: EVisibility::Collapsed;
}

FText SChronoVisorWidget::GetTargetInspectorText() const
{
	const FKairoVisorTelemetry T = TelemetryAttr.Get(FKairoVisorTelemetry());
	if (!T.bHasTargetInfo)
	{
		return FText::GetEmpty();
	}
	if (T.TargetBufferSeconds > 0.0f || T.TargetDecayPercent > 0.0f)
	{
		return FText::FromString(FString::Printf(
			TEXT("%s | ENTROPY: %.2fx | OXIDATION: %.0f%% | BUFFER: %.1fs"),
			*T.TargetLabel,
			T.TargetTimeScale,
			T.TargetDecayPercent,
			T.TargetBufferSeconds));
	}
	return FText::FromString(FString::Printf(TEXT("%s | LOCAL: %.2fx"), *T.TargetLabel, T.TargetTimeScale));
}

EVisibility SChronoVisorWidget::GetTargetInspectorVisibility() const
{
	return TelemetryAttr.Get(FKairoVisorTelemetry()).bHasTargetInfo ? EVisibility::Visible : EVisibility::Collapsed;
}

EVisibility SChronoVisorWidget::GetControlsGuideVisibility() const
{
	return TelemetryAttr.Get(FKairoVisorTelemetry()).bControlsGuideVisible ? EVisibility::Visible : EVisibility::Collapsed;
}
