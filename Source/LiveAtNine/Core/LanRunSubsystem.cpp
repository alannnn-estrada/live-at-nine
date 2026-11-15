#include "Core/LanRunSubsystem.h"
#include "Core/LanSettings.h"
#include "Core/RatingCalculator.h"
#include "HAL/FileManager.h"
#include "Math/RandomStream.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Templates/TypeHash.h"

DEFINE_LOG_CATEGORY_STATIC(LogLanRun, Log, All);

namespace
{
	// Identifiers the rules refer to (GAME_DESIGN 6.1 jokers, 9 complications, 12 endings). Not tunables.
	const FName ZoomPopId(TEXT("zoompop"));
	const FName ExpertId(TEXT("expert"));
	const FName CompZoomPop(TEXT("zoompop_required"));
	const FName CompRival(TEXT("rival_steals_clip"));
	const FName CompLockedTone(TEXT("locked_tone"));
	const FName CompFinale(TEXT("finale"));
	const FName EndHero(TEXT("hero"));
	const FName EndMogul(TEXT("mogul"));
	const FName EndDisappointed(TEXT("disappointed"));
	const FName EndPinkSlip(TEXT("pinkslip"));
	const FName EndHonest(TEXT("honest"));

	bool IsJoker(FName Id) { return Id == ZoomPopId || Id == ExpertId; }

	void Shuffle(TArray<FName>& A, FRandomStream& Rng)
	{
		for (int32 i = A.Num() - 1; i > 0; --i)
		{
			A.Swap(i, Rng.RandRange(0, i));
		}
	}

	void ScaleRatings(FBroadcastResult& R, float Mult)
	{
		R.Rating = FMath::Clamp(R.Rating * Mult, 0.f, 100.f);
		for (float& S : R.SegmentRating) { S = FMath::Clamp(S * Mult, 0.f, 100.f); }
		for (float& B : R.BeatRating) { B = FMath::Clamp(B * Mult, 0.f, 100.f); }
	}
}

void LanRunMath::ApplyFinaleRatingWeight(FBroadcastResult& R, float Mult)
{
	ScaleRatings(R, Mult);
}

void LanRunMath::ApplyZoomPopBossMult(FBroadcastResult& R, float Mult)
{
	ScaleRatings(R, Mult);
	R.Delta.Buzz *= Mult;
}

void ULanRunSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	TArray<FString> Errors;
	if (!Tables.LoadFromDataDir(FPaths::ProjectContentDir() / TEXT("_Game/Data"), &Errors))
	{
		for (const FString& E : Errors) { UE_LOG(LogLanRun, Error, TEXT("Data: %s"), *E); }
	}
	ULanSettings::Get()->ApplyAll(); // persisted language (D6) + master volume
}

void ULanRunSubsystem::InitForTest(const FLanTables& InTables)
{
	Tables = InTables;
	bPersist = false; // tests never touch the player's save (SetPersistForTest turns it on)
	bRunActive = false;
	Phase = EDayPhase::Brief;
	Day = 1;
}

int32 ULanRunSubsystem::DaySeed() const
{
	return static_cast<int32>(HashCombineFast(static_cast<uint32>(RunSeed), static_cast<uint32>(Day)));
}

const FLanDayRow* ULanRunSubsystem::DayRow() const
{
	return Tables.Days.IsValidIndex(Day - 1) ? &Tables.Days[Day - 1] : nullptr;
}

FName ULanRunSubsystem::ComplicationKind() const
{
	const FLanDayRow* Row = DayRow();
	return Row ? Row->ComplicationKind : NAME_None;
}

int32 ULanRunSubsystem::GetQuota() const
{
	const FLanDayRow* Row = DayRow();
	return Row ? Row->Quota : 0;
}

FBeatPick ULanRunSubsystem::GetSlot(int32 Slot) const
{
	return SlotInRange(Slot) ? Slots[Slot] : FBeatPick();
}

