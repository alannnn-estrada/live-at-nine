# Contracts

Source of truth for interfaces between systems. Only `main` edits this file. One block per contract; change = new version line + notify affected agents.

## Template
```
### <Name>  (owner: <agent>, consumers: <agents>)  v1
Type: C++ delegate / interface / event / DataTable schema
Signature: ...
When fired / semantics: ...
Threading / frequency: ...
```

## Contracts
(v1 copied from GAME_DESIGN section 15, 2026-11-11.)

Shared types (owner: gameplay, file `Source/LiveAtNine/Core/LanTypes.h`):
`enum class EDayPhase { Brief, Recon, Edit, Broadcast, Debrief, Ending }`, `enum class ETone { Fear, Cute, Outrage, Humor }`, `enum class EEventPattern { Fall, Swirl, Rise, March, Stomp, Beam, Flicker, Pop }`, `struct FLanStats { float Fear, Trust, Catness, Buzz; }` (0..100).
All user-visible text goes through `LanText::T(Key)` (D6), never literals.

### EventRow  (owner: gameplay, consumers: world, ui)  v1
Type: USTRUCT FLanEventRow : FTableRowBase  (DT_Events)
Fields: FName Id; FText Name; int32 Intensity(1-5); int32 Truth(0-3); TArray<FName> Tags;
        EEventPattern Pattern; FName Mesh /*soft path key*/; int32 Count; float Radius, Speed, Duration, ShakeAmount;
        FName District; FName Sfx; bool bGrounded; FText FactLine; FText AnchorLine; TSoftObjectPtr<UTexture2D> Icon;

### BroadcastInput / Result  (owner: gameplay, consumers: ui, world)  v1
struct FBeatPick { FName EventId; ETone Tone; };
struct FBroadcastInput { FBeatPick Beats[3]; FLanStats Stats; int32 CatBeatsSoFar; int32 DayIndex; int32 Seed; };
struct FBroadcastResult { float Rating; float SegmentRating[3]; float BeatRating[3]; FLanStats Delta; bool bPassedQuota; };
static FBroadcastResult URatingCalculator::Evaluate(const FBroadcastInput&, const FLanTables&);  // pure, no UObject state, unit-tested
static FBroadcastResult URatingCalculator::Preview(...)                                          // same, noise = 0
Math: exactly GAME_DESIGN section 10; every tunable comes from CSV/DataTable (FLanTables), none hard-coded.

### RunState  (owner: gameplay, consumers: ui, world)  v1
UCLASS ULanRunSubsystem : UGameInstanceSubsystem
Delegates: OnPhaseChanged(EDayPhase), OnStatsChanged(const FLanStats&), OnClipFilmed(FName EventId), OnBroadcastBeat(int32 BeatIndex, const FLanEventRow&, ETone), OnDayResult(const FBroadcastResult&), OnRunEnded(FName EndingId)
API (BlueprintCallable, C++ first): StartRun(FName ContractId), BeginRecon(), FilmClip(FName HotspotId), PlaceCard(int32 Slot, FName EventId), SetTone(int32 Slot, ETone), GoLive(), NextDay(), GetHand(), GetPreview() -> FBroadcastResult
Rule: UI calls the API and subscribes to delegates; it never mutates state itself. World only reads (OnBroadcastBeat) and reports OnBeatFinished.
UI-side mock: UI codes against `ILanRunView` (pure C++ interface in `Source/LiveAtNine/Core/LanRunView.h`, declared by gameplay in T1) so it compiles before the subsystem exists. `ULanRunSubsystem` implements `ILanRunView`.

### BeatPlayback  (owner: world, consumers: gameplay)  v1
ALanEventPlayer::PlayBeat(const FLanEventRow&, ETone, int32 BeatIndex)  -> fires OnBeatFinished(int32) when Duration elapsed.
ALanCityMood::Apply(const FLanStats&)   // thresholds in GAME_DESIGN section 7, idempotent, called on OnStatsChanged

### Hotspot  (owner: world, consumers: gameplay, ui)  v1
ALanHotspot { FName Id; FName EventId; FName District; bool bFilmed; }  click => ULanRunSubsystem::FilmClip(Id)

