# A token list parsed with `list[i++]`: the `++` column and a short advance when a search fails

Family: 4.11

**Symptom:** a parser loop over a flat token list (`rule = list[i]; switch (rule) { case A: key = list[i + 1];
i += 2; ... }`) with the right instructions but blocks in another order and a few bytes off. The line table puts
an extra column on each read, two or three characters after the array's `[`: the `++` of `list[i++]`. Reading the
original's paths also shows where a read sits inside a branch: in `PreprocessClothesDesc` the IGNORE_ADD and
EXCLUSIVE_ADD cases read their operand only when the search finds a free slot (`ignoreList[j] =
CClothes::ms_clothesRules[i++];` inside the `if`), so a full list advances `i` by one only (the not-found path stores
`i + 1`), a real difference from `i += 2`.

**Try:** `int32 rule = list[i++];` then `key = list[i++];` for each operand, as the columns say, and check each path's
final `i` in the original. `CClothesBuilder::PreprocessClothesDesc` matched (1416 to 1428) with this and two
line-table shapes in its second switch: the cutscene test nested (`if (bCutscene == true) { if (GetModel(k) == key)
... }`, lines 506 and 508 at two depths) and `if (comp != CLOTHES_HANDS) { ... } else SetModel(...)` (the texture
block's lines come before the `SetModel` line).
