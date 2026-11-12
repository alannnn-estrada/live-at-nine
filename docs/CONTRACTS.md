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
