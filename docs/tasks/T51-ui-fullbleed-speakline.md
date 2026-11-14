# T51 Full-bleed screens on phones + SpeakLine caption (agent: ui)
Owns: `Source/*/UI/*`.

Phone playtest (APK #17, 20:9 screen): the title screen background/overlay does **not cover the whole screen**: thin bands at the left, right and top edges show the 3D scene and a coloured strip. Every full-screen backdrop (title, brief, recon HUD frame, edit, debrief, ending, credits, settings) must reach all four edges: backdrops/overlays must NOT use the safe zone or the DPI-scaled content size; only interactive content (buttons, text, HUD corners) may be inset. Check how the root widget, the viewport DPI scale (`ULanUiStyle`) and any `SSafeZone`/padding are applied; fix at the root so every screen inherits it.

Also add (used by the broadcast sequencer, see docs/CONTRACTS.md "Studio broadcast v1" and `Source/LiveAtNine/Core/LanBroadcastStage.h`):
`void ULanUiManager::SpeakLine(FName TextKey, ELanStageSpeaker Speaker, float Seconds = 0.f)` shows a news lower-third with the speaker label (`studio.label.anchor|expert|reporter|passerby`, keys in Ui.csv; if missing add them yourself with en/es) and the line text (key `TextKey`, en/es), keeps it visible for the line's duration (`Seconds` if > 0, else 0.06 s per character clamped to 2.5..9 s), and fires the existing `OnVoiceLine.Broadcast(TextKey)` so the audio subsystem plays the voice. `ClearLine()` hides it. Reuse the existing anchor ticker/caption widget; do not break the existing per-beat flow.
Add a unit test for the duration helper. You cannot build; keep it compiling. Report: files changed, what main must verify in PIE.
