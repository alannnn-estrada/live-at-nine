# GAME_DESIGN (working title: "LIVE AT NINE")

> STATUS: written on Nov 11 BEFORE the jam started, from a brainstorm only. No code, no assets, no project exists yet.
> After Nov 12 00:00 ET, `main` copies this file to `<project>/docs/GAME_DESIGN.md`, declares it in `docs/DEVLOG.md`
> ("concept + planning documents written Nov 11 before the jam; no game code or assets"), and treats it as v1 of the spec.
> Everything marked **TUNABLE** lives in a CSV/DataTable, never in code. Humans resolved the open points on Nov 11 (D1 contract = player picks 1 of 3, D2 tones unlock by day, D3 fonts Bungee + Nunito, D4 recon = orbit camera on Day 1, D6 language: English by default and for everything public, optional Spanish via a Settings toggle (§8.1), D5 title: "Live at Nine" is provisional and `LiveAtNine` is only the code name of the UE project; final title decided by Day 3 before the itch page). Anything new that is not covered goes to `docs/DECISIONS.md`.
> Theme: **"Director's Cut"**. Language of all public text: **English**.

## 1. One-sentence pitch
You are the night producer of a fictional TV station. Each day you cut the raw footage of a small event into a 3-beat broadcast, pick a tone, and the audience rating decides whether you keep your job, while the toy-diorama city turns into whatever you show it. Cats are mandatory.

Elevator line for the video: *"Edit the news. The city becomes what you air."*

## 2. Design pillars (every decision is checked against these)
1. **Fun in 60 seconds.** The first broadcast must produce a visible, funny disaster. If a feature does not make the broadcast funnier or clearer, cut it.
2. **Readable chaos.** Every card, tone and result is understood at a glance (icon + colour + one number). No reading walls.
3. **The city answers.** The diorama visibly changes from your choices (crowds flee, cats appear on roofs, billboards pop up). This is the "pretty" payoff and the video material.
4. **Satire of ratings, not of real people.** Everything is fictional: country, station, brands, people. Absurd low-stakes news (a pothole becomes a national crisis). No real politicians, parties, places, logos or tragedies. Consequences are comic, never graphic. Target audience rating: all ages.
5. **Mouse only, tiny surface.** No movement controls = no control bugs. Everything is click/drag + Esc.

