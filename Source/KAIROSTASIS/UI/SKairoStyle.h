// Copyright KAIROSTASIS Studio. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SWidget.h"

/**
 * Shared hard-sci-fi Slate visual theme and reusable widget factories
 * for KAIROSTASIS (zero UMG Blueprints).
 */
class KAIROSTASIS_API FKairoSlateStyle
{
public:
	static FLinearColor PanelBackground() { return FLinearColor(0.02f, 0.04f, 0.07f, 0.84f); }
	static FLinearColor PanelBorderCyan() { return FLinearColor(0.14f, 0.82f, 0.96f, 0.65f); }
	static FLinearColor AccentCyan() { return FLinearColor(0.20f, 0.90f, 1.00f, 1.00f); }
	static FLinearColor AccentAmber() { return FLinearColor(1.00f, 0.64f, 0.14f, 1.00f); }
	static FLinearColor AccentCrimson() { return FLinearColor(0.98f, 0.22f, 0.20f, 1.00f); }
	static FLinearColor AccentEmerald() { return FLinearColor(0.24f, 0.94f, 0.60f, 1.00f); }
	static FLinearColor TextMuted() { return FLinearColor(0.68f, 0.78f, 0.86f, 0.90f); }

	static const FSlateBrush* WhiteBrush();
	static FSlateFontInfo TitleFont(int32 Size = 28);
	static FSlateFontInfo HeaderFont(int32 Size = 15);
	static FSlateFontInfo TelemetryFont(int32 Size = 12);

	static TSharedRef<SWidget> MakeActionButton(const FText& Label, const FOnClicked& OnClickedDelegate, const FLinearColor& AccentTint = FLinearColor(0.16f, 0.78f, 0.95f, 1.0f));
};