### Text  (owner: gameplay, consumers: ui, world)  v1
`namespace LanText { FText T(FName Key); void SetLanguage(ELanLanguage L); ELanLanguage GetLanguage(); bool HasSpanish(); }` in `Source/LiveAtNine/Core/LanText.h`. `enum class ELanLanguage { English, Spanish }`. Loads all `Content/_Game/Data/Text/*.csv` (`Key,en,es`) at first use; `es` empty/missing => falls back to `en` (+ one log warning per key). Unknown key => returns the key itself in `[brackets]`. Default English regardless of OS (D6). Language is persisted by `ULanSettings` (gameplay) in GameUserSettings. Registering extra keys from C++ for tests: `LanText::AddForTest(Key, En, Es)`.

### RunView  (owner: gameplay, consumers: ui)  v1
`class ILanRunView` (pure interface, `Source/LiveAtNine/Core/LanRunView.h`; `ULanRunSubsystem` implements it; UI also ships a fake implementation for previews):
```
DECLARE_MULTICAST_DELEGATE(FOnLanRunChanged);          // fired on ANY state change (phase, stats, hand, slots, result)
virtual FOnLanRunChanged& OnChanged() = 0;
// read
virtual EDayPhase GetPhase() const = 0;
virtual int32 GetDayIndex() const = 0;                 // 1-based
virtual int32 GetQuota() const = 0;
virtual int32 GetStrikes() const = 0;                  // remaining pink slips (3..0)
virtual FName GetContractId() const = 0;
virtual const FLanStats& GetStats() const = 0;
virtual TArray<FName> GetHand() const = 0;             // event ids (clips + dealt)
virtual TArray<FName> GetSpice() const = 0;            // joker ids available today
virtual FBeatPick GetSlot(int32 Slot) const = 0;       // EventId == NAME_None when empty
virtual bool IsToneUnlocked(ETone Tone) const = 0;
virtual bool CanGoLive() const = 0;
virtual FBroadcastResult GetPreview() const = 0;       // uses current slots, noise 0
virtual FBroadcastResult GetLastResult() const = 0;    // after Broadcast
virtual FLanEventRow GetEventRow(FName EventId) const = 0;
virtual FName GetEndingId() const = 0;
// intents (same semantics as RunState API)
virtual void StartRun(FName ContractId) = 0; virtual void BeginRecon() = 0; virtual void PlaceCard(int32 Slot, FName EventId) = 0;
virtual void SetTone(int32 Slot, ETone Tone) = 0; virtual void GoLive() = 0; virtual void NextDay() = 0;
```

### Ids and text keys  (owner: main, consumers: all)  v1.1 (2026-11-12, after T1/T3/T5/T6 merge)
- Contract ids: `zoompop`, `cats`, `panic`, hidden `honest`. (UI default settings used `catinvasion`/`totalpanic`: fix to these.) Text keys `contract.<id>.name|desc`.
- Ending ids: `hero`, `mogul`, `disappointed`, `pinkslip`, `honest` (NOT `boring`). Text keys `ending.<id>.title|text`.
- Boss line keys: `boss.<day>.pass|fail|great` ("great" = Rating >= 1.5 x Quota; missing key hides the line). Day/brief keys `day.<n>.story|complication|brief`. Event keys `event.<id>.name|fact|anchor`. Tone `tone.<id>.name|stinger`. Segment `segment.<id>.name` (ids `families`, `skeptics`, `thrill`). Generic anchor `anchor.generic.<1..6>`. UI keys `ui.*` (see `Source/LiveAtNine/UI/UiTextKeys.md`, turned into `Content/_Game/Data/Text/Ui.csv`).
- Grounded events are 6 (rain, traffic, crowd, blackout, flood, cat), so only 6 `.fact` lines exist.
- Raw `FLanEventRow` text fields hold KEYS; always read rows through `Resolved()` (or `ILanRunView::GetEventRow`, which must resolve).

### RunView additions  (owner: gameplay, consumers: ui)  v1.1
`ILanRunView` gains: `virtual void FilmClip(FName HotspotId) = 0;` and `virtual void EndRecon() = 0;` (Recon -> Edit, used by the Skip button and after 3 clips). `PlaceCard(Slot, NAME_None)` clears the slot. `GetStrikes()` etc. unchanged. UI forwards Skip to `EndRecon()`.

