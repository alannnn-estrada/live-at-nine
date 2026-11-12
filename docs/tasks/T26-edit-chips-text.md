# T26 Edit screen leftovers (agent: ui)

PIE shot docs/art/2026-11-12/broadcast_r2.png (Edit screen) after T24 still shows:
1. Disabled tone chips "OUTRAGE" and "HUMOR" overlap/clip ("UTRAG", "UMOR") at 1280x720. Fix for real: chips size-to-content with a min width, or shorter labels via text keys `ui.tone.outrage.short` / `ui.tone.humor.short` (you may add keys to Ui.csv through UiTextKeys.md; content owns Data/Text, so list the new keys in your report and put them in `UiTextKeys.md` only).
2. Card description text is clipped at the card's lower edge (Hurricane: "Please secure your hats and ..."). Make the card taller or the text wrap within a fixed-height area with clipping at a word boundary + ellipsis.
3. Placed (slotted) cards in OPEN/MIDDLE: keep the icon visible; it is dropped in the compact slot view.
Only `Source/*/UI/*`. No editor. Report files and what main checks in PIE (1280x720 and 1920x1080).
