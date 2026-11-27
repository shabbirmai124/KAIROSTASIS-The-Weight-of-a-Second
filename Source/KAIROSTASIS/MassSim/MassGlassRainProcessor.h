// Copyright KAIROSTASIS Studio. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "MassProcessor.h"
#include "MassGlassRainProcessor.generated.h"

/**
 * MassEntity ECS processor updating 50,000+ Glass-Rain droplets per tick,
 * querying UEntropyWorldSubsystem for local time dilation, wrapping droplets
 * inside field bounds, and computing relative kinetic impact damage against
 * the Null-Walker character.
 */
UCLASS()
class KAIROSTASIS_API UMassGlassRainProcessor : public UMassProcessor
{
	GENERATED_BODY()

public:
	UMassGlassRainProcessor();

protected:
	virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;
	virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

private:
	FMassEntityQuery EntityQuery;
};
