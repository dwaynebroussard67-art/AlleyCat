#include "ACMomentumComponent.h"

namespace
{
	EACMomentumTier ToBP(ac::EMomentumTier T)
	{
		switch (T)
		{
		case ac::EMomentumTier::Cold:    return EACMomentumTier::Cold;
		case ac::EMomentumTier::Warm:    return EACMomentumTier::Warm;
		case ac::EMomentumTier::Hot:     return EACMomentumTier::Hot;
		case ac::EMomentumTier::Sailing: return EACMomentumTier::Sailing;
		}
		return EACMomentumTier::Cold;
	}
}

UACMomentumComponent::UACMomentumComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
}

void UACMomentumComponent::BeginPlay()
{
	Super::BeginPlay();
	Momentum.Reset();
	LastBroadcastTier = EACMomentumTier::Cold;
}

void UACMomentumComponent::TickComponent(float DeltaTime, ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	Momentum.Tick(DeltaTime);

	const EACMomentumTier Now = ToBP(Momentum.Tier());
	if (Now != LastBroadcastTier)
	{
		const EACMomentumTier Old = LastBroadcastTier;
		LastBroadcastTier = Now;
		OnTierChanged.Broadcast(Old, Now);
	}
}

void UACMomentumComponent::NotifyAnchorTaken(uint8 SurfaceIndex)
{
	const uint8 Clamped = FMath::Min<uint8>(
		SurfaceIndex, static_cast<uint8>(ac::ESurface::_Count) - 1);
	Momentum.OnAnchorTaken(static_cast<ac::ESurface>(Clamped));
}

void UACMomentumComponent::NotifyGrounded()  { Momentum.OnGrounded(); }
void UACMomentumComponent::NotifyAirborne()  { Momentum.OnAirborne(); }
void UACMomentumComponent::NotifyRead()      { Momentum.OnRead(); }

void UACMomentumComponent::NotifyCling(float Seconds)
{
	Momentum.OnCling(Seconds);
}

void UACMomentumComponent::SetDeadZone(bool bDead)
{
	Momentum.SetDeadZone(bDead);
}

EACMomentumTier UACMomentumComponent::GetTier() const { return ToBP(Momentum.Tier()); }
int32 UACMomentumComponent::GetChainCount() const { return Momentum.ChainCount(); }
bool UACMomentumComponent::IsCold() const { return Momentum.CorneredConditionMet(); }
bool UACMomentumComponent::IsSailing() const { return Momentum.IsSailing(); }

float UACMomentumComponent::GetCameraDistanceScale() const
{
	return Momentum.CameraDistanceScale();
}

float UACMomentumComponent::GetFovBonusDegrees() const
{
	return Momentum.FovBonusDegrees();
}

float UACMomentumComponent::GetCityAudioDuck() const
{
	return Momentum.AudioCityDuck();
}
