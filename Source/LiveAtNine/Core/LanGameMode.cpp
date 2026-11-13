#include "Core/LanGameMode.h"

#include "Audio/LanAudioSubsystem.h"
#include "Core/LanRunSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "UI/LanUiManager.h"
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
	if (UWorld* World = GetWorld()) { World->GetTimerManager().ClearTimer(IntroTimer); }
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
	if (NewPhase != EDayPhase::Broadcast)
	{
		if (UWorld* World = GetWorld()) { World->GetTimerManager().ClearTimer(IntroTimer); } // also covers SkipBroadcast -> Debrief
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

void ALanGameMode::HandleStatsChanged(const FLanStats& Stats)
{
	if (IsValid(CityMood))
	{
		CityMood->Apply(Stats);
	}
}

void ALanGameMode::HandleBroadcastBeat(const int32 BeatIndex, const FLanEventRow& Row, const ETone Tone)
{
	UWorld* World = GetWorld();
	if (World)
	{
		World->GetTimerManager().ClearTimer(IntroTimer);
	}
	// T40: beat 0 waits for the reporter intro (IntroSeconds, Tuning). The city stays in the wide recon view meanwhile.
	// Only the EventPlayer reports beat 0 finished, so holding it back cannot advance the run early.
	if (BeatIndex == 0 && World && IsValid(RunSubsystem) && IsValid(UiManager))
	{
		UiManager->PresentIntro(RunSubsystem->GetDayIndex());
		const float Delay = RunSubsystem->GetTables().IntroSeconds;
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
}

void ALanGameMode::HandleBeatFinished(const int32 BeatIndex)
{
	if (IsValid(RunSubsystem))
	{
		RunSubsystem->NotifyBeatFinished(BeatIndex);
	}
}
