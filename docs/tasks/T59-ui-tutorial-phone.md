# T59 Edit-screen tutorial and hint must not cover the cards on phone (agent: ui)
Owns: `Source/*/UI/*`.

Human phone screenshot (landscape 20:9, EN): on the Edit screen, with the card detail panel ("EXPERT INTERVIEW", power/truth, text "Our expert has facts, charts, and excellent...") and the bottom tutorial/hint box ("A card is a story beat for ...") the layout is wrong: the hint box is clipped by the bottom edge, the card detail floats over the street and hides the hand, and the "SPICE" label sits on top of it. The top bar (tone chips + audience meters + GO LIVE) is correct but the lower half is cluttered and the tutorial text does not fit.

Do:
1. Reproduce at 20:9 and 16:9 and at 1280x720 (the screens use a virtual canvas: check `LanScreenBase` and `LanEditScreen`). On narrow-height viewports the tutorial/hint box must sit in-flow with enough height for its whole text (wrap, max 3 lines, font >= the body font), never clipped by the bottom edge, never over the card hand (cards stay tappable).
2. The card detail/preview must not overlap the hand or the tutorial: on small heights place it beside the hand (right side) or drop the long description (the text can be shown as a one-line tooltip), keep power/truth.
3. Keep the "Spice" label attached to its card slot. All touch targets >= 44 px at phone scale.
4. No hard-coded user strings (text keys in `Ui.csv`; ask via Requests in `docs/TASKS.md` if you need a new key).
5. Add or extend an automation test of the pure layout math (heights / lines / clamping) if you add any.

You cannot build or run the editor; read carefully. Report: files changed, what main must check in the editor (give the viewport sizes to test).
