# T16 Broadcast overlay layout (agent: UI)

The latest PIE run shows the T15 headline, ticker, chat bubbles, and meter. The 2-line headline currently overlaps the chat and leaves the ticker partly hidden at the bottom. Fix the layout using the existing `ULanBroadcastOverlay` and house UI helpers only, touching only `Source/*/UI/*`. Keep the headline readable, keep ticker and chat visible at 16:9, and avoid adding assets or dependencies. Report the exact visual changes and what main must verify in PIE. This is a layout task; no new tests are needed.
