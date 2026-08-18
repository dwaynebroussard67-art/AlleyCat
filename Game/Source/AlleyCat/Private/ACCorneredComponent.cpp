#include "ACCorneredComponent.h"

#include "ACMomentumComponent.h"

UACCorneredComponent::UACCorneredComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	// Must tick after Momentum so condition 1 reads this frame's tier.
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
}

void UACCorneredComponent::BeginPlay()
{
	Super::BeginPlay();
	if (AActor* Owner = GetOwner())
	{
		MomentumComp = Owner->FindComponentByClass<UACMomentumComponent>();
	}
}

void UACCorneredComponent::TickComponent(float DeltaTime, ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	ac::CorneredQuery Q;
	Q.momentum_cold = MomentumComp ? MomentumComp->IsCold() : true;
	Q.anchor_in_reach = bAnchorInReach;
	Q.hostile_closing_with_los = bHostileClosingWithLOS;
	Q.squeeze_exit_open = bSqueezeExitOpen;
	Q.volume_is_no_hostile = bVolumeIsNoHostile;

	std::vector<ac::Hostile> Hostiles;
	Hostiles.reserve(ActiveHostiles.Num());
	for (const FACHostile& H : ActiveHostiles)
	{
		ac::Hostile Core;
		Core.name = TCHAR_TO_UTF8(*H.Name);
		Core.face_id = TCHAR_TO_UTF8(*H.FaceId);
		Core.reason = TCHAR_TO_UTF8(*H.Reason);
		Core.order = H.Order;
		Hostiles.push_back(std::move(Core));
	}

	// District is resolved by the campaign subsystem in the shipping build;
	// the component only needs it for the encounter record.
	const bool bEntered = Cornered.Update(Q, std::move(Hostiles), CurrentChapter,
		ac::EDistrict::TheBricks);

	if (bEntered)
	{
		// The camera drops to a tight low angle, the score strips to a single
		// held note, the grade desaturates, and Alley's ears flatten. The
		// player is told in the language of the game, not a tutorial popup.
		OnCorneredEntered.Broadcast();
		bWasActive = true;
	}
	else if (bWasActive && !Cornered.IsActive())
	{
		bWasActive = false;
		const auto& History = Cornered.History();
		const bool bFought = !History.empty() && History.back().fought;
		OnCorneredResolved.Broadcast(bFought);
	}
}

bool UACCorneredComponent::TryDefensiveAction(EACDefensiveAction Action)
{
	ac::EDefensiveAction Core = ac::EDefensiveAction::Strike;
	switch (Action)
	{
	case EACDefensiveAction::Strike: Core = ac::EDefensiveAction::Strike; break;
	case EACDefensiveAction::Bite:   Core = ac::EDefensiveAction::Bite;   break;
	case EACDefensiveAction::Break:  Core = ac::EDefensiveAction::Break;  break;
	}
	return Cornered.ApplyDefensive(Core);
}

bool UACCorneredComponent::IsCornered() const { return Cornered.IsActive(); }
float UACCorneredComponent::GetCameraCrowdIn() const { return Cornered.CameraCrowdIn(); }
float UACCorneredComponent::GetColorDesaturation() const { return Cornered.ColorDesaturation(); }
bool UACCorneredComponent::IsScoreStripped() const { return Cornered.ScoreStrippedToHeldNote(); }
int32 UACCorneredComponent::GetTotalEncounters() const { return Cornered.TotalEncounters(); }
int32 UACCorneredComponent::GetTotalFought() const { return Cornered.TotalFought(); }

TArray<FString> UACCorneredComponent::GetMontageFaces() const
{
	TArray<FString> Out;
	for (const ac::Hostile& H : Cornered.MontageFaces())
	{
		Out.Add(FString(UTF8_TO_TCHAR(H.face_id.c_str())));
	}
	return Out;
}
