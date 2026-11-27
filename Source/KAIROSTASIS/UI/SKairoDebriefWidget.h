// Copyright KAIROSTASIS Studio. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/KairoTypes.h"
#include "Widgets/SCompoundWidget.h"

/**
 * Pure C++ Slate Mission Debrief & Death Summary overlay displaying
 * extraction time, suit seal %, rewind manipulation, and Glass-Rain peak speed.
 */
class KAIROSTASIS_API SKairoDebriefWidget : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SKairoDebriefWidget) {}
		SLATE_ARGUMENT(FMissionDebriefStats, Stats)
		SLATE_EVENT(FSimpleDelegate, OnRetryMission)
		SLATE_EVENT(FSimpleDelegate, OnSwitchToTestArena)
		SLATE_EVENT(FSimpleDelegate, OnReturnToMenu)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	FSimpleDelegate RetryDelegate;
	FSimpleDelegate TestArenaDelegate;
	FSimpleDelegate MenuDelegate;
};
