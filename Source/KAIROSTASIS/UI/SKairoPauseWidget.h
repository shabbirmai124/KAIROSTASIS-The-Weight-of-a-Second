// Copyright KAIROSTASIS Studio. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

/**
 * Pure C++ Slate Pause overlay.
 */
class KAIROSTASIS_API SKairoPauseWidget : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SKairoPauseWidget) {}
		SLATE_EVENT(FSimpleDelegate, OnResume)
		SLATE_EVENT(FSimpleDelegate, OnToggleGraphicsProfile)
		SLATE_EVENT(FSimpleDelegate, OnReturnToMenu)
		SLATE_EVENT(FSimpleDelegate, OnQuitGame)
		SLATE_ATTRIBUTE(FText, GraphicsProfileLabel)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	FSimpleDelegate ResumeDelegate;
	FSimpleDelegate ToggleGraphicsDelegate;
	FSimpleDelegate ReturnToMenuDelegate;
	FSimpleDelegate QuitGameDelegate;
	TAttribute<FText> GraphicsProfileLabelAttr;
};
