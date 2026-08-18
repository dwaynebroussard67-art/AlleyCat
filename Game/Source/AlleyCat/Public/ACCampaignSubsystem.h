// The campaign spine as a UE GameInstanceSubsystem (GDD I, F, I.2).
//
// Owns chapter flow, Nine's three questions, voice drift and the three
// endings. Persists across level transitions, which is what lets the collar
// and the event log survive a district change.
#pragma once

#include "CoreMinimal.h"
#include "Campaign.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ACCampaignSubsystem.generated.h"

UENUM(BlueprintType)
enum class EACEnding : uint8
{
	None  UMETA(DisplayName = "None"),
	Fight UMETA(DisplayName = "Fight"),
	Run   UMETA(DisplayName = "Run"),
	Stay  UMETA(DisplayName = "Stay")
};

UENUM(BlueprintType)
enum class EACVoiceRegister : uint8
{
	Warm  UMETA(DisplayName = "Warm"),
	Level UMETA(DisplayName = "Level"),
	Cold  UMETA(DisplayName = "Cold")
};

USTRUCT(BlueprintType)
struct FACNineMontage
{
	GENERATED_BODY()

	/** The absence IS the content. Never skip or shorten a held-black montage. */
	UPROPERTY(BlueprintReadOnly, Category = "Alley Cat")
	bool bHeldBlack = false;

	UPROPERTY(BlueprintReadOnly, Category = "Alley Cat")
	TArray<FString> Frames;

	UPROPERTY(BlueprintReadOnly, Category = "Alley Cat")
	float DurationSeconds = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Alley Cat")
	FString ClosingLine;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FACChapterChanged, int32, Chapter);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FACEndingReached, EACEnding, Ending);

UCLASS()
class ALLEYCAT_API UACCampaignSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	UFUNCTION(BlueprintCallable, Category = "Alley Cat|Campaign")
	void BeginCampaign();

	UFUNCTION(BlueprintCallable, Category = "Alley Cat|Campaign")
	bool AdvanceChapter();

	UFUNCTION(BlueprintPure, Category = "Alley Cat|Campaign")
	int32 GetCurrentChapter() const;

	UFUNCTION(BlueprintPure, Category = "Alley Cat|Campaign")
	FString GetCurrentChapterTitle() const;

	/** Ch.6 removes traversal entirely. Taking it away has to hurt. */
	UFUNCTION(BlueprintPure, Category = "Alley Cat|Campaign")
	bool IsTraversalEnabled() const;

	UFUNCTION(BlueprintPure, Category = "Alley Cat|Campaign")
	bool IsCombatPossible() const;

	// --- Nine (GDD F) -------------------------------------------------------
	UFUNCTION(BlueprintCallable, Category = "Alley Cat|Nine")
	bool CanFireNine(int32 EncounterIndex) const;

	UFUNCTION(BlueprintCallable, Category = "Alley Cat|Nine")
	FACNineMontage FireNine(int32 EncounterIndex);

	UFUNCTION(BlueprintPure, Category = "Alley Cat|Nine")
	bool IsNuraRevealed() const;

	// --- consequence --------------------------------------------------------
	UFUNCTION(BlueprintPure, Category = "Alley Cat|Campaign")
	int32 GetScars() const;

	/** He gets colder to listen to. Selects the VO mix. */
	UFUNCTION(BlueprintPure, Category = "Alley Cat|Campaign")
	EACVoiceRegister GetVoiceRegister() const;

	UFUNCTION(BlueprintCallable, Category = "Alley Cat|Campaign")
	void RecordCorneredResolved(bool bFought, int32 Exchanges, uint8 District);

	// --- the ending (GDD I.2) ----------------------------------------------
	UFUNCTION(BlueprintPure, Category = "Alley Cat|Ending")
	bool IsAtFinale() const;

	UFUNCTION(BlueprintCallable, Category = "Alley Cat|Ending")
	void FinaleFight();

	UFUNCTION(BlueprintCallable, Category = "Alley Cat|Ending")
	void FinaleRun();

	/**
	 * Called every frame during the finale while NO input has been received.
	 * There is no prompt, no button glyph, and no tutorial has ever taught
	 * this. The player must simply not press anything.
	 */
	UFUNCTION(BlueprintCallable, Category = "Alley Cat|Ending")
	void FinaleTickNoInput(float DeltaTime);

	UFUNCTION(BlueprintPure, Category = "Alley Cat|Ending")
	EACEnding GetEnding() const;

	UFUNCTION(BlueprintPure, Category = "Alley Cat|Ending")
	FString GetEndingText() const;

	/** 0..1 progress through the Stay window. NEVER shown to the player. */
	UFUNCTION(BlueprintPure, Category = "Alley Cat|Ending")
	float GetStayProgressForTelemetryOnly() const;

	// --- save ---------------------------------------------------------------
	UFUNCTION(BlueprintCallable, Category = "Alley Cat|Save")
	FString SerializeCampaign() const;

	/** False on a corrupt or truncated log: roll back, never partial-load. */
	UFUNCTION(BlueprintCallable, Category = "Alley Cat|Save")
	bool DeserializeCampaign(const FString& Blob);

	/** Systemic invariants (GDD O). Non-empty result is a release blocker. */
	UFUNCTION(BlueprintCallable, Category = "Alley Cat|Verification")
	TArray<FString> CheckInvariants() const;

	UPROPERTY(BlueprintAssignable, Category = "Alley Cat|Campaign")
	FACChapterChanged OnChapterChanged;

	UPROPERTY(BlueprintAssignable, Category = "Alley Cat|Ending")
	FACEndingReached OnEndingReached;

	ac::Campaign& Core() { return Campaign; }

private:
	ac::Campaign Campaign;
	EACEnding LastBroadcastEnding = EACEnding::None;
};
