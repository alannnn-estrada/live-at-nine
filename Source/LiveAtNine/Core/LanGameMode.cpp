#include "Core/LanGameMode.h"

#include "Audio/LanAudioSubsystem.h"
#include "Algo/Count.h"
#include "Core/LanBroadcastStage.h"
#include "World/LanStudio.h"
#include "Core/LanRunSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "UI/LanUiManager.h"
#include "UI/LanUiPreview.h"
#include "World/LanCityMood.h"
#include "World/LanEventPlayer.h"
#include "World/LanHotspot.h"
#include "World/LanReconPawn.h"

DEFINE_LOG_CATEGORY_STATIC(LogLanGameMode, Log, All);

ALanGameMode::ALanGameMode()
{
	DefaultPawnClass = ALanReconPawn::StaticClass();
	PlayerControllerClass = ALanReconPlayerController::StaticClass();
}

void ALanGameMode::StartPlay()
{
	Super::StartPlay();

	UGameInstance* GI = GetGameInstance();
	UWorld* World = GetWorld();
	if (!GI || !World)
	{
		UE_LOG(LogLanGameMode, Error, TEXT("ALanGameMode::StartPlay: missing GameInstance or World"));
		return;
	}

	RunSubsystem = GI->GetSubsystem<ULanRunSubsystem>();
	UiManager = GI->GetSubsystem<ULanUiManager>();
	if (!RunSubsystem || !UiManager)
	{
		UE_LOG(LogLanGameMode, Error,
			TEXT("ALanGameMode::StartPlay: need ULanRunSubsystem (%s) and ULanUiManager (%s)"),
			RunSubsystem ? TEXT("ok") : TEXT("missing"),
			UiManager ? TEXT("ok") : TEXT("missing"));
		return;
	}

	UiManager->SetView(RunSubsystem);
	UiManager->ShowTitle();
	if (ULanAudioSubsystem* Audio = GI->GetSubsystem<ULanAudioSubsystem>())
	{
		Audio->PlaySfx(ELanSfx::JingleTitle);
	}

	// Engine warnings (e.g. the mobile sky light notice) are drawn over the game in Development builds; players must never see them.
	if (GEngine)
	{
		GEngine->bEnableOnScreenDebugMessages = false;
	}

	if (APlayerController* PC = World->GetFirstPlayerController())
	{
		PC->bShowMouseCursor = true;
		PC->bEnableClickEvents = true;
		PC->bEnableMouseOverEvents = true;
		FInputModeGameAndUI InputMode;
		InputMode.SetHideCursorDuringCapture(false);
		PC->SetInputMode(InputMode);
	}

	WireWorld(RunSubsystem);

#if !UE_BUILD_SHIPPING
	// Screenshot tours for QA: `-LanTour=rain,cat,... -LanTourSeconds=12` plays those events one after another.
	FString TourArg;
	if (FParse::Value(FCommandLine::Get(), TEXT("LanTour="), TourArg, false))
	{
		float TourSeconds = 12.0f;
		FParse::Value(FCommandLine::Get(), TEXT("LanTourSeconds="), TourSeconds);
		LanEventTour(TourArg, TourSeconds);
	}
	// QA: `-LanPreview=6` opens screen number 6 of ELanUiScreen (Debrief) with canned data; 7 = the front-page ending.
	int32 PreviewScreen = INDEX_NONE;
	if (FParse::Value(FCommandLine::Get(), TEXT("LanPreview="), PreviewScreen) && PreviewScreen >= 0 && PreviewScreen < static_cast<int32>(ELanUiScreen::Back))
	{
		if (ALanUiPreviewActor* Preview = GetWorld()->SpawnActor<ALanUiPreviewActor>())
		{
			Preview->ShowScreen(static_cast<ELanUiScreen>(PreviewScreen));
		}
	}
	// QA: `-LanShotAt=30,36 -LanShotName=hurricane -LanShotDir=<folder>` takes in-engine 1920x1080 HighResShots of the game viewport only
	// (no desktop, no window chrome) at those seconds after start, then quits.
	FString ShotTimes;
	if (FParse::Value(FCommandLine::Get(), TEXT("LanShotAt="), ShotTimes, false))
	{
		FString ShotName(TEXT("shot"));
		FString ShotDir(FPaths::ProjectSavedDir() / TEXT("Screenshots"));
		FParse::Value(FCommandLine::Get(), TEXT("LanShotName="), ShotName);
		FParse::Value(FCommandLine::Get(), TEXT("LanShotDir="), ShotDir);
		TArray<FString> Parts;
		ShotTimes.ParseIntoArray(Parts, TEXT(","));
		float LastAt = 0.0f;
		for (int32 Index = 0; Index < Parts.Num(); ++Index)
		{
			const float At = FCString::Atof(*Parts[Index]);
			LastAt = FMath::Max(LastAt, At);
			FTimerHandle Handle;
			GetWorldTimerManager().SetTimer(Handle, FTimerDelegate::CreateWeakLambda(this, [this, ShotName, ShotDir, Index]()
			{
				if (APlayerController* ShotPC = GetWorld()->GetFirstPlayerController())
				{
					// -LanShotUI: a plain viewport shot WITH the UI (saved under Saved/Screenshots, run fullscreen at 1920x1080);
					// otherwise a 1920x1080 HighResShot of the scene only.
					ShotPC->ConsoleCommand(FParse::Param(FCommandLine::Get(), TEXT("LanShotUI"))
						? FString(TEXT("Shot ShowUI"))
						: FString::Printf(TEXT("HighResShot 1920x1080 filename=\"%s/%s_%d.png\""), *ShotDir, *ShotName, Index));
				}
			}), FMath::Max(At, 0.1f), false);
		}
		FTimerHandle QuitHandle;
		GetWorldTimerManager().SetTimer(QuitHandle, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			if (APlayerController* QuitPC = GetWorld()->GetFirstPlayerController())
			{
				QuitPC->ConsoleCommand(TEXT("quit"));
			}
		}), LastAt + 6.0f, false);
	}
