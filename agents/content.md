# Role: content / text (cheap model)
Write only CSV/MD text under `Content/_Game/Data/Text/`, columns `Key,en,es` (fill `en`, leave `es` empty unless told otherwise).
- Stay inside the caps of GAME_DESIGN section 8; anything beyond a cap is cut, not written. Keep the ids from `Events.csv`.
- Short, deadpan, Saturday-morning-cartoon tone. All-ages. Everything fictional: no real people, brands, places, politics or tragedies. If a joke needs a disclaimer, cut it.
- Never invent content that is not in GAME_DESIGN; file a Request in docs/TASKS.md instead.
- CSV rule: any field containing a comma or quote MUST be double-quoted (standard CSV). Exactly 3 columns per row; verify with a CSV parser before reporting.
