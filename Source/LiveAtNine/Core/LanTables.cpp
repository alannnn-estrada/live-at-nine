#include "Core/LanTables.h"
#include "Core/LanCsv.h"
#include "Engine/Texture2D.h"
#include "Misc/FileHelper.h"

namespace
{
	void AddError(TArray<FString>* Errors, const FString& Msg)
	{
		if (Errors)
		{
			Errors->Add(Msg);
		}
	}

	void EnsureShape(FLanTables& T)
	{
		if (T.Tones.Num() != LanConst::NumTones) { T.Tones.SetNum(LanConst::NumTones); }
		if (T.Segments.Num() != LanConst::NumSegments) { T.Segments.SetNum(LanConst::NumSegments); }
	}

	void PutEvent(FLanTables& T, FName RowName, FLanEventRow Row)
	{
		Row.Id = RowName; // Id is the row name, not a CSV column
		T.Events.Add(RowName, MoveTemp(Row));
	}

	void PutTone(FLanTables& T, const FLanToneRow& Row)
	{
		EnsureShape(T);
		T.Tones[(int32)Row.Tone] = Row;
	}

	void PutSegment(FLanTables& T, const FLanSegmentRow& Row, FName RowName, TArray<FString>* Errors)
	{
		EnsureShape(T);
		if (Row.Index < 0 || Row.Index >= LanConst::NumSegments)
		{
			AddError(Errors, FString::Printf(TEXT("Segments: row '%s' has bad Index %d"), *RowName.ToString(), Row.Index));
			return;
		}
		T.Segments[Row.Index] = Row;
	}

	void PutDay(FLanTables& T, const FLanDayRow& Row, FName RowName, TArray<FString>* Errors)
	{
		if (Row.Day < 1 || Row.Day > 64)
		{
			AddError(Errors, FString::Printf(TEXT("Days: row '%s' has bad Day %d"), *RowName.ToString(), Row.Day));
			return;
		}
		if (T.Days.Num() < Row.Day) { T.Days.SetNum(Row.Day); }
		T.Days[Row.Day - 1] = Row;
	}

	bool IsOptionalTuningKey(const FName Key)
	{
		static const TCHAR* Optional[] = { TEXT("IntroSeconds"), TEXT("StudioOpenSeconds"), TEXT("StudioOutroSeconds"),
			TEXT("StreetInterviewSeconds"), TEXT("ExpertHoldSeconds") };
		for (const TCHAR* K : Optional) { if (Key == FName(K)) { return true; } }
		return false;
	}

	void ApplyTuning(FLanTables& T, const TMap<FName, float>& Values, TArray<FString>* Errors)
	{
		TSet<FName> Used;
		for (const TPair<FName, float*>& Slot : T.BuildTuningSlots())
		{
			if (const float* V = Values.Find(Slot.Key))
			{
				*Slot.Value = *V;
				Used.Add(Slot.Key);
			}
			else if (!IsOptionalTuningKey(Slot.Key)) // optional keys keep their member default
			{
				AddError(Errors, FString::Printf(TEXT("Tuning: missing key '%s'"), *Slot.Key.ToString()));
			}
		}
		for (const TPair<FName, float>& P : Values)
		{
			if (!Used.Contains(P.Key))
			{
				AddError(Errors, FString::Printf(TEXT("Tuning: unknown key '%s'"), *P.Key.ToString()));
			}
		}
	}
}

bool FLanTables::AddContract(FName Id, const FString& StatName, float Threshold, bool bHidden, TArray<FString>* OutErrors)
{
	static const TCHAR* StatNames[] = { TEXT("Fear"), TEXT("Trust"), TEXT("Catness"), TEXT("Buzz") };
	FLanContractDef C;
	C.Id = Id;
	C.Stat = INDEX_NONE;
	const FString Trimmed = StatName.TrimStartAndEnd();
	for (int32 i = 0; i < 4; ++i)
	{
		if (Trimmed.Equals(StatNames[i], ESearchCase::IgnoreCase)) { C.Stat = i; }
	}
	if (C.Stat == INDEX_NONE)
	{
		AddError(OutErrors, FString::Printf(TEXT("Contracts: row '%s' bad Stat '%s'"), *Id.ToString(), *Trimmed));
		return false;
	}
	C.Threshold = Threshold;
	C.bHidden = bHidden;
	Contracts.Add(C);
	return true;
}

