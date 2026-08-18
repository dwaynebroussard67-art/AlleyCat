#include "ACEncounterVolume.h"

#include "ACAlleyCharacter.h"
#include "Components/BoxComponent.h"

AACEncounterVolume::AACEncounterVolume()
{
	PrimaryActorTick.bCanEverTick = false;

	Bounds = CreateDefaultSubobject<UBoxComponent>(TEXT("Bounds"));
	Bounds->SetBoxExtent(FVector(600.f, 600.f, 300.f));
	Bounds->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Bounds->SetCollisionResponseToAllChannels(ECR_Overlap);
	RootComponent = Bounds;
}

void AACEncounterVolume::BeginPlay()
{
	Super::BeginPlay();

	Bounds->OnComponentBeginOverlap.AddDynamic(this, &AACEncounterVolume::OnPlayerEnter);
	Bounds->OnComponentEndOverlap.AddDynamic(this, &AACEncounterVolume::OnPlayerExit);

	// Cook-time assert, expressed here for the standalone editor check: a
	// no-hostile volume may not contain hostiles. This is the ministry rule and
	// it must be impossible to violate by accident.
	checkf(!(bNoHostile && Hostiles.Num() > 0),
		TEXT("ALLEY CAT: no-hostile volume '%s' declares %d hostiles. "
		     "Cornered inside Misfit Ministries must be impossible."),
		*GetName(), Hostiles.Num());
}

bool AACEncounterVolume::PassesCombatIsNeverOptimal() const
{
	// No data yet is not a pass and not a fail; it is untested.
	if (MedianCombatExitSeconds <= 0.f || MedianTraversalExitSeconds <= 0.f)
	{
		return true;
	}
	// Fighting must never be the faster way out.
	return MedianCombatExitSeconds >= MedianTraversalExitSeconds;
}

void AACEncounterVolume::OnPlayerEnter(UPrimitiveComponent*, AActor* Other,
	UPrimitiveComponent*, int32, bool, const FHitResult&)
{
	AACAlleyCharacter* Alley = Cast<AACAlleyCharacter>(Other);
	if (!Alley || !Alley->Cornered) return;

	Alley->Cornered->bVolumeIsNoHostile = bNoHostile;
	Alley->Cornered->ActiveHostiles = Hostiles;
	Alley->Cornered->bHostileClosingWithLOS = !bNoHostile && Hostiles.Num() > 0;

	// Momentum cannot be built inside a no-hostile sanctuary (GDD G).
	if (bNoHostile && Alley->Momentum)
	{
		Alley->Momentum->SetDeadZone(true);
	}
}

void AACEncounterVolume::OnPlayerExit(UPrimitiveComponent*, AActor* Other,
	UPrimitiveComponent*, int32)
{
	AACAlleyCharacter* Alley = Cast<AACAlleyCharacter>(Other);
	if (!Alley || !Alley->Cornered) return;

	Alley->Cornered->bVolumeIsNoHostile = false;
	Alley->Cornered->ActiveHostiles.Empty();
	Alley->Cornered->bHostileClosingWithLOS = false;

	if (Alley->Momentum)
	{
		Alley->Momentum->SetDeadZone(false);
	}
}