#endif
}

void ALanGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Unwire();
	if (IsValid(UiManager))
	{
		UiManager->SetView(nullptr);
	}
	UiManager = nullptr;
	RunSubsystem = nullptr;
	Super::EndPlay(EndPlayReason);
}

void ALanGameMode::WireWorld(ULanRunSubsystem* Run)
{
	UWorld* World = GetWorld();
	if (!World || !Run)
	{
		return;
	}

	Hotspots.Reset();
	for (TActorIterator<ALanHotspot> It(World); It; ++It)
	{
		ALanHotspot* Hotspot = *It;
		if (!Hotspot)
		{
			continue;
		}
		Hotspots.Add(Hotspot);
		// D10: OnHotspotClicked broadcasts EventId; FilmClip takes that EventId.
		Hotspot->OnHotspotClicked.BindUObject(this, &ALanGameMode::HandleHotspotClicked);
	}

	ClipFilmedHandle = Run->OnClipFilmed.AddUObject(this, &ALanGameMode::HandleClipFilmed);
	PhaseChangedHandle = Run->OnPhaseChanged.AddUObject(this, &ALanGameMode::HandlePhaseChanged);

	// Optional: first ALanCityMood in the level mirrors run stats (CONTRACTS BeatPlayback).
	CityMood = nullptr;
	for (TActorIterator<ALanCityMood> It(World); It; ++It)
	{
		CityMood = *It;
		break;
	}
	if (CityMood)
	{
		StatsChangedHandle = Run->OnStatsChanged.AddUObject(this, &ALanGameMode::HandleStatsChanged);
		HandleStatsChanged(Run->GetStats());
	}

	EventPlayer = nullptr;
	for (TActorIterator<ALanEventPlayer> It(World); It; ++It)
	{
		EventPlayer = *It;
		break;
	}

	if (!EventPlayer)
	{
		UE_LOG(LogLanGameMode, Error,
			TEXT("ALanGameMode::StartPlay: no ALanEventPlayer in the level; Broadcast beats will not play. Place one ALanEventPlayer actor."));
		return;
	}

	BeatFinishedHandle = EventPlayer->OnBeatFinished.AddUObject(this, &ALanGameMode::HandleBeatFinished);
	BroadcastBeatHandle = Run->OnBroadcastBeat.AddUObject(this, &ALanGameMode::HandleBroadcastBeat);
}

