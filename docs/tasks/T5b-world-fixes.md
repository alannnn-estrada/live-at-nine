# T5b World fixes from review T10 (agent: world)
Context: read AGENTS.md, docs/CONTRACTS.md (section "v1.2"), docs/DECISIONS.md (D10). Edit `Source/LiveAtNine/World/*` only.
1. `LanHotspot.cpp` ~62-70: the hotspot must NOT mark itself filmed on click. On click it only broadcasts `OnHotspotClicked(FName EventId)` (the hotspot's `EventId`, D10). `SetFilmed(bool)` stays public and is called by main/gameplay after `OnClipFilmed`. Update the delegate signature/comment accordingly.
2. `LanReconPawn.cpp` ~13-15: do not tick when idle. Enable tick only while input or smoothing is active (or `SetActorTickEnabled(false)` when converged and no input); also provide `SetActive(bool)` so main can disable it outside Recon.
3. While there: confirm `ALanEventPlayer` and `ALanCityMood` have `PrimaryActorTick.bStartWithTickEnabled = false` and only enable tick during a beat / transition; fix if not.
4. Add a header comment block in `LanHotspot.h` describing exactly what main must wire (`OnHotspotClicked` -> `ILanRunView::FilmClip(EventId)`, `OnClipFilmed` -> `SetFilmed`).
Do not touch Core/ or UI/. Report: files changed, open questions. Short.
