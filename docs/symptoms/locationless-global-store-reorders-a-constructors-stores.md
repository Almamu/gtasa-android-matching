# A store to a static bool with no line of its own, in the wrong place among a constructor's stores

Family: 4.3

**Symptom:** Same size and instructions, but a constructor's (or any straight-line block's) independent stores come
out in a different order: whole groups swapped (vector `memset` stores before or after the `CRect` ones, the vtable
store earlier or later), with different registers. The optimised IR's member stores are already in the original's
order, and reordering the member assignments changes nothing. A store to a file-scope `static bool` sits among them;
after GlobalOpt it is an `i1` store with no debug location, so the line table doesn't show where it was.

**Try:** Move that global's assignment. The member stores end up independent of each other in SelectionDAG,
but the global's store is chained after every store before it in the IR, and that split decides the scheduler's
order for all of them. Look for
a gap in the line table: in `KeyboardControlsScreen::KeyboardControlsScreen` (MobileMenu.cpp) the body's first row
is a line after the opening brace's, so `bInputDialogActive = false;` goes first, before `m_fAnchorY = m_fScrollY =
0.0f;`, and the whole function matched (it had been put after that statement).
