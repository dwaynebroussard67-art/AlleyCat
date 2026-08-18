#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "ACGameMode.generated.h"

UCLASS()
class ALLEYCAT_API AACGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AACGameMode();

	virtual void BeginPlay() override;

	/** Which district this level is. Drives anchor density expectations. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alley Cat")
	uint8 District = 0;

	/**
	 * Misfit Ministries and any other authored no-hostile volume. Asserted at
	 * cook time: a hostile spawner inside a no-hostile level is a cook error,
	 * not a runtime warning (GDD O).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alley Cat")
	bool bNoHostileLevel = false;
};
