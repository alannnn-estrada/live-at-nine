# T37 F3 fps overlay that works in Shipping (agent: ui)
Owns: Source/*/UI/*.

Problem: the plan promises "fps via F3 overlay", but nothing handles F3, and engine `stat fps` is not available in Shipping.

Do:
1. In the UI layer (e.g. `ULanUiManager`/a tiny `SLanFpsOverlay` Slate widget or a UMG TextBlock in the existing viewport host), add an overlay in the top-left corner: `FPS 60  16.7 ms` (smoothed over ~0.5 s from `FApp::GetDeltaTime`/`FPlatformTime`), plus min/avg over the last ~5 s as a second line (`min 42 avg 58`). Plain text, small, high-contrast, non-interactive (must not block hit-testing), strings via text keys (add `ui.fps.label` style keys if you need text; numbers can be formatted without keys).
2. Toggle with F3 (key binding via the existing input path: PlayerController input component, or `FSlateApplication` pre-input handler registered while the UI manager lives; remove it at shutdown). Default hidden. Works in Shipping and PIE. Tick only while visible.
3. Never shows during tests; no allocations per frame beyond formatting (reuse FText/FString where reasonable).

Check: Editor target builds, suite green. Report files and what main must verify in PIE and in the Shipping package.
