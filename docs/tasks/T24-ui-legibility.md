# T24 Edit screen legibility + CRT frame (agent: ui)

From artcritic round 1 (docs/art/2026-11-12/artcritic_round1.txt, fix 3 + flags). `Source/*/UI/*` only, ART.md palette only, no editor.
1. Tone chips: disabled Outrage/Humor text clipped ("UTRAG"/"UMOR"). Widen chips to >= 64 px or size-to-content; disabled look = Cream at 40% fill, Ink text (reads locked, not broken).
2. Card text: description >= 14 px at 1280x720, wrap, trimmed so it never clips; "Truth" row gets a visible label; Hurricane's empty description must show its text (check the key/CSV lookup; report if the data is missing instead of editing Data).
3. Hide the SPICE header while it has no content. "Predicted audience" label Cream (was light blue on blue).
4. Panels: slot panels and cards get a 3 px Cream or Ink outline so they separate from the navy overlay; drop the Edit overlay to ~70% opacity so the city shows through.
5. Broadcast: chat bubble font >= 13 px; add a cheap CRT frame overlay (6-8% scanlines + soft vignette, procedural, no textures) on the Broadcast screen only.
Report: files, what changed, what main must check in PIE.