### v1.2 (2026-11-12, after T10 review)
- `ILanRunView::FilmClip(FName EventId)`: argument is the hotspot's EventId (see D10). `ALanHotspot::OnHotspotClicked` broadcasts `EventId`; the hotspot no longer dims itself, main calls `SetFilmed(true)` on `OnClipFilmed`.
- `ILanRunView` gains `virtual bool IsPerfectWeek() const = 0;` (true when every finished day passed quota with no strike; Ending screen shows `ending.perfect.line` when true).
- Finale (day 7): the DOUBLE RATING WEIGHT applies to `Rating`/segment/beat ratings BEFORE the quota check, not to stat deltas.
- Boss ZoomPop bonus/penalty must scale Rating, segment and beat ratings consistently and the Buzz delta.
- `PlaceCard`/`SetTone` that do not change state must not fire `OnChanged`.
- Contract UI keys are `contract.<id>.name|desc` (Contracts.csv), not `ui.contract.*`.

### RunView additions  (owner: gameplay, consumers: ui, world)  v1.2
- `SkipBroadcast()` moves Broadcast -> Debrief (UI timeout/skip path).
- `GetLockedSlot() -> int32` returns the locked-tone beat slot, or `INDEX_NONE`.
- `GetContractProgress(float& OutValue, float& OutTarget) -> bool` provides current stat and target for the debrief progress bar; false when no valid run/contract exists.
- `GetStolenClip() -> FName` returns the clip removed by the rival complication, or `NAME_None`.
- `IsPerfectWeek()` is part of `ILanRunView` and is true only while every completed day passed quota without losing a strike.
- `FilmClip(EventId)` accepts an event if grounded or present in that day's `NewCards`; clips remain unique and capped by `MaxClips`.
- Beat integration: world binds `OnBroadcastBeat` to `ALanEventPlayer::PlayBeat`; `OnBeatFinished` calls `NotifyBeatFinished(BeatIndex)`.

### Runtime CSV staging  (owner: main)  v1
The runtime reads `Content/_Game/Data` CSVs from disk. Shipping must stage `_Game/Data` as non-UFS (`DirectoriesToAlwaysStageAsNonUFS`) and set `GameUserSettingsClassName` to `/Script/LiveAtNine.LanSettings` so language and volume settings persist.

### Voice lines  (owner: main)  v1
`ULanUiManager::OnVoiceLine(FName TextKey)` fires once per spoken line: `reporter.N.intro` (broadcast intro, N = day reporter), `event.<id>.anchor` or `anchor.generic.N` per beat. Audio plays `/Game/_Game/Audio/Voice/SW_voice_<en|es>_<key with . -> _>`; missing `es` falls back to `en`; missing both is silent (logged). Music ducks while a line plays.

### Studio broadcast  (owner: main)  v1
Interface `ILanBroadcastStage` in `Source/LiveAtNine/Core/LanBroadcastStage.h` (gameplay owns the file, `ALanStudio` in world2's `World/LanStudio*` implements it): `CutToStudio(bool bExpertOnCamera)`, `CutToStreet(FVector EventFocus, int32 PasserbyIndex)`, `CutToCity()`, `SetSpeaker(ELanStageSpeaker, bool bTalking)`. `ALanGameMode` (gameplay) sequences the newscast: studio open -> street reporter intro -> 3 beats (`expert` beat = studio close-up of the expert, `crowd` beat = three street interviews) -> studio outro with a joke -> Debrief. Every call is null-safe when no `ALanStudio` is in the level.
`ULanUiManager::SpeakLine(FName TextKey, ELanStageSpeaker, float Seconds = 0)` (ui): lower-third + `OnVoiceLine(TextKey)`; the audio subsystem plays `SW_voice_<lang>_<key>` as in "Voice lines".
Text keys (content, en+es): `studio.anchor.name`, `studio.expert.1..6.name|title|line` (the `line` key is `expert.1..6.line`), `studio.open.1..7`, `studio.outro.1..6`, `event.<id>.outro`, `reporter.ask.1..6`, `street.1..12`, `studio.label.anchor|expert|reporter|passerby`.
Tuning (optional keys, gameplay): `StudioOpenSeconds` 6, `StudioOutroSeconds` 9.
Models (main, Tripo, imported to `/Game/_Game/ThirdParty/Tripo/<name>/StaticMeshes/<name>.<name>`): `cat_walk`, `person_walk`, `person_phone`, `person_sit`, `anchor`, `expert`, `reporter`, `cameraman`, `soda_can`. Consumers soft-load them and fall back to primitives.
