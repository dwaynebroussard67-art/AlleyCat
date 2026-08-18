// UE5 wrapper over the Collar + Name cores (GDD D, E).
//
// The collar is diegetic, visible and worn. Names taken are etched into the
// band and readable on the character model, so this component drives material
// parameters directly -- there is no separate reputation HUD, by design.
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Collar.h"
#include "Names.h"
#include "ACCollarComponent.generated.h"

UENUM(BlueprintType)
enum class EACCollarRead : uint8
{
	Unreadable  UMETA(DisplayName = "Unreadable"),
	Useful      UMETA(DisplayName = "Useful"),
	Untouchable UMETA(DisplayName = "Untouchable"),
	Dangerous   UMETA(DisplayName = "Dangerous"),
	Known       UMETA(DisplayName = "Known")
};

UENUM(BlueprintType)
enum class EACName : uint8
{
	None     UMETA(DisplayName = "None"),
	Player   UMETA(DisplayName = "Player"),
	Baller   UMETA(DisplayName = "Baller"),
	Legend   UMETA(DisplayName = "Legend"),
	BigDog   UMETA(DisplayName = "Big Dog"),
	Nobody   UMETA(DisplayName = "Nobody"),
	Stray    UMETA(DisplayName = "Stray"),
	Favorite UMETA(DisplayName = "Favorite"),
	Ghost    UMETA(DisplayName = "Ghost")
};

UENUM(BlueprintType)
enum class EACNameRemoveResult : uint8
{
	Removed,
	NotHeld,
	SelfAppliedLocked,
	TooEarly
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FACNameTaken, EACName, Name, bool, bSelfApplied);

UCLASS(ClassGroup = (AlleyCat), meta = (BlueprintSpawnableComponent))
class ALLEYCAT_API UACCollarComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UACCollarComponent();

	/**
	 * Take an offered Name. Grants a real, immediate, permanent buff, etches
	 * the band, and changes NPC dialogue routing citywide.
	 */
	UFUNCTION(BlueprintCallable, Category = "Alley Cat|Names")
	bool TakeName(EACName Name, int32 Chapter);

	/** Refusal grants nothing but optionality. There is no refusal bonus. */
	UFUNCTION(BlueprintCallable, Category = "Alley Cat|Names")
	void LetNamePass(EACName Name);

	UFUNCTION(BlueprintCallable, Category = "Alley Cat|Names")
	EACNameRemoveResult RemoveName(EACName Name, int32 Chapter);

	UFUNCTION(BlueprintPure, Category = "Alley Cat|Names")
	bool HasName(EACName Name) const;

	/** What is visibly etched on the band, in the order taken. */
	UFUNCTION(BlueprintPure, Category = "Alley Cat|Names")
	TArray<FString> GetEtchedBand() const;

	/** The endgame reads the count of unetched space on the collar. */
	UFUNCTION(BlueprintPure, Category = "Alley Cat|Names")
	int32 GetUnetchedSettings() const;

	UFUNCTION(BlueprintPure, Category = "Alley Cat|Names")
	bool HasAnySelfAppliedName() const;

	/** Aggregate buffs, self-applied Names counted double. */
	UFUNCTION(BlueprintPure, Category = "Alley Cat|Names")
	float GetMomentumRetentionBonus() const;

	UFUNCTION(BlueprintPure, Category = "Alley Cat|Names")
	int32 GetAuthority() const;

	/** The Read an NPC performs on Alley when he enters their awareness. */
	UFUNCTION(BlueprintCallable, Category = "Alley Cat|Collar")
	EACCollarRead PerformRead(int32 Chapter, uint8 District, int32 CorneredTotal,
		int32 CorneredFought, bool bInsideMinistry, bool bNpcKnowsAlley) const;

	/** 0..100. Power is anti-correlated with information (GDD E). */
	UFUNCTION(BlueprintCallable, Category = "Alley Cat|Collar")
	int32 GetInformationYield(int32 Chapter, uint8 District, int32 CorneredTotal,
		int32 CorneredFought, bool bInsideMinistry, bool bNpcKnowsAlley) const;

	UFUNCTION(BlueprintCallable, Category = "Alley Cat|Collar")
	void ServiceCollar(int32 Chapter);

	UFUNCTION(BlueprintCallable, Category = "Alley Cat|Collar")
	void AddGrime(float Amount);

	/** 0 = just serviced, 1 = filthy. Drives the diamond material. */
	UFUNCTION(BlueprintPure, Category = "Alley Cat|Collar")
	float GetGrime() const;

	UFUNCTION(BlueprintPure, Category = "Alley Cat|Collar")
	bool IsNinthSettingFilled() const;

	UFUNCTION(BlueprintPure, Category = "Alley Cat|Collar")
	bool IsCollarWorn() const;

	UPROPERTY(BlueprintAssignable, Category = "Alley Cat|Names")
	FACNameTaken OnNameTaken;

	ac::NameSystem& NamesCore() { return Names; }
	ac::Collar& CollarCore() { return Collar; }

private:
	ac::NameSystem Names;
	ac::Collar Collar;
};
