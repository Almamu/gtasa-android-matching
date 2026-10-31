# Count a global's GOT loads: one per mention in the source

Family: 4.9

**Symptom:** a long loop is hundreds of bytes short, with a smaller frame, and the code is otherwise close: the
original's preheader loads a global's address from the GOT dozens of times and spills each copy to its own stack
slot, ours fewer times. Each source mention of a global gets its own PC-relative GOT load (the PIC labels keep
them apart, so no pass merges them) and MachineLICM hoists each one out of the loop, so counting the `GOT->X`
references per symbol (`tools/anno.py`, `grep -o 'GOT->[A-Za-z_0-9]*' | sort | uniq -c`) against ours counts how
often the source names `X`.

**Try:** spell the global out where the original does. `CMenuManager::DrawStandardMenus` (Frontend.cpp) had a
`sMenuEntry *pEntry = &aScreens[CurrentScreen].m_aEntries[OptionLoop]` local the DWARF doesn't have: writing
`aScreens[CurrentScreen].m_aEntries[OptionLoop]` at each use gave the original's 34 `aScreens` loads and 0x250 frame
(8144 to 8548 bytes of 9016), and the `TheText` count (66 against 49) gave away that each ON/OFF option is an
`if`/`else` with two `TheText.Get` calls, not one `Get(flag ? "FEM_ON" : "FEM_OFF")` (8676 to 8972).