TArray<TPair<FName, float*>> FLanTables::BuildTuningSlots()
{
	TArray<TPair<FName, float*>> S;
	auto Add = [&S](const TCHAR* Key, float& Dst) { S.Emplace(FName(Key), &Dst); };
	Add(TEXT("Normalizer"), Normalizer);
	Add(TEXT("CatDecayBase"), CatDecayBase);
	Add(TEXT("CatDecayMin"), CatDecayMin);
	Add(TEXT("ComboUp"), ComboUp);
	Add(TEXT("ComboEqual"), ComboEqual);
	Add(TEXT("ComboDown"), ComboDown);
	Add(TEXT("RepeatSame"), RepeatSame);
	Add(TEXT("RepeatSharedTag"), RepeatSharedTag);
	Add(TEXT("TruthBase"), TruthBase);
	Add(TEXT("TruthSlope"), TruthSlope);
	Add(TEXT("NoiseMax"), NoiseMax);
	Add(TEXT("FearStatMult"), FearStatMult);
	Add(TEXT("TrustNeutralTruth"), TrustNeutralTruth);
	Add(TEXT("TrustPerTruth"), TrustPerTruth);
	Add(TEXT("CatBeatBase"), CatBeatBase);
	Add(TEXT("CatCuteBonus"), CatCuteBonus);
	Add(TEXT("BuzzPerZoomPop"), BuzzPerZoomPop);
	Add(TEXT("BuzzRefRating"), BuzzRefRating);
	Add(TEXT("DriftRate"), DriftRate);
	Add(TEXT("StartFear"), StartStats.Fear);
	Add(TEXT("StartTrust"), StartStats.Trust);
	Add(TEXT("StartCatness"), StartStats.Catness);
	Add(TEXT("StartBuzz"), StartStats.Buzz);
	Add(TEXT("CityFearHigh_Threshold"), FearHigh.Threshold);
	Add(TEXT("CityFearHigh_Families"), FearHigh.WeightDelta[LanSegment::Families]);
	Add(TEXT("CityFearHigh_Skeptics"), FearHigh.WeightDelta[LanSegment::Skeptics]);
	Add(TEXT("CityFearHigh_Thrill"), FearHigh.WeightDelta[LanSegment::Thrill]);
	Add(TEXT("CityTrustLow_Threshold"), TrustLow.Threshold);
	Add(TEXT("CityTrustLow_Families"), TrustLow.WeightDelta[LanSegment::Families]);
	Add(TEXT("CityTrustLow_Skeptics"), TrustLow.WeightDelta[LanSegment::Skeptics]);
	Add(TEXT("CityTrustLow_Thrill"), TrustLow.WeightDelta[LanSegment::Thrill]);
	Add(TEXT("HandSize"), HandSize);
	Add(TEXT("MaxClips"), MaxClips);
	Add(TEXT("StartStrikes"), StartStrikes);
	Add(TEXT("ZoomPopBossBonus"), ZoomPopBossBonus);
	Add(TEXT("ZoomPopBossPenalty"), ZoomPopBossPenalty);
	Add(TEXT("FinaleDeltaMult"), FinaleDeltaMult);
	Add(TEXT("FinaleMinTags"), FinaleMinTags);
	Add(TEXT("HeroTrustMin"), HeroTrustMin);
	Add(TEXT("IntroSeconds"), IntroSeconds);
	Add(TEXT("StudioOpenSeconds"), StudioOpenSeconds);
	Add(TEXT("StudioOutroSeconds"), StudioOutroSeconds);
	Add(TEXT("StreetInterviewSeconds"), StreetInterviewSeconds);
	Add(TEXT("ExpertHoldSeconds"), ExpertHoldSeconds);
	return S;
}

bool FLanTables::Validate(TArray<FString>* OutErrors) const
{
	bool bOk = true;
	auto Fail = [&](const FString& Msg) { bOk = false; AddError(OutErrors, Msg); };

	if (Events.Num() == 0) { Fail(TEXT("No events")); }
	if (Tones.Num() != LanConst::NumTones) { Fail(TEXT("Tones: need 4 rows")); }
	else for (int32 i = 0; i < Tones.Num(); ++i)
	{
		if (Tones[i].DisplayName.IsEmpty()) { Fail(FString::Printf(TEXT("Tones: tone %d missing"), i)); }
	}
	if (Segments.Num() != LanConst::NumSegments) { Fail(TEXT("Segments: need 3 rows")); }
	else for (int32 i = 0; i < Segments.Num(); ++i)
	{
		if (Segments[i].Weight <= 0.f) { Fail(FString::Printf(TEXT("Segments: segment %d missing"), i)); }
	}
	if (Days.Num() == 0) { Fail(TEXT("No days")); }
	if (Normalizer <= 0.f) { Fail(TEXT("Tuning: Normalizer must be > 0")); }
	return bOk;
}