void ALanGameMode::Unwire()
{
	ClearCues();
	if (IsValid(RunSubsystem))
	{
		if (ClipFilmedHandle.IsValid())
		{
			RunSubsystem->OnClipFilmed.Remove(ClipFilmedHandle);
			ClipFilmedHandle.Reset();
		}
		if (PhaseChangedHandle.IsValid())
		{
			RunSubsystem->OnPhaseChanged.Remove(PhaseChangedHandle);
			PhaseChangedHandle.Reset();
		}
		if (StatsChangedHandle.IsValid())
		{
			RunSubsystem->OnStatsChanged.Remove(StatsChangedHandle);
			StatsChangedHandle.Reset();
		}
		if (BroadcastBeatHandle.IsValid())
		{
			RunSubsystem->OnBroadcastBeat.Remove(BroadcastBeatHandle);
			BroadcastBeatHandle.Reset();
		}
	}
	CityMood = nullptr;

	if (IsValid(EventPlayer) && BeatFinishedHandle.IsValid())
	{
		EventPlayer->OnBeatFinished.Remove(BeatFinishedHandle);
		BeatFinishedHandle.Reset();
	}
	EventPlayer = nullptr;

	for (ALanHotspot* Hotspot : Hotspots)
	{
		if (IsValid(Hotspot))
		{
			Hotspot->OnHotspotClicked.Unbind();
		}
	}
	Hotspots.Reset();
}

ALanReconPawn* ALanGameMode::GetReconPawn() const
{
	const UWorld* World = GetWorld();
	APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	return PC ? Cast<ALanReconPawn>(PC->GetPawn()) : nullptr;
}

void ALanGameMode::HandleHotspotClicked(const FName EventId)
{
	if (IsValid(RunSubsystem))
	{
		RunSubsystem->FilmClip(EventId);
	}
}

void ALanGameMode::HandleClipFilmed(const FName EventId)
{
	for (ALanHotspot* Hotspot : Hotspots)
	{
		if (IsValid(Hotspot) && Hotspot->EventId == EventId)
		{
			Hotspot->SetFilmed(true);
		}
	}
}

// Clips are per day: re-arm every hotspot when a new day's Recon starts (Day 2+ was unplayable otherwise).
void ALanGameMode::HandlePhaseChanged(const EDayPhase NewPhase)
{
	// The glowing clip markers only belong to Recon; left on screen they read as stray white balls in the newscast.
	for (ALanHotspot* Hotspot : Hotspots)
	{
		if (IsValid(Hotspot))
		{
			Hotspot->SetActorHiddenInGame(NewPhase != EDayPhase::Recon);
		}
	}
	// The phone camera sticks only matter while scouting; elsewhere they cover the newscast.
	if (UWorld* World = GetWorld())
	{
		if (APlayerController* PC = World->GetFirstPlayerController())
		{
			PC->SetVirtualJoystickVisibility(NewPhase == EDayPhase::Recon);
		}
	}
	if (NewPhase != EDayPhase::Broadcast)
	{
		ClearCues(); // also covers SkipBroadcast -> Debrief
		ResetStage();
		if (ALanReconPawn* Pawn = GetReconPawn())
		{
			Pawn->EndBroadcastFocus(true); // T30: back to the wide home view
		}
	}
	if (NewPhase != EDayPhase::Recon)
	{
		return;
	}
	for (ALanHotspot* Hotspot : Hotspots)
	{
		if (IsValid(Hotspot))
		{
			Hotspot->SetFilmed(false);
		}
	}
}