bool ULanRunSubsystem::IsToneUnlocked(ETone Tone) const
{
	const int32 Idx = static_cast<int32>(Tone);
	return Tables.Tones.IsValidIndex(Idx) && Tables.Tones[Idx].UnlockDay <= Day;
}

FLanEventRow ULanRunSubsystem::GetEventRow(FName EventId) const
{
	if (const FLanEventRow* Row = Tables.FindEvent(EventId))
	{
		return Row->Resolved();
	}
	FLanEventRow Empty;
	Empty.Id = EventId;
	return Empty;
}

bool ULanRunSubsystem::GetContractProgress(float& OutValue, float& OutTarget) const
{
	const FLanContractDef* C = Tables.FindContract(ContractId);
	if (!bRunActive || !C)
	{
		return false;
	}
	OutValue = C->Value(Stats);
	OutTarget = C->Threshold;
	return true;
}

bool ULanRunSubsystem::CanGoLive() const
{
	if (Phase != EDayPhase::Edit)
	{
		return false;
	}
	TSet<FName> Tags;
	for (const FBeatPick& Pick : Slots)
	{
		const FLanEventRow* Row = Pick.EventId.IsNone() ? nullptr : Tables.FindEvent(Pick.EventId);
		if (!Row)
		{
			return false;
		}
		Tags.Append(Row->Tags);
	}
	// Finale: mandatory distinct tags across the three beats
	return ComplicationKind() != CompFinale || Tags.Num() >= FMath::RoundToInt(Tables.FinaleMinTags);
}

FString ULanRunSubsystem::SaveFileOverride;

FString ULanRunSubsystem::SavePath()
{
	return SaveFileOverride.IsEmpty() ? FPaths::ProjectSavedDir() / TEXT("LanProgress.txt") : SaveFileOverride;
}

void ULanRunSubsystem::SaveProgress() const
{
	if (!bPersist || !bRunActive)
	{
		return;
	}
	FString S = TEXT("LAN1\n");
	S += FString::Printf(TEXT("contract=%s\nseed=%d\nday=%d\nstrikes=%d\ncats=%d\nperfect=%d\n"),
		*ContractId.ToString(), RunSeed, Day, Strikes, CatBeatsSoFar, bPerfectWeek ? 1 : 0);
	S += FString::Printf(TEXT("stats=%.4f,%.4f,%.4f,%.4f\n"), Stats.Fear, Stats.Trust, Stats.Catness, Stats.Buzz);
	for (const FLanDayRecord& R : History)
	{
		S += FString::Printf(TEXT("h=%d,%s,%d,%d,%.4f,%d\n"), R.Day, *R.EventId.ToString(), static_cast<int32>(R.Tone), R.Beat, R.Rating, R.bPassed ? 1 : 0);
	}
	FFileHelper::SaveStringToFile(S, *SavePath());
}

void ULanRunSubsystem::ClearSave() const
{
	if (bPersist)
	{
		IFileManager::Get().Delete(*SavePath(), false, true, true);
	}
}

