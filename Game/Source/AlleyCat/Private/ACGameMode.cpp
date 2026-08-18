#include "ACGameMode.h"

#include "ACAlleyCharacter.h"
#include "ACCampaignSubsystem.h"
#include "Engine/GameInstance.h"

AACGameMode::AACGameMode()
{
	DefaultPawnClass = AACAlleyCharacter::StaticClass();
}

void AACGameMode::BeginPlay()
{
	Super::BeginPlay();

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UACCampaignSubsystem* Campaign = GI->GetSubsystem<UACCampaignSubsystem>())
		{
			if (Campaign->GetCurrentChapter() == 0)
			{
				Campaign->BeginCampaign();
			}

			// Systemic invariants are checked on every level load in
			// development builds. A violation is a release blocker.
#if !UE_BUILD_SHIPPING
			for (const FString& V : Campaign->CheckInvariants())
			{
				UE_LOG(LogTemp, Error, TEXT("[ALLEY CAT INVARIANT] %s"), *V);
				ensureMsgf(false, TEXT("Invariant violated: %s"), *V);
			}
#endif
		}
	}
}