void ALanGameMode::LanMood(const float Fear, const float Trust, const float Catness, const float Buzz)
{
#if !UE_BUILD_SHIPPING
	FLanStats Stats;
	Stats.Fear = Fear;
	Stats.Trust = Trust;
	Stats.Catness = Catness;
	Stats.Buzz = Buzz;
	HandleStatsChanged(Stats);
#endif
}

void ALanGameMode::LanEvent(const FName Id)
{
#if !UE_BUILD_SHIPPING
	if (!IsValid(RunSubsystem) || !IsValid(EventPlayer))
	{
		UE_LOG(LogTemp, Warning, TEXT("LanEvent %s: not wired"), *Id.ToString());
		return;
	}
	const FLanEventRow* FoundRow = RunSubsystem->GetTables().FindEvent(Id);
	UE_LOG(LogTemp, Warning, TEXT("LanEvent %s: row %s"), *Id.ToString(), FoundRow ? TEXT("found") : TEXT("MISSING"));
	if (const FLanEventRow* Row = FoundRow)
	{
		ClearCues();
		ResetStage();
		if (IsValid(UiManager))
		{
			UiManager->HideAll();
		}
		StartBeat(1, *Row, ETone::Fear);
	}
#endif
}

void ALanGameMode::LanEventTour(const FString& CommaSeparatedIds, const float SecondsEach)
{
#if !UE_BUILD_SHIPPING
	TArray<FString> Parts;
	CommaSeparatedIds.ParseIntoArray(Parts, TEXT(","), true);
	TourIds.Reset();
	for (const FString& Part : Parts)
	{
		TourIds.Add(FName(*Part.TrimStartAndEnd()));
	}
	TourIndex = 0;
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(TourTimer, this, &ALanGameMode::TourStep, FMath::Max(SecondsEach, 3.0f), true, 4.0f);
	}
#endif
}

void ALanGameMode::TourStep()
{
	UE_LOG(LogTemp, Warning, TEXT("LanTour tick idx=%d ids=%d player=%d run=%d"), TourIndex, TourIds.Num(), IsValid(EventPlayer) ? 1 : 0, IsValid(RunSubsystem) ? 1 : 0);
	if (!TourIds.IsValidIndex(TourIndex))
	{
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(TourTimer);
		}
		return;
	}
	if (!IsValid(EventPlayer) || !IsValid(RunSubsystem))
	{
		return; // the world is not wired yet: try again on the next tick of the timer
	}
	UE_LOG(LogTemp, Warning, TEXT("LanTour step %d"), TourIndex);
	LanEvent(TourIds[TourIndex++]);
}

void ALanGameMode::HandleStatsChanged(const FLanStats& Stats)
{
	if (IsValid(CityMood))
	{
		CityMood->Apply(Stats);
	}
}

ILanBroadcastStage* ALanGameMode::GetStage() const
{
	return Cast<ILanBroadcastStage>(StageActor.Get());
}

FVector ALanGameMode::DistrictFocus(const FName District) const
{
	FVector Center = FVector::ZeroVector;
	if (IsValid(EventPlayer) && !EventPlayer->GetDistrictCenter(District, Center))
	{
		Center = EventPlayer->GetActorLocation();
	}
	return Center;
}

void ALanGameMode::ClearCues()
{
	if (UWorld* World = GetWorld())
	{
		FTimerManager& TM = World->GetTimerManager();
		TM.ClearTimer(IntroTimer);
		TM.ClearTimer(OutroTimer);
		TM.ClearTimer(CueEndTimer);
		TM.ClearTimer(CueStartTimer);
		for (FTimerHandle& H : CueTimers) { TM.ClearTimer(H); }
	}
	CueTimers.Reset();
	if (IsValid(EventPlayer)) { EventPlayer->SetActorHiddenInGame(false); } // never leave the event props hidden after an aborted cue script
	bCueRunning = false;
	bOutroRunning = false;
	PendingFinish = INDEX_NONE;
}

