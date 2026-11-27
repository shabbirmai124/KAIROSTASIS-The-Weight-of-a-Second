// Copyright KAIROSTASIS Studio. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CyclicalLoopVolume.generated.h"

class UBoxComponent;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnCyclicalLoopPhaseChanged, bool /*bIsRewindHalf*/);

/**
 * 90-second cyclical temporal loop controller (Glass Arboretum biome pattern).
 * Alternates between forward destruction (0-45s) and deterministic rewind (45-90s).
 */
UCLASS()
class KAIROSTASIS_API ACyclicalLoopVolume : public AActor
{
	GENERATED_BODY()

public:
	ACyclicalLoopVolume();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaTime) override;

	void ConfigureLoopVolume(const FVector& InBoxExtentCm, float InCycleDurationSeconds);

	float GetCycleProgressAlpha() const { return FMath::Clamp(ElapsedInCycle / FMath::Max(1.0f, CycleDurationSeconds), 0.0f, 1.0f); }
	bool IsInRewindHalf() const { return bCurrentRewindHalf; }

	FOnCyclicalLoopPhaseChanged OnCyclicalLoopPhaseChanged;

private:
	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Temporal")
	TObjectPtr<UBoxComponent> LoopBounds = nullptr;

	UPROPERTY(EditAnywhere, Category = "KAIROSTASIS|Temporal")
	FVector BoxExtentCm = FVector(650.0, 650.0, 400.0);

	UPROPERTY(EditAnywhere, Category = "KAIROSTASIS|Temporal")
	float CycleDurationSeconds = 90.0f;

	float ElapsedInCycle = 0.0f;
	bool bCurrentRewindHalf = false;
	int32 RegisteredZoneId = INDEX_NONE;
};
