// Copyright KAIROSTASIS Studio. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

/**
 * Pure C++ Slate Main Menu overlaid on Map_MainMenu.
 */
class KAIROSTASIS_API SKairoMainMenuWidget : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SKairoMainMenuWidget) {}
		SLATE_EVENT(FSimpleDelegate, OnDeployMegalopolis)
		SLATE_EVENT(FSimpleDelegate, OnLaunchTestArena)
		SLATE_EVENT(FSimpleDelegate, OnToggleGraphicsProfile)
		SLATE_EVENT(FSimpleDelegate, OnQuitGame)
		SLATE_ATTRIBUTE(FText, GraphicsProfileLabel)
		SLATE_ATTRIBUTE(FText, ArchiveSummaryLabel)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	FSimpleDelegate DeployMegalopolisDelegate;
	FSimpleDelegate LaunchTestArenaDelegate;
	FSimpleDelegate ToggleGraphicsDelegate;
	FSimpleDelegate QuitGameDelegate;
	TAttribute<FText> GraphicsProfileLabelAttr;
	TAttribute<FText> ArchiveSummaryLabelAttr;
};
