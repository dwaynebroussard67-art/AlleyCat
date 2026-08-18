// An encounter volume (GDD C, GDD O).
//
// This is the authoring unit that a level designer places, and it is the thing
// the build-blocking metric instruments: "If any volume shows fighting as
// faster AND lower-risk than traversal for median players, the volume is
// redesigned."
#pragma once

#include "CoreMinimal.h"
#include "ACCorneredComponent.h"
#include "GameFramework/Actor.h"
#include "ACEncounterVolume.generated.h"

class UBoxComponent;

UCLASS()
class ALLEYCAT_API AACEncounterVolume : public AActor
{
	GENERATED_BODY()

public:
	AACEncounterVolume();

	virtual void BeginPlay() override;

	/**
	 * Flags this volume as no-hostile. Misfit Ministries sets this, and the
	 * Cornered evaluator treats it as an absolute veto.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alley Cat|Encounter")
	bool bNoHostile = false;

	/** Every hostile has a name, a face, and a reason to be there. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alley Cat|Encounter")
	TArray<FACHostile> Hostiles;

	/**
	 * Instrumentation for the build-blocking metric. Measured over playtests:
	 * median seconds to leave this volume by traversal vs. by fighting.
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Alley Cat|Telemetry")
	float MedianTraversalExitSeconds = 0.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Alley Cat|Telemetry")
	float MedianCombatExitSeconds = 0.f;

	/**
	 * The invariant: combat must never be the optimal route out of a volume.
	 * Returns false when this volume needs redesign.
	 */
	UFUNCTION(BlueprintCallable, Category = "Alley Cat|Telemetry")
	bool PassesCombatIsNeverOptimal() const;

	UFUNCTION()
	void OnPlayerEnter(UPrimitiveComponent* Overlapped, AActor* Other,
		UPrimitiveComponent* OtherComp, int32 BodyIndex, bool bFromSweep,
		const FHitResult& Sweep);

	UFUNCTION()
	void OnPlayerExit(UPrimitiveComponent* Overlapped, AActor* Other,
		UPrimitiveComponent* OtherComp, int32 BodyIndex);

private:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UBoxComponent> Bounds;
};
