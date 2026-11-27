// Copyright KAIROSTASIS Studio. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Core/KairoTypes.h"
#include "KairoSaveGame.generated.h"

/**
 * Pure C++ USaveGame persisting extracted Amber Moments, Exo-Suit module upgrades,
 * Lumen scalability preference, best extraction run time, and surface survivor casualty tally.
 */
UCLASS()
class KAIROSTASIS_API UKairoSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Save")
	FExoSuitUpgradeState SavedSuitUpgrades;

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Save")
	TArray<FAmberMomentRecord> SavedExtractedMoments;

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Save")
	EKairoGraphicsProfile SavedGraphicsProfile = EKairoGraphicsProfile::LumenHigh;

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Save")
	int32 TotalSurfaceSheltersDestabilized = 0;

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Save")
	int32 CompletedRunCount = 0;

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Save")
	float BestExtractionTimeSeconds = 0.0f;
};
