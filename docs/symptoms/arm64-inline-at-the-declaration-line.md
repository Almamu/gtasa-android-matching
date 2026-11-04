# arm64: where an inline is called, from the DWARF's inlined-call line

Family: 4.4

**Symptom:** arm64 only: an inlined helper's code (a clamp's `fminnm`/`fcsel`, a coordinate conversion's
`fnmsub`/`fdiv`) is scheduled before or after the surrounding call's argument set-up in the other order, with
registers swapped around it; armv7 matches either way.

**Try:** read the `DW_TAG_inlined_subroutine`'s call line (`tools/locals.py`): it says which statement called the
inline. In `StatsScreen::Render` the DWARF has `Clamp` inlined at `percent`'s declaration line (3957), not at the
`DrawSlider` call (3958): `float percent = Clamp(CStats::GetStatValue(...) / 1000.0f, 0.0f, 1.0f);`. In
`MenuScreen::DrawTextDirect` both `ScreenToMenu` calls are inlined at the return's line (1293), after the two
locals' lines (1290, 1291, `[no location]`): the locals hold the screen positions and the conversion happens in the
`return`. Both matched (MobileMenu.cpp, #1774).
