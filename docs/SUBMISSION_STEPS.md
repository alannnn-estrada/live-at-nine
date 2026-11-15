# Submission steps (human-only; everything else is done)

Deadline: Nov 15, 5:59 PM PST = 7:59 PM Mexico City. Plan: submit by 3:00 PM Mexico City.

1. Listen to the audio in the packaged game (voices, music beds, stamp/bell/applause, rain/crowd).
2. Phone-test `Saved/AndroidBuild25/LiveAtNine-arm64.apk` (copy to the phone, allow unknown sources). Optional for the jam; the Windows zip is the submission.
3. Record a 30-60 s gameplay video (gameplay in the first 5 s). Shot list:
   - 0-5 s: Recon, orbit the city and click a hotspot (a clip is filmed).
   - 5-15 s: Edit, drop 3 cards into OPEN / MIDDLE / CLOSE and set tones.
   - 15-22 s: GO LIVE: the clapperboard with your numbered beats snaps shut.
   - 22-40 s: the broadcast: an event (cat, hurricane, UFO), chat bubbles, headline, rating meter.
   - 40-50 s: Debrief: rating, one reason line per audience, the PASSED stamp.
   - 50-60 s: the front-page ending (The Fernwick Daily) and the title tagline "Edit the news. The city becomes what you air."
   The Windows package must be rebuilt from `develop` first (the last one, `Saved/Packages31`, predates rounds 6-12).
4. Upload `Saved/Packages<latest>/LiveAtNine_LiveAtNine.zip` (name must be `TeamName_GameName.zip`, under 1 GB):
   - butler: `butler push Saved/Packages<latest>/LiveAtNine_LiveAtNine.zip <itch-user>/<game>:windows`
   - or the itch web form. Then download it again and run it from another folder.
5. itch page: paste `docs/ITCH_PAGE.md` (English, controls, credits, AI disclosure). Add screenshots from `docs/art/`.
6. Devlog: post `docs/DEVLOG.html` (cumulative) or `docs/devlog/*.html` per day on itch.
7. Jam form (each field has its source):
   - Team name: LiveAtNine. Game name: Live at Nine.
   - Members + Epic account emails: yours (not stored in the repo).
   - AI tools used: `docs/TOOLS.md`. Third-party assets: `docs/THIRD_PARTY.md`.
   - Video link, devlog link, game link.
