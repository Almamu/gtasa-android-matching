**Symptom:** the original computes the same bit field twice, once as `ubfx` for a test and again as `lsrs; and` for
a call argument, while ours keeps the first result in a register (and allocates registers differently around it).

**Try:** check the DWARF's locals: if there's no variable for it, write the expression at each use instead of
keeping it in a local. `CVehicleModelInfo::ChooseComponent` matched with `(m_compRules >> 12) & 0xf` written three
times in `if (rule && IsValidCompRule(rule)) ChooseComponent(rule, ...)`.
