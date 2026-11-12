# T22 Card icons (agent: ui)

Edit-screen event cards show an empty green square where an icon should be. Replace it with a code-built glyph: a small `SBox`/UMG composition of rounded shapes (no textures, no emoji, no new assets) keyed by the event's category/tone or by event id (cat, rain, traffic, blackout, hurricane, crowd, flood, ufo, ...; generic fallback shape for the rest). Use only the ART.md palette helpers already in `LanUiStyle`. Keep card size unchanged and legible at 16:9 on a 1280x720 viewport. Own only `Source/*/UI/*`. Do not launch the editor.
Report: files, which ids have a glyph, what main must check in PIE.