bool FLanTables::LoadFromCsvStrings(const FString& EventsCsv, const FString& TonesCsv, const FString& SegmentsCsv,
	const FString& DaysCsv, const FString& TuningCsv, TArray<FString>* OutErrors, const FString& ContractsCsv)
{
	*this = FLanTables();
	EnsureShape(*this);

	LanCsv::FTable Tab;

	if (!LanCsv::Parse(EventsCsv, Tab)) { AddError(OutErrors, TEXT("Events: empty csv")); }
	for (int32 R = 0; R < Tab.Rows.Num(); ++R)
	{
		FLanEventRow Row;
		Row.Name = FText::FromString(Tab.Get(R, TEXT("Name")));
		Row.Intensity = LanCsv::ToInt(Tab.Get(R, TEXT("Intensity")), 1);
		Row.Truth = LanCsv::ToInt(Tab.Get(R, TEXT("Truth")));
		Row.Tags = LanCsv::ToNameArray(Tab.Get(R, TEXT("Tags")));
		if (!LanCsv::ToEnum(Tab.Get(R, TEXT("Pattern")), Row.Pattern))
		{
			AddError(OutErrors, FString::Printf(TEXT("Events: row '%s' bad Pattern"), *Tab.RowName(R).ToString()));
		}
		Row.Mesh = FName(*Tab.Get(R, TEXT("Mesh")));
		Row.Count = LanCsv::ToInt(Tab.Get(R, TEXT("Count")), 1);
		Row.Radius = LanCsv::ToFloat(Tab.Get(R, TEXT("Radius")));
		Row.Speed = LanCsv::ToFloat(Tab.Get(R, TEXT("Speed")), 1.f);
		Row.Duration = LanCsv::ToFloat(Tab.Get(R, TEXT("Duration")), 8.f);
		Row.ShakeAmount = LanCsv::ToFloat(Tab.Get(R, TEXT("ShakeAmount")));
		Row.District = FName(*Tab.Get(R, TEXT("District")));
		Row.Sfx = FName(*Tab.Get(R, TEXT("Sfx")));
		Row.bGrounded = LanCsv::ToBool(Tab.Get(R, TEXT("bGrounded")));
		Row.FactLine = FText::FromString(Tab.Get(R, TEXT("FactLine")));
		Row.AnchorLine = FText::FromString(Tab.Get(R, TEXT("AnchorLine")));
		const FString IconPath = Tab.Get(R, TEXT("Icon"));
		if (!IconPath.IsEmpty()) { Row.Icon = TSoftObjectPtr<UTexture2D>(FSoftObjectPath(IconPath)); }
		PutEvent(*this, Tab.RowName(R), MoveTemp(Row));
	}

	if (!LanCsv::Parse(TonesCsv, Tab)) { AddError(OutErrors, TEXT("Tones: empty csv")); }
	for (int32 R = 0; R < Tab.Rows.Num(); ++R)
	{
		FLanToneRow Row;
		if (!LanCsv::ToEnum(Tab.Get(R, TEXT("Tone")), Row.Tone))
		{
			AddError(OutErrors, FString::Printf(TEXT("Tones: row '%s' bad Tone"), *Tab.RowName(R).ToString()));
			continue;
		}
		Row.DisplayName = FText::FromString(Tab.Get(R, TEXT("DisplayName")));
		Row.UnlockDay = LanCsv::ToInt(Tab.Get(R, TEXT("UnlockDay")), 1);
		Row.ColorHex = Tab.Get(R, TEXT("ColorHex"));
		Row.FearGain = LanCsv::ToFloat(Tab.Get(R, TEXT("FearGain")));
		PutTone(*this, Row);
	}

	if (!LanCsv::Parse(SegmentsCsv, Tab)) { AddError(OutErrors, TEXT("Segments: empty csv")); }
	for (int32 R = 0; R < Tab.Rows.Num(); ++R)
	{
		FLanSegmentRow Row;
		Row.Index = LanCsv::ToInt(Tab.Get(R, TEXT("Index")), -1);
		Row.DisplayName = FText::FromString(Tab.Get(R, TEXT("DisplayName")));
		Row.Weight = LanCsv::ToFloat(Tab.Get(R, TEXT("Weight")));
		Row.AffFear = LanCsv::ToFloat(Tab.Get(R, TEXT("AffFear")), 1.f);
		Row.AffCute = LanCsv::ToFloat(Tab.Get(R, TEXT("AffCute")), 1.f);
		Row.AffOutrage = LanCsv::ToFloat(Tab.Get(R, TEXT("AffOutrage")), 1.f);
		Row.AffHumor = LanCsv::ToFloat(Tab.Get(R, TEXT("AffHumor")), 1.f);
		Row.bTruthFactor = LanCsv::ToBool(Tab.Get(R, TEXT("bTruthFactor")));
		PutSegment(*this, Row, Tab.RowName(R), OutErrors);
	}

	if (!LanCsv::Parse(DaysCsv, Tab)) { AddError(OutErrors, TEXT("Days: empty csv")); }
	for (int32 R = 0; R < Tab.Rows.Num(); ++R)
	{
		FLanDayRow Row;
		Row.Day = LanCsv::ToInt(Tab.Get(R, TEXT("Day")), -1);
		Row.Story = FText::FromString(Tab.Get(R, TEXT("Story")));
		Row.Quota = LanCsv::ToInt(Tab.Get(R, TEXT("Quota")));
		Row.Brief = FText::FromString(Tab.Get(R, TEXT("Brief")));
		Row.Complication = FText::FromString(Tab.Get(R, TEXT("Complication")));
		Row.ComplicationKind = FName(*Tab.Get(R, TEXT("ComplicationKind")));
		Row.NewCards = LanCsv::ToNameArray(Tab.Get(R, TEXT("NewCards")));
		PutDay(*this, Row, Tab.RowName(R), OutErrors);
	}

	if (!LanCsv::Parse(TuningCsv, Tab)) { AddError(OutErrors, TEXT("Tuning: empty csv")); }
	TMap<FName, float> Tuning;
	for (int32 R = 0; R < Tab.Rows.Num(); ++R)
	{
		Tuning.Add(Tab.RowName(R), LanCsv::ToFloat(Tab.Get(R, TEXT("Value"))));
	}
	ApplyTuning(*this, Tuning, OutErrors);

	if (!ContractsCsv.IsEmpty() && LanCsv::Parse(ContractsCsv, Tab))
	{
		for (int32 R = 0; R < Tab.Rows.Num(); ++R)
		{
			AddContract(Tab.RowName(R), Tab.Get(R, TEXT("Stat")), LanCsv::ToFloat(Tab.Get(R, TEXT("Threshold"))),
				LanCsv::ToBool(Tab.Get(R, TEXT("bHidden"))), OutErrors);
		}
	}

	return Validate(OutErrors) && (!OutErrors || OutErrors->Num() == 0);
}