void ALanGameMode::ResetStage()
{
	if (ILanBroadcastStage* Stage = GetStage())
	{
		Stage->SetSpeaker(ELanStageSpeaker::None, false);
		Stage->CutToCity();
	}
}

namespace
{
	/** Real clip lengths from the audio subsystem so the cue scripts never cut a voice line. Empty when there is no audio. */
	FLanVoiceLen VoiceLenOf(const UGameInstance* GI)
	{
		ULanAudioSubsystem* Audio = GI ? GI->GetSubsystem<ULanAudioSubsystem>() : nullptr;
		if (!Audio) { return FLanVoiceLen(); }
		return [Audio](const FName Key) { return Audio->VoiceSeconds(Key); };
	}
}

void ALanGameMode::ExecuteCue(const FLanCue& Cue)
{
	ILanBroadcastStage* Stage = GetStage();
	if (!Stage)
	{
		return;
	}
	switch (Cue.Kind)
	{
	case ELanCueKind::CutStudio: if (IsValid(EventPlayer)) { EventPlayer->SetActorHiddenInGame(true); } Stage->CutToStudio(Cue.bFlag); break;
	case ELanCueKind::CutStreet: if (IsValid(EventPlayer)) { EventPlayer->SetActorHiddenInGame(true); } Stage->CutToStreet(StreetFocus, Cue.Index); break;
	case ELanCueKind::CutCity: if (IsValid(EventPlayer)) { EventPlayer->SetActorHiddenInGame(false); } Stage->CutToCity(); break;
	case ELanCueKind::SetSpeaker: Stage->SetSpeaker(Cue.Speaker, Cue.bFlag); break;
	case ELanCueKind::Speak:
		if (IsValid(UiManager)) { UiManager->SpeakLine(Cue.Key, Cue.Speaker, Cue.Seconds); }
		break;
	}
}

void ALanGameMode::RunScript(const FLanCueScript& Script)
{
	UWorld* World = GetWorld();
	for (const FLanCue& Cue : Script.Cues)
	{
		if (Cue.At <= 0.f || !World)
		{
			ExecuteCue(Cue);
			continue;
		}
		FTimerHandle& Handle = CueTimers.AddDefaulted_GetRef();
		World->GetTimerManager().SetTimer(Handle, FTimerDelegate::CreateWeakLambda(this, [this, Cue]()
		{
			if (IsValid(RunSubsystem) && RunSubsystem->GetPhase() == EDayPhase::Broadcast) { ExecuteCue(Cue); }
		}), Cue.At, false);
	}
}

