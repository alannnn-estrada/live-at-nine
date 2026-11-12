# T7 Text content: headlines, chat, boss, endings (agent: content)
Context: read AGENTS.md, docs/GAME_DESIGN.md (sections 3, 4, 8, 9, 12), docs/DECISIONS.md (D6), docs/CONTRACTS.md section "Ids and text keys", and the existing `Content/_Game/Data/Text/*.csv` (match their voice and CSV style: header `Key,en,es`, `es` empty).

Goal: write the remaining English text within the HARD CAPS of GAME_DESIGN section 8 (cut anything over, never exceed). New files under `Content/_Game/Data/Text/`:
- `Headlines.csv`: 12 shared templates `headline.tpl.<1..12>` using the placeholders `{Event}`, `{District}`, `{Reaction}` (e.g. `{Event} hits {District}: {Reaction}!`), <= 12 words each; 10 reaction fragments per tone `reaction.<fear|cute|outrage|humor>.<1..10>` (<= 6 words, tone-matched: fear = alarmed, cute = squeaky and sweet, outrage = indignant, humor = deadpan joke); 3 district names `district.harbor`, `district.downtown`, `district.suburb` (Harbor, Downtown, Suburb). 12 + 40 + 3 rows.
- `Chat.csv`: `chat.<families|skeptics|thrill>.<low|mid|high>.<1..6>` = 54 viewer chat lines, <= 10 words, written in that audience's voice and mood (low = bored/annoyed, high = delighted). 
- `Boss.csv`: Dolores Vance, 7 days x 3 outcomes: `boss.<1..7>.<pass|fail|great>` = 21 lines, <= 16 words, escalating dry-boss tone (day 7 is the finale).
- `Endings.csv`: `ending.<hero|mogul|disappointed|pinkslip|honest>.title` (the titles from GAME_DESIGN section 12) and `.text` (<= 40 words each, Mr. Mittens appears in every one), plus `ending.perfect.line` (one bonus line, <= 15 words, for a perfect week). 11 rows.
- `Tutorial.csv`: Day 1 tutorial overlay: `tutorial.1` .. `tutorial.5`, <= 14 words each (what a card is, 3 slots OPEN/MIDDLE/CLOSE, pick a tone, watch the preview bar, press Go live).
Fictional world: KRZY-TV, Fernwick, Chip Bannister (anchor), Dolores Vance (boss), Mr. Mittens, ZoomPop, Channel 3 News. All-ages; no real names, brands, places, politics or tragedies; if a joke needs a disclaimer, cut it.
Files you may create/edit: `Content/_Game/Data/Text/*` only.
Done when: files parse as CSV with 3 columns; row counts exactly as above; word caps respected.
Do not: invent ids, mechanics or extra rows; touch code.
Report: files and row counts, anything ambiguous. Short.