bool ULanRunSubsystem::LoadSaved(FSavedRun& Out) const
{
	FString Text;
	if (!FFileHelper::LoadFileToString(Text, *SavePath()))
	{
		return false;
	}
	TArray<FString> Lines;
	Text.ParseIntoArrayLines(Lines);
	if (Lines.Num() == 0 || Lines[0] != TEXT("LAN1"))
	{
		return false;
	}
	bool bHasContract = false, bHasDay = false, bHasStrikes = false;
	for (const FString& Line : Lines)
	{
		FString Key, Val;
		if (!Line.Split(TEXT("="), &Key, &Val))
		{
			continue;
		}
		if (Key == TEXT("contract")) { Out.Contract = FName(*Val); bHasContract = true; }
		else if (Key == TEXT("seed")) { Out.Seed = FCString::Atoi(*Val); }
		else if (Key == TEXT("day")) { Out.Day = FCString::Atoi(*Val); bHasDay = true; }
		else if (Key == TEXT("strikes")) { Out.Strikes = FCString::Atoi(*Val); bHasStrikes = true; }
		else if (Key == TEXT("cats")) { Out.CatBeats = FCString::Atoi(*Val); }
		else if (Key == TEXT("perfect")) { Out.bPerfect = FCString::Atoi(*Val) != 0; }
		else if (Key == TEXT("stats"))
		{
			TArray<FString> P;
			Val.ParseIntoArray(P, TEXT(","));
			if (P.Num() == 4)
			{
				Out.Stats.Fear = FCString::Atof(*P[0]);
				Out.Stats.Trust = FCString::Atof(*P[1]);
				Out.Stats.Catness = FCString::Atof(*P[2]);
				Out.Stats.Buzz = FCString::Atof(*P[3]);
				Out.Stats.Clamp();
			}
		}
		else if (Key == TEXT("h"))
		{
			TArray<FString> P;
			Val.ParseIntoArray(P, TEXT(","));
			if (P.Num() == 6)
			{
				FLanDayRecord R;
				R.Day = FCString::Atoi(*P[0]);
				R.EventId = FName(*P[1]);
				R.Tone = static_cast<ETone>(FMath::Clamp(FCString::Atoi(*P[2]), 0, LanConst::NumTones - 1));
				R.Beat = FMath::Clamp(FCString::Atoi(*P[3]), 0, LanConst::NumBeats - 1);
				R.Rating = FCString::Atof(*P[4]);
				R.bPassed = FCString::Atoi(*P[5]) != 0;
				Out.History.Add(R);
			}
		}
	}
	return bHasContract && bHasDay && bHasStrikes && Tables.FindContract(Out.Contract) && NumDays() > 0
		&& Out.Day >= 1 && Out.Day <= NumDays() && Out.Strikes > 0;
}

bool ULanRunSubsystem::HasSavedRun() const
{
	FSavedRun Saved;
	return bPersist && LoadSaved(Saved);
}

int32 ULanRunSubsystem::GetSavedDay() const
{
	FSavedRun Saved;
	return (bPersist && LoadSaved(Saved)) ? Saved.Day : 0;
}

bool ULanRunSubsystem::ContinueRun()
{
	FSavedRun Saved;
	if (!bPersist || !LoadSaved(Saved))
	{
		return false;
	}
	ContractId = Saved.Contract;
	RunSeed = Saved.Seed;
	Day = Saved.Day;
	Strikes = Saved.Strikes;
	Stats = Saved.Stats;
	CatBeatsSoFar = Saved.CatBeats;
	bPerfectWeek = Saved.bPerfect;
	History = Saved.History;
	bRunActive = true;
	EndingId = NAME_None;
	ResetDay();
	OnStatsChanged.Broadcast(Stats);
	SetPhase(EDayPhase::Brief);
	return true;
}

void ULanRunSubsystem::AbandonRun()
{
	if (!bRunActive)
	{
		return;
	}
	bRunActive = false; // the file of the day that was started stays: CONTINUE picks it up
	Day = 1;
	Stats = Tables.StartStats;
	ResetDay();
	OnStatsChanged.Broadcast(Stats);
	SetPhase(EDayPhase::Brief);
}

void ULanRunSubsystem::SetPhase(EDayPhase NewPhase)
{
	if (NewPhase == EDayPhase::Brief)
	{
		SaveProgress(); // every day starts from a saved state
	}
	// Re-entrancy: a listener may call back into the API and change phase again. Only the outermost
	// SetPhase fires OnChanged, so a stale outer notify cannot land after an inner transition.
	Phase = NewPhase;
	++PhaseNotifyDepth;
	OnPhaseChanged.Broadcast(Phase);
	--PhaseNotifyDepth;
	if (PhaseNotifyDepth == 0)
	{
		ChangedDelegate.Broadcast();
	}
}

void ULanRunSubsystem::ResetDay()
{
	Clips.Reset();
	Hand.Reset();
	Spice.Reset();
	for (FBeatPick& Pick : Slots) { Pick = FBeatPick(); }
	LockedSlot = INDEX_NONE;
	StolenClip = NAME_None;
	CurrentBeat = 0;
	LastResult = FBroadcastResult();
}