void ALanGameMode::HandleBroadcastBeat(const int32 BeatIndex, const FLanEventRow& Row, const ETone Tone)
{
	UWorld* World = GetWorld();
	if (BeatIndex == 0)
	{
		ClearCues();
		PlayedIds.Reset();
		PlayedIntensity.Reset();
		StageActor = nullptr;
		if (World)
		{
			for (TActorIterator<AActor> It(World); It; ++It)
			{
				if (It->Implements<ULanBroadcastStage>()) { StageActor = *It; break; }
			}
				if (!StageActor.IsValid())
				{
					// No studio placed in the level: spawn the default one (built from code, far from the city).
					FActorSpawnParameters Params;
					Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
					StageActor = World->SpawnActor<ALanStudio>(ALanStudio::StaticClass(), FTransform::Identity, Params);
				}
		}
	}
	else if (World)
	{
		World->GetTimerManager().ClearTimer(IntroTimer);
	}

	// T54: beat 0 starts with the studio open (StudioOpenSeconds), then T40's reporter intro (IntroSeconds).
	// The city stays in the wide recon view meanwhile. Only the EventPlayer reports beat 0 finished,
	// so holding it back cannot advance the run early. No stage in the level -> no studio open (old behaviour).
	if (BeatIndex == 0 && World && IsValid(RunSubsystem) && IsValid(UiManager))
	{
		const float Open = GetStage() ? RunSubsystem->GetTables().StudioOpenSeconds : 0.f;
		if (Open > 0.f)
		{
			const FLanCueScript OpenScript = LanBroadcastCues::Open(RunSubsystem->GetDayIndex(), Open, VoiceLenOf(GetGameInstance()));
			RunScript(OpenScript);
			World->GetTimerManager().SetTimer(IntroTimer, FTimerDelegate::CreateWeakLambda(this, [this, BeatIndex, Row, Tone]()
			{
				if (IsValid(RunSubsystem) && RunSubsystem->GetPhase() == EDayPhase::Broadcast)
				{
					BeginIntro(BeatIndex, Row, Tone);
				}
			}), OpenScript.Duration, false); // the real clip length, not StudioOpenSeconds
			return;
		}
		BeginIntro(BeatIndex, Row, Tone);
		return;
	}
	StartBeat(BeatIndex, Row, Tone);
}

void ALanGameMode::BeginIntro(const int32 BeatIndex, const FLanEventRow& Row, const ETone Tone)
{
	UWorld* World = GetWorld();
	if (!World || !IsValid(RunSubsystem) || !IsValid(UiManager))
	{
		return;
	}
	UiManager->PresentIntro(RunSubsystem->GetDayIndex());
	// The intro clip (`reporter.<day>.intro`, voiced by PresentIntro) must finish before beat 0 starts: Delay = script length, not IntroSeconds.
	const float Configured = RunSubsystem->GetTables().IntroSeconds;
	const FLanCueScript IntroScript = LanBroadcastCues::StreetIntro(FMath::Max(Configured, 0.f), Configured > 0.f ? RunSubsystem->GetDayIndex() : 0, VoiceLenOf(GetGameInstance()));
	const float Delay = IntroScript.Duration;
	if (GetStage())
	{
		StreetFocus = DistrictFocus(Row.District);
		RunScript(IntroScript);
	}
	if (Delay > 0.f)
	{
		World->GetTimerManager().SetTimer(IntroTimer, FTimerDelegate::CreateWeakLambda(this, [this, BeatIndex, Row, Tone]()
		{
			if (IsValid(RunSubsystem) && RunSubsystem->GetPhase() == EDayPhase::Broadcast)
			{
				StartBeat(BeatIndex, Row, Tone);
			}
		}), Delay, false);
		return;
	}
	StartBeat(BeatIndex, Row, Tone);
}

