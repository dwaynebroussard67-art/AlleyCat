// UE5 wrapper over the engine-agnostic Momentum core (GDD B).
//
// The component owns NO rules. Every rule lives in Core/Momentum.h so it can
// be falsified by the standalone verification harness. This class translates
// the core's tier into camera, audio and material channels.
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Momentum.h"
#include "ACMomentumComponent.generated.h"

UENUM(BlueprintType)
enum class EACMomentumTier : uint8
{
	Cold    UMETA(DisplayName = "Cold"),
	Warm    UMETA(DisplayName = "Warm"),
	Hot     UMETA(DisplayName = "Hot"),
	Sailing UMETA(DisplayName = "Sailing")
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FACMomentumTierChanged,
	EACMomentumTier, OldTier, EACMomentumTier, NewTier);

UCLASS(ClassGroup = (AlleyCat), meta = (BlueprintSpawnableComponent))
class ALLEYCAT_API UACMomentumComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UACMomentumComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType,
		FActorComponentTickFunction* ThisTickFunction) override;

	/** A traversal anchor was successfully taken. */
	UFUNCTION(BlueprintCallable, Category = "Alley Cat|Momentum")
	void NotifyAnchorTaken(uint8 SurfaceIndex = 0);

	UFUNCTION(BlueprintCallable, Category = "Alley Cat|Momentum")
	void NotifyGrounded();

	UFUNCTION(BlueprintCallable, Category = "Alley Cat|Momentum")
	void NotifyAirborne();

	/** GDD B: Read explicitly costs ALL Momentum. Knowing requires standing still. */
	UFUNCTION(BlueprintCallable, Category = "Alley Cat|Momentum")
	void NotifyRead();

	UFUNCTION(BlueprintCallable, Category = "Alley Cat|Momentum")
	void NotifyCling(float Seconds);

	/** Misfit Ministries: Momentum cannot be built inside it (GDD G). */
	UFUNCTION(BlueprintCallable, Category = "Alley Cat|Momentum")
	void SetDeadZone(bool bDead);

	UFUNCTION(BlueprintPure, Category = "Alley Cat|Momentum")
	EACMomentumTier GetTier() const;

	UFUNCTION(BlueprintPure, Category = "Alley Cat|Momentum")
	int32 GetChainCount() const;

	/** Cornered condition 1. */
	UFUNCTION(BlueprintPure, Category = "Alley Cat|Momentum")
	bool IsCold() const;

	/** Sailing is where Alley's VO monologues live. */
	UFUNCTION(BlueprintPure, Category = "Alley Cat|Momentum")
	bool IsSailing() const;

	/** Presentation drivers, all derived from the tier -- no authored curves. */
	UFUNCTION(BlueprintPure, Category = "Alley Cat|Momentum")
	float GetCameraDistanceScale() const;

	UFUNCTION(BlueprintPure, Category = "Alley Cat|Momentum")
	float GetFovBonusDegrees() const;

	UFUNCTION(BlueprintPure, Category = "Alley Cat|Momentum")
	float GetCityAudioDuck() const;

	/** Fires on every tier transition. Drives audio layers and fur. */
	UPROPERTY(BlueprintAssignable, Category = "Alley Cat|Momentum")
	FACMomentumTierChanged OnTierChanged;

	/** Direct access for other native systems (Cornered, pursuit AI). */
	const ac::Momentum& Core() const { return Momentum; }

	/**
	 * How far the camera interpolates toward its target scale per second.
	 * Deliberately slow: the tier change must be felt, not seen as a snap.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alley Cat|Momentum")
	float CameraInterpSpeed = 3.5f;

private:
	ac::Momentum Momentum;
	EACMomentumTier LastBroadcastTier = EACMomentumTier::Cold;
};