void ULanRunSubsystem::StartRun(FName InContractId)
{
	StartRunSeeded(InContractId, FMath::Rand());
}

void ULanRunSubsystem::StartRunSeeded(FName InContractId, int32 Seed)
{
	if (!Tables.FindContract(InContractId) || NumDays() == 0)
	{
		UE_LOG(LogLanRun, Error, TEXT("StartRun: unknown contract '%s' or no day data"), *InContractId.ToString());
		return;
	}
	ContractId = InContractId;
	RunSeed = Seed;
	Day = 1;
	Strikes = FMath::RoundToInt(Tables.StartStrikes);
	Stats = Tables.StartStats;
	CatBeatsSoFar = 0;
	History.Reset();
	bPerfectWeek = true;
	bRunActive = true;
	EndingId = NAME_None;
	ResetDay();
	OnStatsChanged.Broadcast(Stats);
	SetPhase(EDayPhase::Brief);
}

void ULanRunSubsystem::BeginRecon()
{
	if (Phase == EDayPhase::Brief && bRunActive)
	{
		SetPhase(EDayPhase::Recon);
	}
}

void ULanRunSubsystem::FilmClip(FName EventId)
{
	// D10: argument is the hotspot's EventId. Accept grounded events or today's NewCards set.
	const FLanEventRow* Row = Tables.FindEvent(EventId);
	const FLanDayRow* Today = DayRow();
	const bool bAllowedToday = Today && Today->NewCards.Contains(EventId);
	if (Phase != EDayPhase::Recon || !Row || Clips.Contains(EventId)
		|| Clips.Num() >= FMath::RoundToInt(Tables.MaxClips)
		|| (!Row->bGrounded && !bAllowedToday))
	{
		return;
	}
	Clips.Add(EventId);
	OnClipFilmed.Broadcast(EventId);
	ChangedDelegate.Broadcast();
}

void ULanRunSubsystem::EndRecon()
{
	if (Phase != EDayPhase::Recon)
	{
		return;
	}
	BuildHand();
	SetPhase(EDayPhase::Edit);
}

void ULanRunSubsystem::BuildHand()
{
	FRandomStream Rng(static_cast<int32>(HashCombineFast(static_cast<uint32>(DaySeed()), 0x9E3779B9u)));
	const FName Kind = ComplicationKind();

	// Rival steals one clip (seeded pick)
	if (Kind == CompRival && Clips.Num() > 0)
	{
		StolenClip = Clips[Rng.RandRange(0, Clips.Num() - 1)];
		Clips.Remove(StolenClip);
	}

	// Cards unlocked so far (Days.csv NewCards, cumulative)
	TArray<FName> Unlocked;
	for (int32 d = 0; d < Day && d < Tables.Days.Num(); ++d)
	{
		for (const FName& Id : Tables.Days[d].NewCards)
		{
			if (Tables.FindEvent(Id)) { Unlocked.AddUnique(Id); }
		}
	}

	Hand = Clips;
	Spice.Reset();
	TArray<FName> Dealable, TopUp;
	for (const FName& Id : Unlocked)
	{
		if (IsJoker(Id)) { Spice.Add(Id); }
		else if (Hand.Contains(Id) || Id == StolenClip) { continue; }
		else if (Tables.FindEvent(Id)->bGrounded) { TopUp.Add(Id); }
		else { Dealable.Add(Id); }
	}
	// Chaos cards first; if the day has too few, stock footage (unlocked grounded cards) fills the hand so 3 slots can be filled.
	Shuffle(Dealable, Rng);
	Shuffle(TopUp, Rng);
	const int32 Size = FMath::RoundToInt(Tables.HandSize);
	for (const TArray<FName>* Source : { &Dealable, &TopUp })
	{
		for (const FName& Id : *Source)
		{
			if (Hand.Num() < Size) { Hand.Add(Id); }
		}
	}

	// Locked tone: one random slot is fixed to a random unlocked tone
	if (Kind == CompLockedTone)
	{
		TArray<ETone> Open;
		for (int32 t = 0; t < LanConst::NumTones; ++t)
		{
			if (IsToneUnlocked(static_cast<ETone>(t))) { Open.Add(static_cast<ETone>(t)); }
		}
		LockedSlot = Rng.RandRange(0, LanConst::NumBeats - 1);
		if (Open.Num() > 0) { Slots[LockedSlot].Tone = Open[Rng.RandRange(0, Open.Num() - 1)]; }
	}
}

