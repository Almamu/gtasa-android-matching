**Symptom:** a minimum or maximum written as a ternary compiles to the right compare, but the conditional move is
inverted (`it lt; movlt` against the original's `it gt; movgt`), so the registers or literal pool entries swap; or
a select of two strings (`fire_large`/`fire_med`) loads the other one as the default.

**Try:** swap the ternary's operands and its comparison: `a < b ? a : b`, `b > a ? a : b`, `a <= b ? x : y`
compile differently even though they're equal. The same function may need different forms in different places:
`CFireManager::StartFire`'s generation limit matched as `num < max ? num : max`, `CFire::ProcessFire`'s merge of two
fires' generations as a minimum selecting between the two fires (`this < other ? this : other`), and
`CFire::CreateFxSysForStrength`'s effect name as `m_Strength <= 2.0f ? "fire_med" : "fire_large"`.
