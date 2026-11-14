# UI text keys

Every string the UI shows. Main turns this into `Content/_Game/Data/Text/Ui.csv` (`Key,en,es`; `es` optional).
`{0}`, `{1}` are `FText::Format` arguments (numbers). No literals exist in the UI C++.

## UI-owned keys (go into Ui.csv)

| Key | en |
|---|---|
| ui.common.live | LIVE |
| ui.common.day | Day {0} |
| ui.common.menu | Menu |
| ui.common.back | Back |
| ui.fps.label | FPS {0}  {1} ms |
| ui.fps.minavg | min {0} avg {1} |
| ui.common.on | On |
| ui.common.off | Off |
| ui.title.name | LIVE AT NINE |
| ui.title.tagline | Edit the news. The city becomes what you air. |
| ui.title.start | Start |
| ui.title.settings | Settings |
| ui.title.credits | Credits |
| ui.contract.header | Pick your assignment |
| ui.contract.sub | Dolores has three ideas for this week. Choose one. |
| ui.brief.from | From the desk of Dolores Vance |
| ui.brief.story | Today's real story |
| ui.brief.quota | Quota: {0} |
| ui.brief.complication | Complication |
| ui.brief.roll | Roll tape |
| ui.recon.clips | Clips filmed: {0}/{1} |
| ui.recon.hint | Click a glowing spot to film it. |
| ui.recon.skip | Skip recon |
| ui.edit.slot.open | OPEN |
| ui.edit.slot.middle | MIDDLE |
| ui.edit.slot.close | CLOSE |
| ui.edit.drop | Drop a card here, or click a card then this slot |
| ui.edit.slips | Pink slips |
| ui.edit.quota | Quota {0} |
| ui.edit.rating | RATING |
| ui.edit.golive | Go live |
| ui.edit.preview | Predicted audience |
| ui.edit.hand | Your cards |
| ui.edit.spice | Spice |
| ui.edit.locked | Tone locked |
| ui.tutorial.next | Next |
| ui.tutorial.skip | Skip tutorial |
| ui.tutorial.done | Got it |
| ui.card.power | Power |
| ui.card.truth | Truth |
| ui.tone.fear | Fear |
| ui.tone.cute | Cute |
| ui.tone.outrage | Outrage |
| ui.tone.humor | Humor |
| ui.tone.fear.short | Fear |
| ui.tone.cute.short | Cute |
| ui.tone.outrage.short | Rage |
| ui.tone.humor.short | Fun |
| ui.stat.fear | Fear |
| ui.stat.trust | Trust |
| ui.stat.catness | Catness |
| ui.stat.buzz | Buzz |
| ui.seg.families | Families |
| ui.seg.skeptics | Skeptics |
| ui.seg.thrill | Thrill-seekers |
| ui.broadcast.rating | RATING |
| ui.broadcast.speed | {0}x |
| ui.broadcast.skip | Skip |
| ui.broadcast.live_report | LIVE REPORT (reporter badge + intro ticker) |
| ui.broadcast.ticker_fmt | intro ticker format, {0} = live report label, {1} = reporter name |
| reporter.<1-7>.name / .intro | Reporter name / intro line (Reporter.csv) |
| studio.label.anchor | ANCHOR / es: PRESENTADOR (SpeakLine speaker label; **main: add to Ui.csv**, outside ui's owned paths) |
| studio.label.expert | EXPERT / es: EXPERTO (same) |
| studio.label.reporter | REPORTER / es: REPORTERO (same) |
| studio.label.passerby | PASSERBY / es: TRANSEÚNTE (same) |
| ui.debrief.title | Day {0} report |
| ui.debrief.rating | Rating |
| ui.debrief.passed | Quota {0}: passed |
| ui.debrief.missed | Quota {0}: missed |
| ui.debrief.strike | You lost a pink slip. |
| ui.debrief.slips | Pink slips left |
| ui.debrief.progress | {0} / {1} |
| ui.debrief.stolen | Channel 3 stole {0}. |
| ui.debrief.next | Next day |
| ui.ending.mittens | Mr. Mittens was watching. |
| ui.ending.back | Back to title |
| ui.settings.title | Settings |
| ui.settings.master | Master volume |
| ui.settings.music | Music |
| ui.settings.sfx | Effects |
| ui.settings.fullscreen | Fullscreen |
| ui.settings.reducemotion | Reduce motion (es: Reducir movimiento) |
| ui.settings.language | Language |
| ui.settings.lang.en | English |
| ui.settings.lang.es | Español |
| ui.settings.resume | Resume |
| ui.settings.restart | Restart run |
| ui.credits.title | Credits |
| ui.credits.authors | Created by ... (first line under the title) |
| ui.credits.team | Made for the Epic AI MegaJam 2026 |
| ui.credits.engine | Built with Unreal Engine |
| ui.credits.fonts | Fonts: Bungee and Nunito (SIL Open Font License) |
| ui.credits.kenney | 3D kits: Kenney (CC0) |
| ui.credits.quaternius | Animals: Quaternius (CC0) |
| ui.credits.thanks | Thanks for watching. Cats are mandatory. |

## Preview-only keys (used by `ULanFakeRunView` / `ALanUiPreviewActor`; can live in a separate `UiPreview.csv`)

| Key | en |
|---|---|
| ui.preview.ev.rain | Heavy Rain |
| ui.preview.ev.cat | Cat on a Roof |
| ui.preview.ev.traffic | Traffic Jam |
| ui.preview.ev.hurricane | Hurricane |
| ui.preview.ev.ufo | UFO Sighting |
| ui.preview.ev.giantcat | Giant Cat |
| ui.preview.ev.zoompop | ZoomPop Moment |
| ui.preview.ev.expert | Expert Interview |
| ui.preview.fact.rain | Wet. Very wet. |
| ui.preview.fact.cat | It will not come down. |
| ui.preview.fact.traffic | Cars, but slowly. |
| ui.preview.headline | Giant Cat hits Downtown: citizens politely concerned! |
| ui.preview.ticker | BREAKING: local pothole refuses to comment |
| ui.preview.chat1 | aww it is so fluffy |
| ui.preview.chat2 | source? |
| ui.preview.chat3 | RUN!!! |

## Keys the UI READS but content/gameplay owns (naming convention the UI assumes)

| Key pattern | Used by | Sample en (so the preview is not bracketed) |
|---|---|---|
| day.N.story | Brief, real story of day N | day.1.story = Rain on 5th Street |
| day.N.complication | Brief; missing key => `ui.brief.nocomplication` | (none on day 1) |
| contract.ID.name / contract.ID.desc | Contract card and progress label; IDs are `zoompop`, `cats`, `panic` | contract.zoompop.name = ZoomPop Mania |
| boss.N.pass / boss.N.fail / boss.N.great | Debrief Dolores line; missing key renders `[key]` | boss.1.pass = Day one passed. |
| ending.ID.title / ending.ID.text | Ending (ID = `GetEndingId()`, assumed `hero`, `mogul`, `disappointed`, `pinkslip`, `honest`) | ending.hero.title = Hero of the Airwaves |
| tutorial.1 .. tutorial.5 | Day-1 Edit tutorial steps (`Text/Tutorial.csv`, already present) | tutorial.1 = A card is a story beat for your broadcast. |
| ending.perfect.line | Ending line shown when `IsPerfectWeek()` is true | Seven clean days. |
