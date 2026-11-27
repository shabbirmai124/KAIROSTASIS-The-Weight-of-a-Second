// Copyright KAIROSTASIS Studio. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

/**
 * Live diagnostic telemetry snapshot displayed in SKairoDiagnosticOverlay.
 */
struct FKairoDiagnosticStats
{
	float FrameTimeMs = 16.6f;
	float FPS = 60.0f;
	int32 ActiveTemporalZones = 0;
	int32 ChronoPhysicsComponents = 0;
	float RewindRingBufferKB = 0.0f;
	int32 ActiveMassDroplets = 0;
	float ResonatorThermalLoad = 0.0f;
};

/**
 * Pure C++ Slate real-time physics & performance inspector toggled via [Tab] or [F3].
 */
class KAIROSTASIS_API SKairoDiagnosticOverlay : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SKairoDiagnosticOverlay) {}
		SLATE_ATTRIBUTE(FKairoDiagnosticStats, Stats)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	FText GetDiagnosticsBodyText() const;

	TAttribute<FKairoDiagnosticStats> StatsAttr;
};
