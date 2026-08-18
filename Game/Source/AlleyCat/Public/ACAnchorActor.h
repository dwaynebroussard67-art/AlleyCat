// A traversal anchor (GDD B).
//
// Level design carries the theme (GDD G): anchor DENSITY is the primary
// authoring dial in this game. Dense in The Bricks, almost absent in The Pawn
// Lot, thinning to nothing as you approach the church.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ACAnchorActor.generated.h"

class UBillboardComponent;

UENUM(BlueprintType)
enum class EACSurface : uint8
{
	Brick       UMETA(DisplayName = "Brick"),
	ChainLink   UMETA(DisplayName = "Chain-link"),
	SheetMetal  UMETA(DisplayName = "Sheet metal"),
	WetConcrete UMETA(DisplayName = "Wet concrete")
};

UCLASS()
class ALLEYCAT_API AACAnchorActor : public AActor
{
	GENERATED_BODY()

public:
	AACAnchorActor();

	/** Distinct grip values and distinct audio per surface. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alley Cat|Anchor")
	EACSurface Surface = EACSurface::Brick;

	/** A gap no dog can follow through. Also an escape from Cornered. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alley Cat|Anchor")
	bool bIsSqueezeGap = false;

	/** Set at runtime when a dynamic object blocks this anchor. */
	UPROPERTY(BlueprintReadWrite, Category = "Alley Cat|Anchor")
	bool bOccluded = false;

private:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> Root;
};
