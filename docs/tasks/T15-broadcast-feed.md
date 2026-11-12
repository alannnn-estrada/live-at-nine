# T15 Broadcast feed: headline, ticker, chat, meter (agent: ui)
Context: read AGENTS.md, docs/CONTRACTS.md, docs/GAME_DESIGN.md (broadcast section), Source/LiveAtNine/UI/LanUiManager.*, LanBroadcastOverlay.*, Core/LanRunView.h, Core/LanTypes.h (FBroadcastResult, FLanEventRow), Content/_Game/Data/Text/{Headlines,Chat,Anchor,Events,Tones}.csv.
Problem: during Broadcast the overlay is empty (lower-third and ticker blank, meter stays 0, no chat). `ULanUiManager::SetHeadline/SetTicker/SetMeter/PushChat/ClearChat` exist but nothing calls them.
Do (edit `Source/LiveAtNine/UI/*` only, EXCEPT LanGameMode which main wires):
1. Add `void ULanUiManager::PresentBeat(int32 BeatIndex, const FLanEventRow& Row, ETone Tone)` (public, documented in the header). On each beat it must:
   - Headline: pick `headline.tpl.N` (seed from BeatIndex + event id so it is stable per run), fill `{Event}` (event.<id>.name), `{District}` (district.<downtown|harbor|suburb>; for district Any use a stable pick), `{Reaction}` (a `reaction.<tone>.N` line; tone ids fear/cute/outrage/humor, Neutral -> no reaction template, use a plain headline).
   - Ticker: the event's `AnchorLine` key if it exists, else `anchor.generic.N`.
   - Meter: ramp to the running sum of `View->GetPreview().BeatRating[0..BeatIndex]` (the preview uses the placed slots; same numbers the Edit screen showed). Animate smoothly in the overlay's tick if cheap; otherwise jump.
   - Chat: push 1-2 bubbles per beat using `chat.<segment>.<low|mid|high>.N` for the segment with the biggest and the smallest `SegmentRating`; low < 33, mid < 66, high otherwise. Stable seed, no repeats within a broadcast if possible.
2. When the phase leaves Broadcast (or a new broadcast starts) reset headline/ticker/meter/chat (use the existing ClearChat/Set*).
3. A missing key must still render `[key]` (that is how we spot missing text); do not add silent fallbacks beyond the generic anchor.
4. Add a short comment block in the header telling main exactly what to call (main will connect `ULanRunSubsystem::OnBroadcastBeat` -> `PresentBeat` in LanGameMode).
Done when it compiles against current headers (main builds). Do not touch Core/ or World/.
Report: files changed, keys used, open questions. Short.
