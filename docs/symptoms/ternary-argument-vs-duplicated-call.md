# A ternary in a call's arguments where the original duplicates the call

Family: 4.3

**Symptom:** a call (or a `new` with an inlined constructor) whose argument depends on a condition comes out
shorter than the original, or with the chosen value computed late: ours selects the one differing argument right
before the call (`it ne; movne`), while the original either repeats the whole call per value (220 bytes more in
`DownloadScreen::Render`) or picks a reference argument's address early and keeps it in a register across the other
arguments' calls (an `RsGlobal` reload in ours goes missing in `KeyboardControlsScreen::Render`).

**Try:** an `if`/`else` with the whole statement in each arm, and let SimplifyCFG merge what it can:
`if (CurrentDownloadingError == 4) PushScreen(new YesNoScreen("FES_DLE", "FES_R81", ...), false); else
PushScreen(new YesNoScreen("FES_DLE", "FES_RTY", ...), false);` and `if (m_nAdjustmentMode == 1)
CSprite2d::DrawRect(m_RectOnFoot, ...); else CSprite2d::DrawRect(m_RectInCar, ...);` (`MobileMenu.cpp`). The line
table helps: in the second, the two address computations are attributed to the rects' own lines.
