# T6 Text seed: names and short strings (agent: content)
Context: read AGENTS.md, docs/GAME_DESIGN.md (sections 3, 4, 6, 8, 9, 12), docs/DECISIONS.md (D6). Nothing else.

Goal: seed the English text files that the data CSVs and UI refer to by key. Format of every file: header `Key,en,es`, CSV-quoted where needed, `es` left empty. Files under `Content/_Game/Data/Text/`:
- `Events.csv`: for each of the 16 event ids in GAME_DESIGN 6.1: `event.<id>.name` (<= 3 words, the card name from the table), `event.<id>.fact` (grounded events only, <= 10 words, deadpan), `event.<id>.anchor` (one anchor line each, <= 14 words, Chip Bannister voice). 16 names + 8 facts (the "Grounded = yes" rows) + 16 anchor lines.
- `Tones.csv`: `tone.fear.name`, `tone.cute.name`, `tone.outrage.name`, `tone.humor.name`, plus one anchor stinger each (`tone.<id>.stinger`, <= 12 words) = 8 rows.
- `Segments.csv`: `segment.families.name`, `segment.skeptics.name`, `segment.thrill.name` (3 rows).
- `Days.csv`: `day.<1..7>.story` (the "Real story" column), `day.<n>.complication` (the short complication text for days 4-7, e.g. "Boss wants ZoomPop in a beat"), `day.<n>.brief` (one Dolores Vance line introducing the day, <= 18 words) = 7 + 4 + 7 rows.
- `Contracts.csv`: `contract.<zoompop|cats|panic|honest>.name` and `.desc` (<= 16 words, framed as Dolores's assignment).
- `Anchor.csv`: 6 generic anchor lines `anchor.generic.<1..6>` (<= 14 words).
Hard caps from GAME_DESIGN section 8 apply; do NOT write headline templates, chat lines, boss pass/fail lines or endings (a later task). Fictional world: KRZY-TV, Fernwick (Harbor, Downtown, Suburb), Chip Bannister, Dolores Vance, Mr. Mittens, ZoomPop, Channel 3 News. All-ages, no real names.
Files you may create/edit: `Content/_Game/Data/Text/*` only.
Done when: files parse as CSV with 3 columns; row counts match above; lengths within caps.
Do not: invent mechanics, ids or extra rows.
Report: files and row counts, anything ambiguous. Short.
