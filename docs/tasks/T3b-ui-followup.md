# T3b UI follow-up after contract v1.1 (agent: ui)
Context: read AGENTS.md, docs/CONTRACTS.md (RunView + "RunView additions" + "Ids and text keys"), `Source/LiveAtNine/Core/LanRunView.h` (now has `FilmClip` and `EndRecon`), your own earlier code in `Source/LiveAtNine/UI/`.

Goal: adapt the UI to contract v1.1. Files you may edit: `Source/LiveAtNine/UI/*` only.
1. `ULanFakeRunView` must implement the two new pure virtuals (`FilmClip`, `EndRecon`) so the module compiles; `EndRecon` moves the fake phase Recon -> Edit, `FilmClip` adds a grounded card to the fake hand (max 3).
2. `ULanReconHud` Skip button -> `ILanRunView::EndRecon()` (remove the separate `OnSkipRecon` delegate path or make it call `EndRecon`); when 3 clips are filmed call `EndRecon()` automatically.
3. Clearing a slot: clicking a filled slot's card removes it with `PlaceCard(Slot, NAME_None)`.
4. Contract ids in `ULanUiSettings` defaults: `zoompop`, `cats`, `panic` (was `catinvasion`/`totalpanic`); ending ids stay `hero`, `mogul`, `disappointed`, `pinkslip`, `honest`. Update `UiTextKeys.md` accordingly.
5. Add the ticker as a scrolling line only if it costs < 30 lines; otherwise leave static. Add a "2x" button on the Broadcast overlay exposing `FOnLanUiSpeed(int32 Multiplier)` for main to bind.
6. Check every `UCLASS`/`UPROPERTY` for UHT pitfalls (multi-inheritance `UObject + ILanRunView` is NOT a UINTERFACE: no `GENERATED_BODY` on the interface, only on the UCLASS; `TWeakObjectPtr` for widgets held across rebuilds).
Done when: code is consistent with the updated header (main compiles). Do not touch `Core/` or `World/`.
Report: files changed, open questions. Short.
