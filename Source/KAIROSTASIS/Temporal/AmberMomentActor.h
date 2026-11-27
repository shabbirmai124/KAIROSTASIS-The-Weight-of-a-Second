// Copyright KAIROSTASIS Studio. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/KairoTypes.h"
#include "AmberMomentActor.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;
class USphereComponent;
class UKairoAmberMomentDataAsset;

DECLARE_MULTICAST_DELEGATE_TwoParams(FOnAmberMomentExtracted, const FAmberMomentRecord& /*Record*/, float /*EscapeDurationSeconds*/);

/**
 * Extractable pre-Shear historical vignette frozen inside a temporal pocket.
 * Extracting it preserves Earth's history for the orbital arks while destabilizing
 * surrounding temporal fields and triggering a timed collapse escape sequence.
 */
UCLASS()
class KAIROSTASIS_API AAmberMomentActor : public AActor
{
	GENERATED_BODY()

public:
	AAmberMomentActor();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	/** Begins or continues extraction while Null-Walker holds interaction within range. */
	bool AdvanceExtraction(float DeltaTime);

	/** Resets partial extraction progress if Null-Walker disengages early. */
	void CancelExtractionProgress();

	/** Configures metadata programmatically for pure C++ levels without asset files. */
	void ConfigureAmberMoment(const FAmberMomentRecord& InRecord, float InRequiredDurationSeconds, float InDestabilizationRadiusCm, float InEscapeDurationSeconds);

	bool IsExtracted() const { return bIsExtracted; }
	float GetExtractionProgressAlpha() const { return FMath::Clamp(ExtractionElapsed / FMath::Max(0.1f, RequiredExtractionSeconds), 0.0f, 1.0f); }
	float GetInteractRadiusCm() const { return InteractRadiusCm; }
	float GetEscapeSequenceDurationSeconds() const { return EscapeSequenceDurationSeconds; }
	const FAmberMomentRecord& GetMomentRecord() const { return MomentRecord; }

	FOnAmberMomentExtracted OnAmberMomentExtracted;

private:
	void CompleteExtraction();

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Amber")
	TObjectPtr<USphereComponent> InteractSphere;

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Amber")
	TObjectPtr<UStaticMeshComponent> AmberShellMesh;

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Amber")
	TObjectPtr<UStaticMeshComponent> FrozenFigureCoreMesh;

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Amber")
	TObjectPtr<UStaticMeshComponent> FrozenDropOrbMesh;

	UPROPERTY(VisibleAnywhere, Category = "KAIROSTASIS|Amber")
	TObjectPtr<UPointLightComponent> AmberGlowLight;

	UPROPERTY(EditAnywhere, Category = "KAIROSTASIS|Amber")
	TObjectPtr<UKairoAmberMomentDataAsset> MomentDataAsset;

	UPROPERTY(EditAnywhere, Category = "KAIROSTASIS|Amber")
	FAmberMomentRecord MomentRecord;

	UPROPERTY(EditAnywhere, Category = "KAIROSTASIS|Amber")
	float InteractRadiusCm = 280.0f;

	UPROPERTY(EditAnywhere, Category = "KAIROSTASIS|Amber")
	float RequiredExtractionSeconds = 2.5f;

	UPROPERTY(EditAnywhere, Category = "KAIROSTASIS|Amber")
	float DestabilizationRadiusCm = 3500.0f;

	UPROPERTY(EditAnywhere, Category = "KAIROSTASIS|Amber")
	float EscapeSequenceDurationSeconds = 45.0f;

	float ExtractionElapsed = 0.0f;
	float HoverPhase = 0.0f;
	bool bIsExtracted = false;
};
