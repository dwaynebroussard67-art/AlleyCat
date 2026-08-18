#include "ACAnchorActor.h"

#include "Components/SceneComponent.h"

AACAnchorActor::AACAnchorActor()
{
	PrimaryActorTick.bCanEverTick = false;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
	// Anchors are invisible in play: the player reads the architecture, not a
	// floating marker. They are editor-only gizmos.
	SetActorHiddenInGame(true);
}