void ULanRunSubsystem::PlaceCard(int32 Slot, FName EventId)
{
	if (Phase != EDayPhase::Edit || !SlotInRange(Slot))
	{
		return;
	}
	if (!EventId.IsNone() && !Hand.Contains(EventId) && !Spice.Contains(EventId))
	{
		return;
	}
	if (Slots[Slot].EventId == EventId)
	{
		return; // no-op: do not fire OnChanged
	}
	if (!EventId.IsNone())
	{
		for (FBeatPick& Pick : Slots) // a card (and each joker) can be used once per broadcast: placing it again moves it
		{
			if (Pick.EventId == EventId) { Pick.EventId = NAME_None; }
		}
	}
	Slots[Slot].EventId = EventId;
	ChangedDelegate.Broadcast();
}

void ULanRunSubsystem::SetTone(int32 Slot, ETone Tone)
{
	if (Phase != EDayPhase::Edit || !SlotInRange(Slot) || Slot == LockedSlot || !IsToneUnlocked(Tone))
	{
		return;
	}
	if (Slots[Slot].Tone == Tone)
	{
		return; // no-op: do not fire OnChanged
	}
	Slots[Slot].Tone = Tone;
	ChangedDelegate.Broadcast();
}

FBroadcastResult ULanRunSubsystem::ComputeResult(bool bNoise) const
{
	FBroadcastInput In;
	bool bHasZoomPop = false;
	for (int32 i = 0; i < LanConst::NumBeats; ++i)
	{
		In.Beats[i] = Slots[i];
		bHasZoomPop |= Slots[i].EventId == ZoomPopId;
	}
	In.Stats = Stats;
	In.CatBeatsSoFar = CatBeatsSoFar;
	In.DayIndex = Day;
	In.Seed = DaySeed();
	FBroadcastResult R = bNoise ? URatingCalculator::Evaluate(In, Tables) : URatingCalculator::Preview(In, Tables);

	const FName Kind = ComplicationKind();
	if (Kind == CompZoomPop) // boss wants ZoomPop in a beat: bonus if used, penalty if ignored
	{
		LanRunMath::ApplyZoomPopBossMult(R, bHasZoomPop ? Tables.ZoomPopBossBonus : Tables.ZoomPopBossPenalty);
	}
	else if (Kind == CompFinale) // CONTRACTS v1.2: double rating weight before quota; deltas unchanged
	{
		LanRunMath::ApplyFinaleRatingWeight(R, Tables.FinaleDeltaMult);
	}
	// The Debrief shows the rating rounded to a whole number, so the quota check must use the same number
	// (otherwise 22.6 shows as "23" and fails quota 23).
	R.bPassedQuota = FMath::RoundToInt(R.Rating) >= GetQuota();
	return R;
}

void ULanRunSubsystem::GoLive()
{
	if (!CanGoLive())
	{
		return;
	}
	LastResult = ComputeResult(true);
	CurrentBeat = 0;
	SetPhase(EDayPhase::Broadcast);
	PlayBeat(0);
}

void ULanRunSubsystem::PlayBeat(int32 BeatIndex)
{
	OnBroadcastBeat.Broadcast(BeatIndex, GetEventRow(Slots[BeatIndex].EventId), Slots[BeatIndex].Tone);
}

