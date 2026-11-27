// Copyright KAIROSTASIS Studio. All Rights Reserved.

#include "UI/SKairoStyle.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"

const FSlateBrush* FKairoSlateStyle::WhiteBrush()
{
	return FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));
}

FSlateFontInfo FKairoSlateStyle::TitleFont(int32 Size)
{
	return FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), Size);
}

FSlateFontInfo FKairoSlateStyle::HeaderFont(int32 Size)
{
	return FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), Size);
}

FSlateFontInfo FKairoSlateStyle::TelemetryFont(int32 Size)
{
	return FCoreStyle::GetDefaultFontStyle(TEXT("Regular"), Size);
}

TSharedRef<SWidget> FKairoSlateStyle::MakeActionButton(const FText& Label, const FOnClicked& OnClickedDelegate, const FLinearColor& AccentTint)
{
	return SNew(SBox)
		.MinDesiredWidth(320.0f)
		.HeightOverride(46.0f)
		.Padding(FMargin(0.0f, 4.0f))
		[
			SNew(SBorder)
			.BorderImage(WhiteBrush())
			.BorderBackgroundColor(AccentTint * FLinearColor(0.28f, 0.28f, 0.28f, 0.95f))
			.Padding(FMargin(2.0f))
			[
				SNew(SButton)
				.ButtonColorAndOpacity(FLinearColor(0.05f, 0.09f, 0.14f, 0.95f))
				.OnClicked(OnClickedDelegate)
				.HAlign(HAlign_Center)
				.VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Text(Label)
					.Font(HeaderFont(13))
					.ColorAndOpacity(FLinearColor(0.92f, 0.97f, 1.0f, 1.0f))
				]
			]
		];
}
