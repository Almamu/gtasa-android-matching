# A clamp in the caller, not in the inlined callee

Family: 4.11

**Symptom:** an inlined setter's clamp (`cmp r0, #0x64; it ge; movge r0, r5`) matches in one function, but the
setter's other users (or its out-of-line copy) then come out with a clamp the original doesn't have, or the reverse.

**Try:** look at the clamp's line in the line table: in `DownloadThread` the `cmp #0x64` is on line 487 of
`MobileMenu.cpp`, the caller's own line between the percentage (486) and the `UpdateDownload` call, not on the
inlined `DownloadScreen::SetPercentage`. So the clamp is `if (downloadPercent > 100) downloadPercent = 100;` in
`DownloadThread`, and `SetPercentage` is a plain `curPercent = with;` (which `MobileMenu::UpdateDownload`'s
out-of-line copy needs).
