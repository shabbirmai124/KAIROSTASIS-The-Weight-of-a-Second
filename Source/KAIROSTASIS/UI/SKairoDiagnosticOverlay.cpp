// Copyright KAIROSTASIS Studio. All Rights Reserved.

#include "UI/SKairoDiagnosticOverlay.h"
#include "UI/SKairoStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

void SKairoDiagnosticOverlay::Construct(const FArguments& InArgs)
{
	StatsAttr = InArgs._Stats;

	ChildSlot
	[
		SNew(SOverlay)
		+ SOverlay::Slot()
		.HAlign(HAlign_Right)
		.VAlign(VAlign_Top)
		.Padding(FMargin(0.0f, 28.0f, 36.0f, 0.0f))
		[
			SNew(SBorder)
			.BorderImage(FKairoSlateStyle::WhiteBrush())
			.BorderBackgroundColor(FKairoSlateStyle::PanelBackground())
			.Padding(FMargin(16.0f, 12.0f))
			[
				SNew(STextBlock)
				.Text(this, &SKairoDiagnosticOverlay::GetDiagnosticsBodyText)
				.Font(FKairoSlateStyle::TelemetryFont(11))
				.ColorAndOpacity(FKairoSlateStyle::AccentEmerald())
			]
		]
	];
}

FText SKairoDiagnosticOverlay::GetDiagnosticsBodyText() const
{
	const FKairoDiagnosticStats S = StatsAttr.Get(FKairoDiagnosticStats());
	return FText::FromString(FString::Printf(
		TEXT("KAIROSTASIS ENGINE DIAGNOSTICS [TAB]\n")
		TEXT("FRAME TIME: %.2f ms (%.1f FPS)\n")
		TEXT("ACTIVE TEMPORAL ZONES: %d\n")
		TEXT("CHRONO COMPONENTS: %d\n")
		TEXT("REWIND RING-BUFFER: %.1f KB\n")
		TEXT("MASSENTITY DROPLETS: %d\n")
		TEXT("RESONATOR THERMAL: %.0f%%"),
		S.FrameTimeMs,
		S.FPS,
		S.ActiveTemporalZones,
		S.ChronoPhysicsComponents,
		S.RewindRingBufferKB,
		S.ActiveMassDroplets,
		S.ResonatorThermalLoad));
}
