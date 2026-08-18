#include "ACCampaignSubsystem.h"

namespace
{
	EACEnding ToBP(ac::EEnding E)
	{
		switch (E)
		{
		case ac::EEnding::Fight: return EACEnding::Fight;
		case ac::EEnding::Run:   return EACEnding::Run;
		case ac::EEnding::Stay:  return EACEnding::Stay;
		default:                 return EACEnding::None;
		}
	}
}

void UACCampaignSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
}

void UACCampaignSubsystem::BeginCampaign()
{
	Campaign.Begin();
	OnChapterChanged.Broadcast(Campaign.CurrentChapter());
}

bool UACCampaignSubsystem::AdvanceChapter()
{
	const bool bOk = Campaign.AdvanceChapter();
	if (bOk)
	{
		OnChapterChanged.Broadcast(Campaign.CurrentChapter());
	}
	return bOk;
}

int32 UACCampaignSubsystem::GetCurrentChapter() const { return Campaign.CurrentChapter(); }

FString UACCampaignSubsystem::GetCurrentChapterTitle() const
{
	return FString(UTF8_TO_TCHAR(Campaign.CurrentChapterDef().title));
}

bool UACCampaignSubsystem::IsTraversalEnabled() const
{
	return Campaign.CurrentChapterDef().traversal_enabled;
}

bool UACCampaignSubsystem::IsCombatPossible() const
{
	return Campaign.CurrentChapterDef().combat_possible;
}

bool UACCampaignSubsystem::CanFireNine(int32 EncounterIndex) const
{
	if (EncounterIndex < 0 || EncounterIndex > 2) return false;
	return Campaign.CanFireNine(static_cast<ac::ENineEncounter>(EncounterIndex));
}

FACNineMontage UACCampaignSubsystem::FireNine(int32 EncounterIndex)
{
	FACNineMontage Out;
	if (EncounterIndex < 0 || EncounterIndex > 2) return Out;

	const ac::NineMontage M =
		Campaign.FireNine(static_cast<ac::ENineEncounter>(EncounterIndex));

	Out.bHeldBlack = M.held_black;
	Out.DurationSeconds = M.duration_seconds;
	Out.ClosingLine = FString(UTF8_TO_TCHAR(M.closing_line.c_str()));
	for (const std::string& F : M.frames)
	{
		Out.Frames.Add(FString(UTF8_TO_TCHAR(F.c_str())));
	}
	return Out;
}

bool UACCampaignSubsystem::IsNuraRevealed() const { return Campaign.NuraRevealed(); }
int32 UACCampaignSubsystem::GetScars() const { return Campaign.Scars(); }

EACVoiceRegister UACCampaignSubsystem::GetVoiceRegister() const
{
	switch (Campaign.Voice())
	{
	case ac::EVoiceRegister::Cold:  return EACVoiceRegister::Cold;
	case ac::EVoiceRegister::Level: return EACVoiceRegister::Level;
	default:                        return EACVoiceRegister::Warm;
	}
}

void UACCampaignSubsystem::RecordCorneredResolved(bool bFought, int32 Exchanges,
	uint8 District)
{
	ac::CorneredRecord Rec;
	Rec.chapter = Campaign.CurrentChapter();
	Rec.fought = bFought;
	Rec.exchanges = Exchanges;
	Rec.district = static_cast<ac::EDistrict>(FMath::Min<uint8>(
		District, static_cast<uint8>(ac::EDistrict::_Count) - 1));
	Campaign.OnCorneredResolved(Rec);
}

bool UACCampaignSubsystem::IsAtFinale() const { return Campaign.AtFinale(); }

void UACCampaignSubsystem::FinaleFight()
{
	Campaign.FinaleInputFight();
	const EACEnding E = ToBP(Campaign.Ending());
	if (E != LastBroadcastEnding)
	{
		LastBroadcastEnding = E;
		OnEndingReached.Broadcast(E);
	}
}

void UACCampaignSubsystem::FinaleRun()
{
	Campaign.FinaleInputRun();
	const EACEnding E = ToBP(Campaign.Ending());
	if (E != LastBroadcastEnding)
	{
		LastBroadcastEnding = E;
		OnEndingReached.Broadcast(E);
	}
}

void UACCampaignSubsystem::FinaleTickNoInput(float DeltaTime)
{
	Campaign.FinaleTickNoInput(DeltaTime);
	const EACEnding E = ToBP(Campaign.Ending());
	if (E != LastBroadcastEnding)
	{
		LastBroadcastEnding = E;
		OnEndingReached.Broadcast(E);
	}
}

EACEnding UACCampaignSubsystem::GetEnding() const { return ToBP(Campaign.Ending()); }

FString UACCampaignSubsystem::GetEndingText() const
{
	return FString(UTF8_TO_TCHAR(Campaign.EndingText().c_str()));
}

float UACCampaignSubsystem::GetStayProgressForTelemetryOnly() const
{
	const float Window = Campaign.StayWindowSeconds();
	if (Window <= 0.f) return 0.f;
	return FMath::Clamp(Campaign.StayHeld() / Window, 0.f, 1.f);
}

FString UACCampaignSubsystem::SerializeCampaign() const
{
	return FString(UTF8_TO_TCHAR(Campaign.Serialize().c_str()));
}

bool UACCampaignSubsystem::DeserializeCampaign(const FString& Blob)
{
	return Campaign.Deserialize(TCHAR_TO_UTF8(*Blob));
}

TArray<FString> UACCampaignSubsystem::CheckInvariants() const
{
	TArray<FString> Out;
	for (const std::string& V : Campaign.CheckInvariants().violations)
	{
		Out.Add(FString(UTF8_TO_TCHAR(V.c_str())));
	}
	return Out;
}
