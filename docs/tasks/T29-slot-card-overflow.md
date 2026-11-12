# T29 Slotted/hand card overflow (agent: ui)

Evidence from the human: docs/art/2026-11-12/user_slot_overflow.png (Edit screen, PIE, 1280-wide capture, zoomed). Problems:
1. A card placed in a slot (OPEN/MIDDLE/CLOSE) is cramped and overflows: the title wraps to 2 lines and pushes the icon, the POWER label collides with its first pip, and the TRUTH row is cut by the slot's bottom border.
2. In the hand cards the "POWER" label also runs into the first pip ("POWE" + pip), and "HURRICANE" touches the card edges.
Goal: no text, label or pip may overlap or paint outside its card/slot. Fix for real, do not just shrink fonts blindly:
- Slot compact view: make the slot tall enough for title (up to 2 lines) + icon + both stat rows, or drop the TRUTH row in the compact slot view if it cannot fit (keep POWER); the slot must not grow so much that the preview bar / tone chips move off-screen at 1280x720.
- Stat rows (POWER/TRUTH): give the label a fixed minimum width that fits "POWER" at the font size used (measure with the Slate font measure like FitDescription does) and put pips after it with a gap; label and pips must never overlap in hand cards or slots.
- Title: if the longest card title (check Events.csv names, e.g. HURRICANE) does not fit the card inner width at its size, step the font size down for that card until it fits (measured), min 14.
Files: Source/LiveAtNine/UI/* only. No editor. No new colours (docs/ART.md). Keep T26/T28 behaviour (description fit, tone pictograms).
Report: files changed; what main checks in PIE at 1280x720 and 1920x1080 (hand of 5 cards, 3 slots filled).
