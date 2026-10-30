# Clamps kept as branches, tail-merged across switch cases

Family: 4.6

**Symptom:** a function whose cases end in `if (x < MIN) x = MIN;` clamps: the original keeps them as branches
(`vcmpe; bge` to a shared return, the constant loaded into a register before a jump to one merged tail, or an
`it gt; vmovgt` triangle), ours makes `vmax`/`vmin` and is a few bytes shorter. In the DWARF, the function's named
constants are `DW_TAG_variable`s of plain `float` (not `const float`) with no location, listed before the real
locals (`fModifier` last), and the cases have no `DW_TAG_lexical_block` although they declare them.

**Try:** non-const function statics, `static float NAME = value;`, declared in the cases without braces (a static
can be jumped over). Clang loads them; GlobalOpt folds them only after the early SimplifyCFG, so the clamps aren't
speculated into selects. A value used with `fModifier -= NAME * ...` may need to be negative with `+=` instead: the
`fadd`'s operand order decides whether two cases' tails merge (`CStats::GetFatAndMuscleModifier`: the jump and
take-damage multipliers). See `non-const-file-scope-constants.md` for the file-scope form.