void ULanRunSubsystem::NotifyBeatFinished(int32 BeatIndex)
{
	if (Phase != EDayPhase::Broadcast || BeatIndex != CurrentBeat)
	{
		return;
	}
	++CurrentBeat; // before PlayBeat: a synchronous listener may report the next beat from inside the delegate
	if (CurrentBeat < LanConst::NumBeats)
	{
		PlayBeat(CurrentBeat);
	}
	else
	{
		EnterDebrief();
	}
}

void ULanRunSubsystem::SkipBroadcast()
{
	if (Phase == EDayPhase::Broadcast)
	{
		CurrentBeat = LanConst::NumBeats;
		EnterDebrief();
	}
}

void ULanRunSubsystem::EnterDebrief()
{
	// Stat deltas, then natural drift toward the start values
	Stats.Fear += LastResult.Delta.Fear;
	Stats.Trust += LastResult.Delta.Trust;
	Stats.Catness += LastResult.Delta.Catness;
	Stats.Buzz += LastResult.Delta.Buzz;
	const FLanStats& Start = Tables.StartStats;
	Stats.Fear += (Start.Fear - Stats.Fear) * Tables.DriftRate;
	Stats.Trust += (Start.Trust - Stats.Trust) * Tables.DriftRate;
	Stats.Catness += (Start.Catness - Stats.Catness) * Tables.DriftRate;
	Stats.Buzz += (Start.Buzz - Stats.Buzz) * Tables.DriftRate;
	Stats.Clamp();

	if (!LastResult.bPassedQuota)
	{
		Strikes = FMath::Max(0, Strikes - 1);
		bPerfectWeek = false;
	}
	// Front-page ending: keep the beat that earned the most rating today.
	{
		int32 BestBeat = INDEX_NONE;
		for (int32 i = 0; i < LanConst::NumBeats; ++i)
		{
			if (!Slots[i].EventId.IsNone() && (BestBeat == INDEX_NONE || LastResult.BeatRating[i] > LastResult.BeatRating[BestBeat])) { BestBeat = i; }
		}
		FLanDayRecord Record;
		Record.Day = Day;
		Record.Rating = LastResult.Rating;
		Record.bPassed = LastResult.bPassedQuota;
		if (BestBeat != INDEX_NONE)
		{
			Record.EventId = Slots[BestBeat].EventId;
			Record.Tone = Slots[BestBeat].Tone;
			Record.Beat = BestBeat;
		}
		History.Add(Record);
	}
	for (const FBeatPick& Pick : Slots) // cat decay counts beats aired in earlier days
	{
		const FLanEventRow* Row = Tables.FindEvent(Pick.EventId);
		if (Row && Row->Tags.Contains(LanIds::CatTag)) { ++CatBeatsSoFar; }
	}

	OnStatsChanged.Broadcast(Stats);
	OnDayResult.Broadcast(LastResult);
	SetPhase(EDayPhase::Debrief);
}

void ULanRunSubsystem::NextDay()
{
	if (Phase != EDayPhase::Debrief)
	{
		return;
	}
	if (Strikes <= 0 || Day >= NumDays())
	{
		EnterEnding();
		return;
	}
	++Day;
	ResetDay();
	SetPhase(EDayPhase::Brief);
}

void ULanRunSubsystem::EnterEnding()
{
	const FLanContractDef* Chosen = Tables.FindContract(ContractId);
	const bool bMet = Chosen && Chosen->IsMet(Stats);
	if (Strikes <= 0)
	{
		EndingId = EndPinkSlip;
	}
	else if (bMet)
	{
		EndingId = ContractId == EndHonest ? EndHonest : (Stats.Trust >= Tables.HeroTrustMin ? EndHero : EndMogul);
	}
	else
	{
		// Honest Hour (hidden): Trust target reached although the chosen contract failed
		const FLanContractDef* Honest = Tables.FindContract(EndHonest);
		EndingId = (Honest && Honest->IsMet(Stats)) ? EndHonest : EndDisappointed;
	}
	bRunActive = false;
	ClearSave();
	SetPhase(EDayPhase::Ending);
	OnRunEnded.Broadcast(EndingId);
}
