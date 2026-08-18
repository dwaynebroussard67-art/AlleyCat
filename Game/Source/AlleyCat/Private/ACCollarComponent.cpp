#include "ACCollarComponent.h"

namespace
{
	ac::ENameId ToCore(EACName N)
	{
		switch (N)
		{
		case EACName::Player:   return ac::ENameId::Player;
		case EACName::Baller:   return ac::ENameId::Baller;
		case EACName::Legend:   return ac::ENameId::Legend;
		case EACName::BigDog:   return ac::ENameId::BigDog;
		case EACName::Nobody:   return ac::ENameId::Nobody;
		case EACName::Stray:    return ac::ENameId::Stray;
		case EACName::Favorite: return ac::ENameId::Favorite;
		case EACName::Ghost:    return ac::ENameId::Ghost;
		default:                return ac::ENameId::None;
		}
	}

	EACCollarRead ToBP(ac::ECollarRead R)
	{
		switch (R)
		{
		case ac::ECollarRead::Untouchable: return EACCollarRead::Untouchable;
		case ac::ECollarRead::Useful:      return EACCollarRead::Useful;
		case ac::ECollarRead::Dangerous:   return EACCollarRead::Dangerous;
		case ac::ECollarRead::Known:       return EACCollarRead::Known;
		default:                           return EACCollarRead::Unreadable;
		}
	}

	ac::ReadContext MakeCtx(int32 Chapter, uint8 District, int32 Total, int32 Fought,
		bool bMinistry, bool bKnows)
	{
		ac::ReadContext Ctx;
		Ctx.chapter = Chapter;
		const uint8 Clamped = FMath::Min<uint8>(
			District, static_cast<uint8>(ac::EDistrict::_Count) - 1);
		Ctx.district = bMinistry ? ac::EDistrict::MisfitMinistries
		                         : static_cast<ac::EDistrict>(Clamped);
		Ctx.cornered_total = Total;
		Ctx.cornered_fought = Fought;
		Ctx.inside_ministry = bMinistry;
		Ctx.post_ch6 = Chapter >= 6;
		Ctx.npc_knows_alley = bKnows;
		return Ctx;
	}
}

UACCollarComponent::UACCollarComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

bool UACCollarComponent::TakeName(EACName Name, int32 Chapter)
{
	const ac::ENameId Id = ToCore(Name);
	if (!Names.Take(Id, Chapter))
	{
		return false;
	}
	const bool bSelf = ac::GetNameDef(Id).source == ac::ENameSource::Self;
	OnNameTaken.Broadcast(Name, bSelf);
	return true;
}

void UACCollarComponent::LetNamePass(EACName Name)
{
	Names.LetPass(ToCore(Name));
}

EACNameRemoveResult UACCollarComponent::RemoveName(EACName Name, int32 Chapter)
{
	switch (Names.Remove(ToCore(Name), Chapter))
	{
	case ac::NameSystem::ERemoveResult::Removed:           return EACNameRemoveResult::Removed;
	case ac::NameSystem::ERemoveResult::NotHeld:           return EACNameRemoveResult::NotHeld;
	case ac::NameSystem::ERemoveResult::SelfAppliedLocked: return EACNameRemoveResult::SelfAppliedLocked;
	default:                                               return EACNameRemoveResult::TooEarly;
	}
}

bool UACCollarComponent::HasName(EACName Name) const { return Names.Has(ToCore(Name)); }

TArray<FString> UACCollarComponent::GetEtchedBand() const
{
	TArray<FString> Out;
	for (const std::string& S : Names.EtchedBand())
	{
		Out.Add(FString(UTF8_TO_TCHAR(S.c_str())));
	}
	return Out;
}

int32 UACCollarComponent::GetUnetchedSettings() const { return Names.UnetchedSettings(); }
bool UACCollarComponent::HasAnySelfAppliedName() const { return Names.HasAnySelfApplied(); }

float UACCollarComponent::GetMomentumRetentionBonus() const
{
	return Names.Aggregate().momentum_retention;
}

int32 UACCollarComponent::GetAuthority() const { return Names.Aggregate().authority; }

EACCollarRead UACCollarComponent::PerformRead(int32 Chapter, uint8 District,
	int32 CorneredTotal, int32 CorneredFought, bool bInsideMinistry,
	bool bNpcKnowsAlley) const
{
	return ToBP(Collar.Read(Names, MakeCtx(Chapter, District, CorneredTotal,
		CorneredFought, bInsideMinistry, bNpcKnowsAlley)));
}

int32 UACCollarComponent::GetInformationYield(int32 Chapter, uint8 District,
	int32 CorneredTotal, int32 CorneredFought, bool bInsideMinistry,
	bool bNpcKnowsAlley) const
{
	return Collar.InformationYield(Names, MakeCtx(Chapter, District, CorneredTotal,
		CorneredFought, bInsideMinistry, bNpcKnowsAlley));
}

void UACCollarComponent::ServiceCollar(int32 Chapter) { Collar.Service(Chapter); }
void UACCollarComponent::AddGrime(float Amount) { Collar.AddGrime(Amount); }
float UACCollarComponent::GetGrime() const { return Collar.State().grime; }
bool UACCollarComponent::IsNinthSettingFilled() const { return Collar.State().ninth_filled; }
bool UACCollarComponent::IsCollarWorn() const { return Collar.State().worn; }
