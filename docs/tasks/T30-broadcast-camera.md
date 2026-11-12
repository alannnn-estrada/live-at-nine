# T30 Broadcast camera: push in on every event (agent: world)

Context: read AGENTS.md, docs/GAME_DESIGN.md (§7 patterns, Broadcast), Source/LiveAtNine/World/LanReconPawn.{h,cpp}, LanEventPlayer.{h,cpp}, Source/LiveAtNine/Core/LanGameMode.cpp (read only).
Goal: during Broadcast the camera must make the WORLD the star. Today it sits on the same wide orbit view as Recon. Add a broadcast camera director on the recon pawn (the pawn's camera is the view target):
1. `ALanReconPawn::BeginBroadcastFocus(const FVector& Point, float InDistance, float InYawOffsetDeg)`: remembers the current home view once (focus, distance, yaw, pitch), then smoothly (slower than the recon interp, ~2.5-3.5/s) moves to look at `Point` from `InDistance` (suggest 1100-1500), pitch ~35-40 deg, yaw = home yaw + offset. While focused, add a very slow drift (a few degrees of yaw over the beat) so the shot is never static. Must work even though the pawn is not "active" for player input (input stays disabled in Broadcast; only the director drives it). It ignores the pan radius clamp.
2. `ALanReconPawn::EndBroadcastFocus(bool bWide)`: smoothly returns to the remembered home view (bWide=true) and clears the remembered state. Calling Begin again while already focused must NOT overwrite the stored home view.
3. `ALanReconPawn::IsBroadcastFocused() const`.
4. `ALanEventPlayer::GetDistrictCenter(FName District, FVector& Out) const` (true if known; uses DistrictCenters). Also expose the pattern's rough radius if cheap (optional).
5. Keep the existing camera shake working on top of the focused view; do not break Recon orbit/pan/zoom or the Recon tick gating (tick may need to stay on while focus is moving; turn it off when settled).
Files: Source/LiveAtNine/World/* only. main wires the GameMode (BeginBroadcastFocus on each beat start with the district centre, EndBroadcastFocus when the beat finishes / phase leaves Broadcast), so do NOT edit Core.
No editor. No new colours/assets.
Done when: compiles (main builds); parameters are UPROPERTY(EditAnywhere) where tuning is sensible (focus distance, pitch, speed, drift); short report of the API and what main must check in PIE (Broadcast shot per district: Harbor/Downtown/Suburb centers are x=-900/0/900).
Report: files changed, assumptions, what main must do in the editor, open questions. Short.
