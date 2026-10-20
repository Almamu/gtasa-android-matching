**Symptom:** the DWARF has the same loop variable in two sibling scopes (an `if` body and its neighbour), but the
original has one loop; writing a loop in each branch leaves ours with two copies.

**Try:** one loop after the `if`, with its own `for` scope; the declaration in the `if` body is unused
(`letter_count` in `CMenuManager::SaveStatsToFile`). A local the DWARF lists and the code never touches is still
worth declaring.
