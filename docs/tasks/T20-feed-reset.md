# T20 Broadcast feed reset on phase transition (agent: ui)

Review T17 follow-up. Today the feed reset (ticker, headline, chat, meter) and the 2x-speed restore happen only while the Broadcast screen is the visible one; opening Settings/Pause during Broadcast, or leaving Broadcast by SkipBroadcast, leaves stale state, and re-entering Broadcast can show the previous day's feed.

Do: in `Source/*/UI/*` only, reset the feed state and speed on the `OnPhaseChanged` transitions into and out of Broadcast (bind in `ULanUiManager`, independent of which screen is visible). Pause during Broadcast must keep the current feed (do not clear on pause, only on phase change). No new widgets, no text keys, no assets.
Check: builds clean; add a short manual repro to your report (Broadcast -> Settings -> Resume; Broadcast -> Skip -> next day's Broadcast starts empty). Do not launch the editor.
Report: files, cause, what main must verify in PIE.