void ALanGameMode::StartBeat(const int32 BeatIndex, const FLanEventRow& Row, const ETone Tone)
{
	if (IsValid(EventPlayer))
	{
		EventPlayer->PlayBeat(Row, Tone, BeatIndex);
		// T30: push the broadcast camera in on this beat's district; alternate the side so shots differ.
		FVector Center;
		if (ALanReconPawn* Pawn = GetReconPawn(); Pawn && EventPlayer->GetDistrictCenter(Row.District, Center))
		{
			Pawn->BeginBroadcastFocus(Center, 0.0f, (BeatIndex % 2 == 0) ? 22.0f : -22.0f);
		}
	}
	if (UiManager)
	{
		UiManager->PresentBeat(BeatIndex, Row, Tone); // headline / ticker / meter / chat (T15)
	}

	// T54: expert = studio close-up, crowd = three street interviews. The event's own beat keeps running underneath.
	if (GetStage() && IsValid(RunSubsystem))
	{
		const FLanTables& Tables = RunSubsystem->GetTables();
		const int32 Ordinal = PlayedIds.Num() > 0 ? Algo::Count(PlayedIds, Row.Id) : 0;
		PlayedIds.Add(Row.Id);
		PlayedIntensity.Add(Row.Intensity);
		const int32 Seed = RunSubsystem->GetDaySeed();
		const FLanCueScript Script = LanBroadcastCues::Beat(Row.Id, Seed, RunSubsystem->GetDayIndex(), Ordinal,
			Tables.ExpertHoldSeconds, Tables.StreetInterviewSeconds, VoiceLenOf(GetGameInstance()));
		if (Script.Duration > 0.f)
		{
			StreetFocus = DistrictFocus(Row.District);
			bCueRunning = true;
			// The event's anchor line plays first; the cue script (expert / interviews) starts when it ends, so neither voice is cut.
			const FLanVoiceLen AnchorLen = VoiceLenOf(GetGameInstance());
			const float AnchorWait = (AnchorLen && IsValid(UiManager)) ? FMath::Max(0.0f, AnchorLen(UiManager->GetLastAnchorKey())) + 0.3f : 0.0f;
			if (AnchorWait > 0.3f)
			{
				if (UWorld* World = GetWorld())
				{
					World->GetTimerManager().SetTimer(CueStartTimer, FTimerDelegate::CreateWeakLambda(this, [this, Script]() { RunScript(Script); }), AnchorWait, false);
				}
			}
			else
			{
				RunScript(Script); // before the end timer: same-time cues (final CutToCity) fire first
			}
			if (UWorld* World = GetWorld())
			{
				World->GetTimerManager().SetTimer(CueEndTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
				{
					bCueRunning = false;
					if (PendingFinish != INDEX_NONE)
					{
						const int32 Pending = PendingFinish;
						PendingFinish = INDEX_NONE;
						FinishBeat(Pending);
					}
				}), Script.Duration + (AnchorWait > 0.3f ? AnchorWait : 0.0f), false);
			}
		}
		else
		{
			GetStage()->CutToCity();
		}
	}
}

void ALanGameMode::HandleBeatFinished(const int32 BeatIndex)
{
#if !UE_BUILD_SHIPPING
	if (TourIds.Num() > 0) { return; } // QA tour: the run flow must not advance on tour events
#endif
	if (bOutroRunning)
	{
		return;
	}
	if (bCueRunning) // hold the run until the interview / expert cuts are done
	{
		PendingFinish = BeatIndex;
		return;
	}
	FinishBeat(BeatIndex);
}

void ALanGameMode::FinishBeat(const int32 BeatIndex)
{
	if (!IsValid(RunSubsystem))
	{
		return;
	}
	const FLanTables& Tables = RunSubsystem->GetTables();
	UWorld* World = GetWorld();
	if (World && BeatIndex == LanConst::NumBeats - 1 && GetStage() && Tables.StudioOutroSeconds > 0.f)
	{
		// T54: anchor sign-off + a joke about the most intense event that aired (tie: the last one), then Debrief.
		const int32 Best = LanBroadcastCues::HighestIntensityIndex(PlayedIntensity);
		const FName BestId = PlayedIds.IsValidIndex(Best) ? PlayedIds[Best] : NAME_None;
		bOutroRunning = true;
		const FLanCueScript OutroScript = LanBroadcastCues::Outro(RunSubsystem->GetDaySeed(), RunSubsystem->GetDayIndex(), BestId, Tables.StudioOutroSeconds, VoiceLenOf(GetGameInstance()));
		RunScript(OutroScript);
		World->GetTimerManager().SetTimer(OutroTimer, FTimerDelegate::CreateWeakLambda(this, [this, BeatIndex]()
		{
			bOutroRunning = false;
			if (IsValid(RunSubsystem))
			{
				RunSubsystem->NotifyBeatFinished(BeatIndex);
			}
		}), OutroScript.Duration, false);
		return;
	}
	RunSubsystem->NotifyBeatFinished(BeatIndex);
}