bool FLanTables::LoadFromDataDir(const FString& Dir, TArray<FString>* OutErrors)
{
	auto Read = [&](const TCHAR* File)
	{
		FString Text;
		if (!FFileHelper::LoadFileToString(Text, *(Dir / File)))
		{
			AddError(OutErrors, FString::Printf(TEXT("Cannot read %s/%s"), *Dir, File));
		}
		return Text;
	};
	return LoadFromCsvStrings(Read(TEXT("Events.csv")), Read(TEXT("Tones.csv")), Read(TEXT("Segments.csv")),
		Read(TEXT("Days.csv")), Read(TEXT("Tuning.csv")), OutErrors, Read(TEXT("Contracts.csv")));
}

bool FLanTables::LoadFromDataTables(const UDataTable* EventsDT, const UDataTable* TonesDT, const UDataTable* SegmentsDT,
	const UDataTable* DaysDT, const UDataTable* TuningDT, TArray<FString>* OutErrors, const UDataTable* ContractsDT)
{
	*this = FLanTables();
	EnsureShape(*this);

	if (!EventsDT || !TonesDT || !SegmentsDT || !DaysDT || !TuningDT)
	{
		AddError(OutErrors, TEXT("LoadFromDataTables: null table"));
		return false;
	}
	const TCHAR* Ctx = TEXT("FLanTables");

	EventsDT->ForeachRow<FLanEventRow>(Ctx, [&](const FName& Key, const FLanEventRow& Row) { PutEvent(*this, Key, Row); });
	TonesDT->ForeachRow<FLanToneRow>(Ctx, [&](const FName&, const FLanToneRow& Row) { PutTone(*this, Row); });
	SegmentsDT->ForeachRow<FLanSegmentRow>(Ctx, [&](const FName& Key, const FLanSegmentRow& Row) { PutSegment(*this, Row, Key, OutErrors); });
	DaysDT->ForeachRow<FLanDayRow>(Ctx, [&](const FName& Key, const FLanDayRow& Row) { PutDay(*this, Row, Key, OutErrors); });
	TMap<FName, float> Tuning;
	TuningDT->ForeachRow<FLanTuningRow>(Ctx, [&](const FName& Key, const FLanTuningRow& Row) { Tuning.Add(Key, Row.Value); });
	ApplyTuning(*this, Tuning, OutErrors);
	if (ContractsDT)
	{
		ContractsDT->ForeachRow<FLanContractRow>(Ctx, [&](const FName& Key, const FLanContractRow& Row)
		{
			AddContract(Key, Row.Stat, Row.Threshold, Row.bHidden, OutErrors);
		});
	}

	return Validate(OutErrors) && (!OutErrors || OutErrors->Num() == 0);
}

