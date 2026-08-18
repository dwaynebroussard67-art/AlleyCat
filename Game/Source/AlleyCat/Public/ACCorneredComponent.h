// UE5 wrapper over the Cornered core (GDD C).
//
// HARD DESIGN CONSTRAINT: there is no attack input in the default moveset.
// This component is where that constraint is enforced against real player
// input: the defensive action is only routed when the core says the world has
// physically cornered Alley. A designer cannot bind an attack in Blueprint,
// because there is no attack function to bind.
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Cornered.h"
#include "ACCorneredComponent.generated.h"

class UACMomentumComponent;

UENUM(BlueprintType)
enum class EACDefensiveAction : uint8
{
	Strike UMETA(DisplayName = "Strike"),
	Bite   UMETA(DisplayName = "Bite"),
	Break  UMETA(DisplayName = "Break the encirclement")
};

USTRUCT(BlueprintType)
struct FACHostile
{
	GENERATED_BODY()

	/** Every hostile has a name. Never "an enemy". */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alley Cat")
	FString Name;

	/** The portrait used in Nine's second montage. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alley Cat")
	FString FaceId;

	/** Why they are here. Authored, never generated. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alley Cat")
	FString Reason;

	/** Deterministic ordering when several enter at once. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alley Cat")
	int32 Order = 0;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FACCorneredEntered);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FACCorneredResolved, bool, bFought);

UCLASS(ClassGroup = (AlleyCat), meta = (BlueprintSpawnableComponent))
class ALLEYCAT_API UACCorneredComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UACCorneredComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType,
		FActorComponentTickFunction* ThisTickFunction) override;

	/**
	 * The defensive verb. Returns false when not Cornered -- which is the
	 * code-level expression of the hard constraint. The player's traversal
	 * button is remapped to this ONLY while Cornered is active.
	 */
	UFUNCTION(BlueprintCallable, Category = "Alley Cat|Cornered")
	bool TryDefensiveAction(EACDefensiveAction Action);

	UFUNCTION(BlueprintPure, Category = "Alley Cat|Cornered")
	bool IsCornered() const;

	/** 0..1. 1 = the camera crowds in until it is uncomfortable to watch. */
	UFUNCTION(BlueprintPure, Category = "Alley Cat|Cornered")
	float GetCameraCrowdIn() const;

	UFUNCTION(BlueprintPure, Category = "Alley Cat|Cornered")
	float GetColorDesaturation() const;

	/** The score strips to a single held note. */
	UFUNCTION(BlueprintPure, Category = "Alley Cat|Cornered")
	bool IsScoreStripped() const;

	UFUNCTION(BlueprintPure, Category = "Alley Cat|Cornered")
	int32 GetTotalEncounters() const;

	UFUNCTION(BlueprintPure, Category = "Alley Cat|Cornered")
	int32 GetTotalFought() const;

	/** Every face the player has been cornered with, in order (GDD F). */
	UFUNCTION(BlueprintPure, Category = "Alley Cat|Cornered")
	TArray<FString> GetMontageFaces() const;

	UPROPERTY(BlueprintAssignable, Category = "Alley Cat|Cornered")
	FACCorneredEntered OnCorneredEntered;

	UPROPERTY(BlueprintAssignable, Category = "Alley Cat|Cornered")
	FACCorneredResolved OnCorneredResolved;

	/**
	 * Marks this actor's current volume as no-hostile. Set by the Misfit
	 * Ministries trigger. GDD O asserts Cornered here is IMPOSSIBLE, and the
	 * assert is at cook time, not runtime.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alley Cat|Cornered")
	bool bVolumeIsNoHostile = false;

	/** Hostiles currently pressing Alley, supplied by the encounter volume. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alley Cat|Cornered")
	TArray<FACHostile> ActiveHostiles;

	/** Set by the traversal component each frame. */
	UPROPERTY(BlueprintReadWrite, Category = "Alley Cat|Cornered")
	bool bAnchorInReach = true;

	UPROPERTY(BlueprintReadWrite, Category = "Alley Cat|Cornered")
	bool bSqueezeExitOpen = true;

	UPROPERTY(BlueprintReadWrite, Category = "Alley Cat|Cornered")
	bool bHostileClosingWithLOS = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alley Cat|Cornered")
	int32 CurrentChapter = 1;

	const ac::CorneredSystem& Core() const { return Cornered; }

private:
	ac::CorneredSystem Cornered;
	UPROPERTY() TObjectPtr<UACMomentumComponent> MomentumComp;
	bool bWasActive = false;
};
