# T39 UI polish + reporter intro (agent: ui)
Owns: Source/LiveAtNine/UI/*. Text keys already added by main (do not edit CSVs): `ui.credits.authors`, `ui.broadcast.live_report`, `reporter.<1-7>.name`, `reporter.<1-7>.intro` (Reporter.csv). Read docs/ART.md first; reuse LanUiStyle helpers; respect Reduce Motion (LanMotion::ReduceMotion) like the other screens.

## 1. Title + credits
- Remove the `ui.title.footer` line from the title screen (key is deleted from Ui.csv).
- Credits: show `ui.credits.authors` as the FIRST line under the title (bigger/bolder than the others). Add it to the key list in LanScreens.cpp.

## 2. Debrief stamp (PASS / FAIL)
Problem: the stamp looks placed too early, like an empty box announcing "the stamp goes here", and the slam is weak. Fix:
- The stamp must be fully invisible (opacity 0, no box) until it lands. Reserve its space (fixed-size slot) so layout does not jump.
- Land it only after the rating + stat count-ups finish (derive the delay from the CountText durations, not a magic 1 s).
- Slam: scale ~2.2 -> 1 with overshoot (EaseOutBack-like), tilt to about -4 deg, a short impact (the panel shakes 4 px for ~0.15 s, skipped under Reduce Motion), and a quick expanding ring/flash behind it. The AudioSubsystem plays the Stamp SFX on OnDayResult; the visual landing should coincide with it, so if needed fire `OnFeedback(FName("ui.stamp"))` at the landing frame (the audio side plays a click for unknown keys; tell me in the report if you do).
- PASS stamp ground/green, FAIL pink, text a bit larger.

## 3. Contract select ("Pick your ...") screen: animation + less cramped
- Cards enter staggered (each ~0.08 s apart): slide up 40 px + fade + slight scale from 0.92, EaseOutBack. Header and subtitle drop in first.
- Cards need more air: reduce card width to ~310, increase gap between cards, increase inner padding, icon a bit smaller, name 28 pt, description 18 pt with generous line spacing. No text may clip in English or Spanish (Spanish is ~25% longer; descriptions are at most ~45 characters).
- Hover: card lifts (-8 px) and tilts +-1 deg with a spring; pressed: squash. Keep it cheap (no new textures).
- Apply the same entrance treatment to the Brief screen panel (slide + fade) if it is not there already, and make sure its content has comfortable spacing.

## 4. Reporter intro in the broadcast (new contract)
Before beat 0 of every broadcast, a reporter (different each day) presents the story for `IntroSeconds` (8 s, from Tuning; the GameMode delays the first beat, you just present):
- `void ULanUiManager::PresentIntro(int32 DayIndex)` (public). It sets the headline to the intro text `LanText::T("reporter.<Day>.intro")` (Day clamped 1..7), the ticker to `"<LIVE REPORT> - <reporter name>"` using `ui.broadcast.live_report` + `reporter.<Day>.name`, resets chat/meter as BeatIndex 0 of PresentBeat does (headline/ticker/meter 0/clear chat), and fires `OnVoiceLine(FName("reporter.<Day>.intro"))`.
- Overlay: during the intro show a reporter badge in the lower-third (a pink/ink panel with the name and "LIVE REPORT", a small ON-AIR dot pulsing). Headline text reveals with a typewriter (about 30 chars/s) unless Reduce Motion. The headline font size 34 may drop to 28 for the intro since the text is longer; no clipping in Spanish.
- New delegate on ULanUiManager (public): `DECLARE_MULTICAST_DELEGATE_OneParam(FOnLanVoiceLine, FName /*TextKey*/); FOnLanVoiceLine OnVoiceLine;`. Fire it from `PresentBeat` too, with the ticker line's TEXT KEY: `FName(*FString::Printf(TEXT("event.%s.anchor"), *Row.Id.ToString()))` when `Row.AnchorLine` is non-empty, else the `anchor.generic.N` key you already pick. The Audio side listens and plays the matching voice clip; you do nothing else about audio.
- Do NOT call PresentIntro from inside UiManager; the GameMode (gameplay agent) calls it when beat 0 starts. PresentBeat(0) after the delay simply overwrites the intro (normal flow).

## Report
Files changed, any new text key you needed (list it, main will add it), the exact public signatures you added. Do not run Unreal or builds.