FLanTables FLanTables::MakeDefault()
{
	FLanTables T;
	T.Normalizer = 26.f;
	T.CatDecayBase = 0.85f;
	T.CatDecayMin = 0.5f;
	T.ComboUp = 1.25f;
	T.ComboEqual = 1.0f;
	T.ComboDown = 0.8f;
	T.RepeatSame = 0.5f;
	T.RepeatSharedTag = 0.85f;
	T.TruthBase = 0.4f;
	T.TruthSlope = 0.2f;
	T.NoiseMax = 0.08f;
	T.FearStatMult = 0.8f;
	T.TrustNeutralTruth = 1.5f;
	T.TrustPerTruth = 4.f;
	T.CatBeatBase = 3.f;
	T.CatCuteBonus = 8.f;
	T.BuzzPerZoomPop = 12.f;
	T.BuzzRefRating = 50.f;
	T.DriftRate = 0.05f;
	T.StartStats.Fear = 20.f; T.StartStats.Trust = 70.f; T.StartStats.Catness = 10.f; T.StartStats.Buzz = 0.f;
	T.FearHigh.Threshold = 60.f;
	T.FearHigh.WeightDelta[LanSegment::Families] = -0.10f;
	T.FearHigh.WeightDelta[LanSegment::Thrill] = 0.10f;
	T.TrustLow.Threshold = 30.f;
	T.TrustLow.WeightDelta[LanSegment::Skeptics] = -0.10f;
	T.TrustLow.WeightDelta[LanSegment::Thrill] = 0.10f;
	T.HandSize = 5.f;
	T.MaxClips = 3.f;
	T.StartStrikes = 3.f;
	T.ZoomPopBossBonus = 1.2f;
	T.ZoomPopBossPenalty = 0.7f;
	T.FinaleDeltaMult = 2.f;
	T.FinaleMinTags = 3.f;
	T.HeroTrustMin = 50.f;

	EnsureShape(T);
	auto Tone = [&T](ETone Id, const TCHAR* Key, int32 Unlock, float FearGain)
	{
		FLanToneRow R;
		R.Tone = Id; R.DisplayName = FText::FromString(Key); R.UnlockDay = Unlock; R.FearGain = FearGain;
		PutTone(T, R);
	};
	Tone(ETone::Fear, TEXT("tone.fear.name"), 1, 1.5f);
	Tone(ETone::Cute, TEXT("tone.cute.name"), 1, 0.2f);
	Tone(ETone::Outrage, TEXT("tone.outrage.name"), 3, 1.0f);
	Tone(ETone::Humor, TEXT("tone.humor.name"), 2, 0.2f);

	// Humor affinity for Thrill-seekers is unspecified in GAME_DESIGN 6.3: neutral 1.0.
	auto Seg = [&T](int32 Idx, const TCHAR* Key, float W, float Fear, float Cute, float Outrage, float Humor, bool bTruth)
	{
		FLanSegmentRow R;
		R.Index = Idx; R.DisplayName = FText::FromString(Key); R.Weight = W;
		R.AffFear = Fear; R.AffCute = Cute; R.AffOutrage = Outrage; R.AffHumor = Humor; R.bTruthFactor = bTruth;
		PutSegment(T, R, FName(Key), nullptr);
	};
	Seg(LanSegment::Families, TEXT("segment.families.name"), 0.40f, 0.2f, 1.5f, 0.5f, 1.2f, false);
	Seg(LanSegment::Skeptics, TEXT("segment.skeptics.name"), 0.30f, 0.5f, 0.8f, 0.6f, 1.0f, true);
	Seg(LanSegment::Thrill, TEXT("segment.thrill.name"), 0.30f, 1.5f, 0.4f, 1.3f, 1.0f, false);

	auto Ev = [&T](const TCHAR* Id, int32 I, int32 Truth, const TCHAR* Tags, EEventPattern Pattern, bool bGrounded)
	{
		FLanEventRow R;
		R.Name = FText::FromString(FString::Printf(TEXT("event.%s.name"), Id));
		R.Intensity = I; R.Truth = Truth; R.Tags = LanCsv::ToNameArray(Tags); R.Pattern = Pattern; R.bGrounded = bGrounded;
		PutEvent(T, FName(Id), R);
	};
	Ev(TEXT("rain"), 1, 3, TEXT("weather"), EEventPattern::Fall, true);
	Ev(TEXT("traffic"), 1, 3, TEXT("crowd"), EEventPattern::March, true);
	Ev(TEXT("crowd"), 1, 3, TEXT("crowd"), EEventPattern::March, true);
	Ev(TEXT("blackout"), 2, 2, TEXT("tech"), EEventPattern::Flicker, true);
	Ev(TEXT("flood"), 2, 3, TEXT("weather"), EEventPattern::Rise, true);
	Ev(TEXT("cat"), 1, 2, TEXT("cat"), EEventPattern::Pop, true);
	Ev(TEXT("catparade"), 3, 1, TEXT("cat,crowd"), EEventPattern::March, false);
	Ev(TEXT("pigeons"), 3, 1, TEXT("animal"), EEventPattern::Swirl, false);
	Ev(TEXT("hurricane"), 4, 1, TEXT("weather"), EEventPattern::Swirl, false);
	Ev(TEXT("fishrain"), 4, 0, TEXT("weather,animal"), EEventPattern::Fall, false);
	Ev(TEXT("sinkhole"), 4, 1, TEXT("tech"), EEventPattern::Stomp, false);
	Ev(TEXT("flying"), 5, 0, TEXT("weather"), EEventPattern::Swirl, false);
	Ev(TEXT("ufo"), 5, 0, TEXT("tech"), EEventPattern::Beam, false);
	Ev(TEXT("giantcat"), 5, 0, TEXT("cat"), EEventPattern::Stomp, false);
	Ev(TEXT("zoompop"), 2, 1, TEXT("product"), EEventPattern::Pop, false);
	Ev(TEXT("expert"), 1, 3, TEXT("talk"), EEventPattern::Pop, false);

	// Same quotas as Days.csv (T14 balance pass; GAME_DESIGN 9 had 30/35/40/45/50/55/60). Normalizer stays 26 here
	// (the hand-computed rating tests depend on it); only the shipped Tuning.csv uses the balanced value.
	struct FDayDef { int32 Quota; const TCHAR* Kind; const TCHAR* Cards; };
	const FDayDef DayDefs[] = {
		{ 23, TEXT("none"), TEXT("rain,cat,hurricane") },
		{ 32, TEXT("none"), TEXT("traffic,pigeons") },
		{ 36, TEXT("none"), TEXT("blackout,fishrain,catparade") },
		{ 38, TEXT("zoompop_required"), TEXT("zoompop") },
		{ 44, TEXT("rival_steals_clip"), TEXT("ufo,sinkhole") },
		{ 48, TEXT("locked_tone"), TEXT("giantcat,expert") },
		{ 85, TEXT("finale"), TEXT("flying") },
	};
	T.Days.SetNum(UE_ARRAY_COUNT(DayDefs));
	for (int32 i = 0; i < T.Days.Num(); ++i)
	{
		T.Days[i].Day = i + 1;
		T.Days[i].Quota = DayDefs[i].Quota;
		T.Days[i].ComplicationKind = FName(DayDefs[i].Kind);
		T.Days[i].NewCards = LanCsv::ToNameArray(DayDefs[i].Cards);
	}

	auto Contract = [&T](const TCHAR* Id, int32 Stat, float Threshold, bool bHidden)
	{
		FLanContractDef C;
		C.Id = FName(Id); C.Stat = Stat; C.Threshold = Threshold; C.bHidden = bHidden;
		T.Contracts.Add(C);
	};
	Contract(TEXT("zoompop"), 3, 70.f, false);
	Contract(TEXT("cats"), 2, 80.f, false);
	Contract(TEXT("panic"), 0, 80.f, false);
	Contract(TEXT("honest"), 1, 85.f, true);
	return T;
}
