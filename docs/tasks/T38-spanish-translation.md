# T38 Spanish translation (agent: content)
Owns: Content/_Game/Data/Text/*.csv (the `es` column only), docs/*.md notes you add.

Goal (a previous run left `es` as COPIES of `en`; those are NOT translations, replace every one): fill the `es` column in EVERY row of every CSV in `Content/_Game/Data/Text/` (Ui, UiPreview, Tutorial, Anchor, Boss, Chat, Contracts, Days, Endings, Events, Headlines, Segments, Tones). The `en` column and the `Key` column must stay byte-identical. The English default and the in-game toggle (Settings > Language) already exist; only the text is missing.

Style:
- Neutral Latin American Spanish, informal "tú" (never "vos"/"vosotros"), all ages, light satire like the English. Keep jokes working, adapt idioms, do not translate literally when it kills the joke.
- Keep proper names untranslated: Mr. Mittens, Dolores Vance, Chip Bannister, Fernwick, KRZY-TV, Live at Nine, ZoomPop, Total Panic / Cat Invasion may be translated as contract names ("Pánico Total", "Invasión Gatuna", "ZoomPop Manía") but keep them consistent everywhere they appear.
- Keep ALL placeholders exactly: `{Event}`, `{District}`, `{Reaction}`, `{0}`, `{1}`, and any `%`-style or brace token present in `en`. Same count, same names.
- Headline templates (Headlines.csv): the pieces are assembled by code from separate keys with no gender/number agreement, so write templates that are grammatical for ANY substituted noun (e.g. "{District}: {Event}. {Reaction}" style, no articles directly before a placeholder, no adjectives agreeing with a placeholder).
- UI strings must be SHORT: Spanish runs ~25% longer than English and buttons/chips/cards have fixed widths. Prefer the shortest natural wording ("Ajustes", "Jugar", "Atrás", "Cuota", "Miedo/Ternura/Furia/Humor" for tones; check Tones.csv context). Chips/tone labels at most ~8 characters when `en` is <=5.
- Use real accents and ¿ ¡ (UTF-8, no BOM, keep the file's existing line endings). `ui.settings.lang.es` must read "Español" and `ui.settings.lang.en` "English".
- CSV rules: keep the 3-column header `Key,en,es`; quote a field when it contains a comma, quote or newline (escape quotes by doubling). Do not reorder or delete rows.

Check (do it yourself, no editor and no builds needed): write a tiny script that parses every CSV with Python's `csv` module and asserts (1) same keys and `en` as `git show HEAD:<file>`, (2) `es` non-empty for every row, (3) the multiset of `{...}` placeholders equals the `en` one, (4) report the 15 longest `es` strings in Ui.csv with their `en` length. Fix what fails. Do NOT run Unreal, Build.bat or tests.

Report: files changed, any key you were unsure about, the length report.
