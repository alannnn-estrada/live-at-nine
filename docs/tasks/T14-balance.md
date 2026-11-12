# T14 Balance pass for days 1-7 (agent: gameplay)
Context: read AGENTS.md, docs/GAME_DESIGN.md (sections on rating, quotas, days), docs/CONTRACTS.md, Core/RatingCalculator.*, Core/LanRunSubsystem.*, Content/_Game/Data/*.csv.
Problem: in the first full PIE day, a natural day-1 hand (Blackout, Traffic Jam, Cat on a Roof, Hurricane, Heavy Rain; slots Blackout/Cat/Hurricane, tones Fear on Blackout, Cute on Hurricane) scored 23-24 against quota 30 and cost a pink slip. Day 1 must be passable by a casual player with a bit of thought, and a good player should clear it comfortably.
Do:
1. Add an automation test (Source/LiveAtNine/Tests/LanBalanceTest.cpp, pure C++, no editor) that, for each day 1..7, enumerates every legal 3-slot assignment (cards from that day's possible hand x tones available that day) and logs best, median and 25th-percentile rating (noise 0) plus the quota. Use the real calculator with the city stats a typical run would have on that day (start stats + modest drift; state your assumption).
2. Targets: day 1 quota <= ~60% of best and <= median; days 2-6 quota between median and ~80% of best; day 7 (finale, double weight) reachable only with a good build. A *random* hand+tones should pass day 1 about 50-60% of the time.
3. Tune ONLY Content/_Game/Data/Days.csv (Quota column) and Tuning.csv. No logic changes. Keep GAME_DESIGN numbers in a comment in your report if you move away from them.
4. Keep all existing tests green; the new test should assert only sanity (best >= quota on every day), not exact numbers.
Report: files changed, table day / quota old->new / best / median, assumptions, open questions. Short.
