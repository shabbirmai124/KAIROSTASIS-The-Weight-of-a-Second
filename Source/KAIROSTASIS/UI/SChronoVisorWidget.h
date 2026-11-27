// Copyright KAIROSTASIS Studio. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/KairoTypes.h"
#include "Widgets/SCompoundWidget.h"

/**
 * Diegetic exo-suit visor HUD rendered entirely in pure C++ Slate.
 * Displays local entropy time scale, Phase Resonator mode reticle,
 * capacitor/thermal gauges, suit seal integrity, Glass-Rain velocity bar,
 * active objective prompt, and Amber Moment collapse escape timer.
 */
class KAIROSTASIS_API SChronoVisorWidget : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SChronoVisorWidget) {}
		SLATE_ATTRIBUTE(FKairoVisorTelemetry, Telemetry)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	FText GetLocalEntropyText() const;
	FText GetActiveModeText() const;
	FText GetSuitSealText() const;
	FText GetThermalText() const;
	FText GetSpeedSafetyText() const;
	FText GetObjectiveText() const;
	FText GetStatusBannerText() const;
	FText GetEscapeCountdownText() const;
	FText GetTargetInspectorText() const;

	TOptional<float> GetSuitSealFraction() const;
	TOptional<float> GetCapacitorFraction() const;
	TOptional<float> GetThermalFraction() const;
	TOptional<float> GetSpeedFraction() const;

	FSlateColor GetModeAccentColor() const;
	FSlateColor GetSpeedSafetyColor() const;
	FSlateColor GetSealBarColor() const;
	EVisibility GetStatusBannerVisibility() const;
	EVisibility GetEscapeCountdownVisibility() const;
	EVisibility GetCalibrationVisibility() const;
	EVisibility GetTargetInspectorVisibility() const;
	EVisibility GetControlsGuideVisibility() const;

	TAttribute<FKairoVisorTelemetry> TelemetryAttr;
};
