**Symptom:** a multiply or add has its operands the other way round (`vmul s0, s8, s0` where the original has
`vmul s0, s0, s8`), and swapping the operands in the source changes nothing.

**Try:** check for compound assignments. Clang evaluates the right-hand side of `a *= b` before it loads `a`,
Reassociate ranks loads by their position, and it orders a commutative operation's operands by rank whatever the
source says. Write `m->right.x = m->right.x * scale->x;` instead of `m->right.x *= scale->x;` (`RwMatrixScale`,
`RwMatrixTranslate`), or move the statement that loads first.
