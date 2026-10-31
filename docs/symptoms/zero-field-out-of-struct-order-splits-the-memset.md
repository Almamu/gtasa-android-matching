# A zeroed field cleared out of struct order stays out of the memset

Family: 4.3

**Symptom:** a loop that resets a struct's fields: the original clears a run of zeroed fields with a `vst1` that
starts one field later than ours (`0x1c` against `0x18`), and stores the field before it in a `strd` with its
non-zero neighbour; or ours pairs four constant stores into a `vld1`/`vst1` from the literal pool where the original
keeps `strd`s. Same size, the stores shuffled.

**Try:** move the odd field's assignment out of the run in program order. MemCpyOpt merges only zero stores that
follow each other in the source (any store of another value ends the run), and the memset it makes takes the line
of the run's second store, so the line table names that store (here `m_nAmmo`, after `m_animGroup`); which constant
stores are left over decides what the SLP vectoriser pairs. `CWeaponInfo::Initialise` matched with `m_nFlags = 0`
after `m_SkillLevel` instead of between `m_nWeaponSlot` and `m_animGroup`. Its second loop (a block with its own `i`
over the memset's code, the body's first `=` at the memset's column) clears `ms_aWeaponAimOffsets` field by field
and becomes one `__aeabi_memclr4`.