## 3. World and tone (all fictional)
- Station: **KRZY-TV**, show **"Live at Nine"**. Colours: rating red-orange on navy.
- City: **Fernwick** (toy diorama, three districts: **Harbor**, **Downtown**, **Suburb**).
- Characters: **Chip Bannister** (anchor, player's on-screen voice, babble voice + captions), **Dolores Vance** (boss, gives the Contract), **Mr. Mittens** (station mascot cat, appears in every ending).
- Product: **ZoomPop** (energy soda can, fictional).
- Rival: **Channel 3 News** (appears in Day 5 complication).
- Tone: cheerful, deadpan, Saturday-morning cartoon.

## 4. Structure of a run
- **7 days** (one per weekday), ~2:30–3:00 min each, ~20 min per full run. **Scope valve:** the data supports N days; if behind, ship 5 days (D1, D2, D3, D5, D7).
- **Contract** (the week's goal, chosen on the title screen from 3, framed as Dolores's assignment). **DECIDED D1: player picks 1 of 3** (replay value; costs only data rows, no extra code):
  - **ZoomPop Mania:** `Buzz >= 70` by end of Day 7.
  - **Cat Invasion:** `Catness >= 80` by end of Day 7.
  - **Total Panic:** `Fear >= 80` by end of Day 7.
  - Hidden fourth: **Honest Hour** (unlocks if `Trust >= 85` and no contract chosen is met): the "boring truth" ending.
- **Strikes:** 3 "pink slips". A day whose rating is below the day's Quota costs one. 0 left = fired (ending).

## 5. Loop of one day (state machine, `EDayPhase`)
```
Brief -> Recon -> Edit -> Broadcast -> Debrief -> (next day | Ending)
```
1. **Brief (≈10 s).** Dolores card: today's *Real Story* (the plain true event, e.g. "Rain on 5th Street"), today's Quota, any Complication (see §9). One button: *Roll tape*.
2. **Recon (≈45 s, can be skipped with a button).** Orbit/pan camera over the diorama (mouse drag, wheel zoom, clamped). 4 **hotspots** glow. Click one to **film** it: a 3-second camera shake + shutter sound, and you gain a **Clip** = 1 *grounded* event card + 1 *fact line* (flavour text shown on the card). Max 3 clips filmed (so the player chooses).
3. **Edit (the core, no hard timer; soft 60 s nudge from the anchor).**
   - **Storyboard:** 3 fixed slots **OPEN / MIDDLE / CLOSE**.
   - **Hand:** 5 cards = filmed clips (grounded) + dealt cards from the deck (chaos). A **Spice** row offers 2 jokers (see §6).
   - Place a card in a slot (drag-and-drop **or** click card then click slot; both are required, click is the fallback).
   - Each slot also takes one **Tone**: Fear / Cute / Outrage / Humor (4 big buttons under the slot).
   - A **live preview bar** under the storyboard shows the *predicted* rating per audience segment (±15 % noise hidden until broadcast). The player learns the system by playing with it.
   - The headline for each beat is built from the card + tone (templates, §8).
   - *Go live* button enabled when 3 slots are filled.
4. **Broadcast (≈30–40 s, not interactive, skippable to 2x).** The 3 beats play on the diorama one after another (event actors, §7), each with: anchor line (babble + caption), lower-third headline, the rating meter moving live, chat bubbles reacting.
5. **Debrief (≈15 s).** Rating, per-segment stars, stat deltas (Fear/Trust/Catness/Buzz), Quota check (strike or not), contract progress bar, one Dolores line. Button: *Next day*.

## 6. Cards, tones, segments
### 6.1 Event cards (16, TUNABLE in `Events.csv`)
`Intensity` I (1–5), `Truth` T (0–3), `Tags`, `Pattern` (how it plays on the diorama, §7), `Grounded` (can be produced by a clip).

| Id | Name | I | T | Tags | Pattern | Grounded |
|---|---|---|---|---|---|---|
| rain | Heavy Rain | 1 | 3 | weather | Fall | yes |
| traffic | Traffic Jam | 1 | 3 | crowd | March | yes |
| crowd | Big Crowd | 1 | 3 | crowd | March | yes |
| blackout | Blackout | 2 | 2 | tech | Flicker | yes |
| flood | Street Flood | 2 | 3 | weather | Rise | yes |
| cat | Cat on a Roof | 1 | 2 | cat | Pop | yes |
| catparade | Cat Parade | 3 | 1 | cat,crowd | March | no |
| pigeons | Pigeon Swarm | 3 | 1 | animal | Swirl | no |
| hurricane | Hurricane | 4 | 1 | weather | Swirl | no |
| fishrain | Raining Fish | 4 | 0 | weather,animal | Fall | no |
| sinkhole | Sinkhole | 4 | 1 | tech | Stomp | no |
| flying | Flying Objects | 5 | 0 | weather | Swirl | no |
| ufo | UFO Sighting | 5 | 0 | tech | Beam | no |
| giantcat | Giant Cat | 5 | 0 | cat | Stomp | no |
| zoompop | ZoomPop Moment (joker) | 2 | 1 | product | Pop | no |
| expert | Expert Interview (joker) | 1 | 3 | talk | Pop | no |

Jokers sit in the Spice row (always available, max 1 of each per broadcast). Rules in §10.

### 6.2 Tones (4, TUNABLE `Tones.csv`)
Fear (red), Cute (pink), Outrage (orange), Humor (yellow). **DECIDED D2: progressive unlock**, column `UnlockDay` in `Tones.csv`: Fear + Cute on Day 1 (the most contrasting pair, it is also the first-hour test), Humor on Day 2, Outrage on Day 3. A tone changes the *headline*, the *anchor line style*, and the affinity multiplier per segment.

### 6.3 Audience segments (3, TUNABLE `Segments.csv`)
| Segment | Base weight | Likes | Dislikes | Special |
|---|---|---|---|---|
| Families | 0.40 | Cute 1.5, Humor 1.2 | Fear 0.2, Outrage 0.5 | none |
| Skeptics | 0.30 | Humor 1.0, others 0.8, Fear 0.5, Outrage 0.6 | low Truth | `truthFactor = 0.4 + 0.2*T` |
| Thrill-seekers | 0.30 | Fear 1.5, Outrage 1.3 | Cute 0.4 | none |

City-state modifiers (TUNABLE): `Fear >= 60` => Thrill weight +0.10, Families −0.10. `Trust <= 30` => Skeptics weight −0.10, Thrill +0.10.

## 7. How events play on the diorama (7 reusable patterns)
So 16 events are made by DATA (mesh + pattern + params), not by 16 hand-built effects. All figurines/props are static meshes moved by simple code (no skeletal animation, no Niagara required; one Niagara rain is a stretch).
| Pattern | Looks like | Used by |
|---|---|---|
| Fall | N props fall from sky onto districts | rain, fishrain |
| Swirl | props orbit/spiral over a district then scatter | hurricane, flying, pigeons |
| Rise | translucent water plane rises, figurines float | flood |
| March | figurines walk a spline in a line | traffic, crowd, catparade |
| Stomp | one big prop walks/stomps, camera shakes | giantcat, sinkhole (sinks a block) |
| Beam | saucer + light cone lifts props | ufo |
| Flicker | lights go off/on, screen vignette | blackout |
| Pop | one prop appears with squash-and-stretch + sound | cat, zoompop, expert |

Parameters per event (CSV): `Mesh`, `Count`, `Radius`, `Speed`, `Duration`, `District` (or Any), `Sfx`, `ShakeAmount`.

### City mood layer (always on, driven by the 4 stats; this is the "city answers" pillar)
- **Fear** high: figurines run/hide, windows lights off, grey-purple tint grows.
- **Trust** high: figurines gather and hold small signs, warm tint; low: signs flip to "FAKE?".
- **Catness**: +1 cat on a roof per 10 points; at 80 a giant cat silhouette appears on the horizon.
- **Buzz**: ZoomPop billboards, cans in hands, a ZoomPop blimp at 70.
Implementation: thresholds spawn/enable pooled actors; no per-frame AI.

## 8. Text, headlines, chat (content budget: HARD CAP)
All text is English, short, pre-generated by AI at **dev time** (never at runtime) and stored in CSV: **no runtime LLM calls** (latency, keys, offline build).
- **Headline templates** per `(tone)` × a few: `"{Event} hits {District}: {Reaction}!"`. ~12 templates + 16 event nouns + 3 district names + ~10 reaction fragments per tone.
- **Chat lines**: 3 segments × 3 satisfaction buckets (low/mid/high) × 6 lines = 54.
- **Boss lines**: 7 days × 3 outcomes (pass/fail/great) = 21.
- **Anchor lines**: 1 per event (16) + 4 tone stingers + 6 generic.
- **Endings**: 6 cards, ≤ 40 words each.
- **Fact lines**: 1 per grounded event (≤ 10 words).
Anything beyond this cap is cut, not written.

### 8.1 Language (DECIDED D6: English-first, optional Spanish)
- **The game ships 100% English by default, regardless of the OS language.** Audience is English-speaking: the build, UI, cards, headlines, chat, endings, credits, itch page, video and dev logs are English. Nothing Spanish is visible unless the player turns it on.
- **Mechanism from Day 1 (cheap, mandatory):** no user-visible string literal in C++. Every string is a key looked up through one text registry (`LanText::T(Key)`, same idea as the prototype's `StationText`), and every CSV in `Content/_Game/Data/Text/` has columns `Key, en, es`. A missing `es` falls back to `en` and logs a warning, so Spanish can be partial without breaking anything.
- **Setting:** Settings screen → `Language: English | Español`, saved in GameUserSettings, default English; switching rebuilds the visible screen. No other locales.
- **Spanish content** is a late, optional task (Day 3 afternoon, `content` agent translates the `en` column; humans proofread). It is the first thing cut if behind (JAM_PLAN §10) and never blocks a gate. Check that Bungee and Nunito render `á é í ó ú ñ ¿ ¡` before enabling it.
- Public text is judged in English: if Spanish is incomplete, the setting is hidden rather than shipped half-done.

## 9. The 7 days (TUNABLE `Days.csv`)
| Day | Real story | Quota | New | Complication |
|---|---|---|---|---|
| 1 | Rain on 5th Street | 30 | tutorial; tones Fear + Cute; cards: rain, cat, hurricane | none (tutorial overlay explains 3 slots, tones, go live) |
| 2 | Traffic jam | 35 | tone Humor; cards: traffic, pigeons | none |
| 3 | Power flicker | 40 | tone Outrage; blackout, fishrain, catparade | none |
| 4 | Street flood | 45 | ZoomPop joker | Boss: "ZoomPop must appear in a beat" (bonus if used, strike risk if ignored) |
| 5 | Big crowd | 50 | ufo, sinkhole | Rival "Channel 3" steals one clip |
| 6 | Cat on a roof | 55 | giantcat, Expert joker | Live Interview: a random beat's tone is locked |
| 7 | Mayor's Pothole (finale) | 60 | all | Finale: double rating weight, mandatory 3 different tags |

(Real stories reuse the same city; only the hotspots light up differently. 5-day cut: D1, D2, D3, D5, D7.)

## 10. Rating model (exact; implemented as pure C++ `URatingCalculator`, unit-tested)
Inputs: 3 beats, each `{EventId, Tone}`, plus current stats and counters.
For beat i (1..3), segment s:
```
I_i   = event.Intensity, reduced for cats: if "cat" in tags: I_i *= max(0.5, 0.85 ^ CatBeatsAirtimeSoFarInRun)   // cat decay, TUNABLE
combo_i   = 1.0 for i==1;  else 1.25 if I_i > I_{i-1};  1.0 if I_i == I_{i-1};  0.8 if I_i < I_{i-1}   // escalation rewarded
repeat_i  = 0.5 if same EventId already used today;  else 0.85 if shares a tag with beat i-1;  else 1.0
truthF_s  = (s==Skeptics) ? 0.4 + 0.2*T_i : 1.0
B(i,s)    = I_i * affinity[s][tone_i] * truthF_s * combo_i * repeat_i
Rating_s  = clamp( 100 * sum_i B(i,s) / NORMALIZER , 0, 100 )          // NORMALIZER = 26  (max possible ≈ 26.3), TUNABLE
Rating    = sum_s weight_s * Rating_s                                    // weights from §6.3 with city modifiers
```
Preview shows Rating_s without noise; broadcast applies noise `±RandomRange(0, 8%)` once, seeded per day (reproducible).
Stat deltas after broadcast (TUNABLE):
```
Fear    += sum_i I_i * (tone Fear ? 1.5 : tone Outrage ? 1.0 : 0.2)   // then * 0.8, clamped 0..100
Trust   += (avgT - 1.5) * 4         (avgT = mean Truth of the 3 beats; jokers count with their own T)
Catness += sum over cat beats of 3 * I_i   (+8 if tone Cute)
Buzz    += zoompop beat: 12 * Rating/50
```
Start: Fear 20, Trust 70, Catness 10, Buzz 0. Natural drift: every stat moves 5 % toward its start each day.
Quota fail => strike. Contract is checked on Day 7 end.
First-hour rule: the rating of "Hurricane + Cute" vs "Rain + Fear" must differ visibly and the diorama must react differently. If not, retune before building more.

## 11. Screens and UI (all UMG built in C++ with `WidgetTree->ConstructWidget`, like the prototype `Source/*/UI/*`)
Because workers cannot open the editor, **no widget Blueprint is required**: widgets are constructed in code; fonts/textures are loaded by soft path; main imports the assets and sets paths in a DataAsset.
Screens: Title (Start, Settings, Credits) · Contract select · Brief · Recon HUD · Edit (storyboard + hand + preview bar + tone buttons) · Broadcast overlay (lower third, ticker, rating meter, chat) · Debrief · Ending · Pause/Settings (master/music/sfx volume, fullscreen, language English/Español, restart) · Credits (generated from `THIRD_PARTY.md`).
Style: a 1950s-retro-meets-toy CRT desk: rounded cards, thick navy outline, red-orange accent only for rating/live. One display font + one body font (OFL), both from Google Fonts. **DECIDED D3: Bungee (titles) + Nunito (body)**; credit them in the Credits screen.
Cursor: custom hand cursor. Screen shake and squash-and-stretch on card placement. Never leave a click without audio + motion feedback.

## 12. Endings (6, text + one camera shot of the diorama)
1. Contract success + Trust ≥ 50: **"Hero of the Airwaves"**.
2. Contract success + Trust < 50: **"Media Mogul"**.
3. Contract failed: **"Mr. Mittens Is Disappointed"**.
4. Fired (0 strikes): **"Pink Slip"**.
5. Honest Hour (hidden): **"The Most Boring Hit"**.
6. Perfect week (all 7 days over Quota, no strike) as a bonus line on 1 or 2.

## 13. Out of scope (do not build, do not discuss)
Playable 3D reporter (only as stretch **S1**), multiplayer, procedural events, runtime AI text/voice, save/load of runs (a run is 20 min), locales other than English + optional Spanish, controller support, real-time editing timeline, character skeletal animation.

## 14. Stretch list (strict order, only after the gate "Day 3 end: all green")
S1 Reporter-in-3D recon for Day 1 only · S2 Niagara rain/confetti · S3 Anchor TTS voice (local TTS or API perk, optional) · S4 Achievements screen · S5 Second diorama district.

## 15. Initial contracts (copy into `docs/CONTRACTS.md` v1; main owns edits)
```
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

### RunState  (owner: gameplay, consumers: ui, world)  v1
UCLASS ULanRunSubsystem : UGameInstanceSubsystem
Delegates: OnPhaseChanged(EDayPhase), OnStatsChanged(const FLanStats&), OnClipFilmed(FName EventId), OnBroadcastBeat(int32 BeatIndex, const FLanEventRow&, ETone), OnDayResult(const FBroadcastResult&), OnRunEnded(FName EndingId)
API (BlueprintCallable, C++ first): StartRun(FName ContractId), BeginRecon(), FilmClip(FName HotspotId), PlaceCard(int32 Slot, FName EventId), SetTone(int32 Slot, ETone), GoLive(), NextDay(), GetHand(), GetPreview() -> FBroadcastResult
Rule: UI calls the API and subscribes to delegates; it never mutates state itself. World only reads (OnBroadcastBeat) and reports OnBeatFinished.

### BeatPlayback  (owner: world, consumers: gameplay)  v1
ALanEventPlayer::PlayBeat(const FLanEventRow&, ETone, int32 BeatIndex)  -> fires OnBeatFinished(int32) when Duration elapsed.
ALanCityMood::Apply(const FLanStats&)   // thresholds in §7, idempotent, called on OnStatsChanged

### Hotspot  (owner: world, consumers: gameplay, ui)  v1
ALanHotspot { FName Id; FName EventId; FName District; bool bFilmed; }  click => ULanRunSubsystem::FilmClip(Id)
```
