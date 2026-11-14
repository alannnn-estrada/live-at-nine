# T53 Studio, expert, street and outro text (agent: content)
Owns: `Content/_Game/Data/Text/*`. Every key needs `en` and `es` columns. Fictional names only, all ages, gentle humour, 10-22 words per spoken line (they are read aloud by TTS). First check how `LanText`/`LanTables` load the CSVs (new file vs existing file) so every new key is actually picked up.

Add (en + es):
- `studio.anchor.name` = Dana Pike. `studio.expert.1..6.name` (fictional experts, e.g. "Dr. Ivy Plum") and `studio.expert.1..6.title` ("professor of puddle science", ...).
- `studio.open.1..7`: anchor opening of the day's broadcast, one per day, a different hook each day ("Good evening, Fernwick, this is Live at Nine, I'm Dana Pike..."). The reporter intro (`reporter.N.intro`) already exists and follows it.
- `studio.outro.1..6`: generic sign-off ("That was tonight's news. Thanks for watching Live at Nine, and remember: the story is only as good as its editor.").
- `event.<id>.outro` for ALL 16 event ids in Events.csv: a one-sentence sign-off tied to the event with a joke that is easy to understand ("If you're going out in the hurricane, hold on to your hat. And your opinions.").
- `expert.1..6.line`: the expert's studio opinion for the `expert` event: 2 short sentences, funny, plausible-sounding nonsense.
- `reporter.ask.1..6`: the street reporter's question to passers-by ("Excuse me, what do you think about the pigeons?"). `street.1..12`: short answers by different passers-by (8-16 words; cats, rain, traffic, UFO, the news itself...).
- `studio.label.anchor|expert|reporter|passerby` in Ui.csv: "ANCHOR", "EXPERT", "REPORTER", "PASSERBY".
Rules: no real brands, people or places; Spanish must read naturally, not literally. Report: key counts per family and files edited.
