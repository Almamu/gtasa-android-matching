# arm64: four member updates on one row are a constructor assignment

Family: 4.3

**Symptom:** armv7 matches, but on arm64 the original loads a `CRect`'s four members together (`ldp s0, s3; ldp s2, s1`),
adds or subtracts and stores them back with two `stp`, where ours loads, updates and stores each member in turn (four
`ldur`/`stur` pairs) and is 16 bytes longer. The line table gives all of the original's instructions one source line,
with the store at the `=`'s column.

**Try:** one assignment of a temporary: `RectScreen = CRect(RectScreen.left + fPadding, RectScreen.bottom + fPadding,
RectScreen.right - fPadding, RectScreen.top - fPadding);` instead of `RectScreen.left += fPadding;` and so on. The
temporary's members are all computed before the copy stores them, so the loads pair up. The inlined constructor leaves
no instructions, so the DWARF doesn't list it. `CWidgetListShop::Draw` (line 124).
