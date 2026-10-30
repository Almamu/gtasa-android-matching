# A nested inline getter blocks cbz

Family: 4.4

**Symptom:** An inline is right everywhere except one `cmp r0, #0; beq` where the original has `cbz`, and only in
some of its users (`CEntity::UpdateRwMatrix` in `CWorld::Add` and `CWorld::RepositionOneObject`). Other users of
the same inline match.

**Try:** Look at what the inline calls. The DWARF lists no inlined `GetRwMatrix` in `UpdateRwMatrix`'s copies, but
our header computed `pRwMatrix` through `GetRwMatrix()`, an inline with its own null test. The nested inline's debug
values end up between the compare and the branch, so clang 5 doesn't form `cbz` (decompiling.md 4.4 has the
`DBG_VALUE` row). Computing the value in place (`&((RwFrame *)m_pRwObject->parent)->modelling`) matched both
functions, and no other unit changed. The same with `CRect::Width`/`Height`: written with
`CMaths::Abs`, the inner inline's `DBG_VALUE` stopped a `cbz` after `RenderArmorBar(...m_RectScreen.Height()...)` in
`CWidgetPlayerInfo::Draw`; the original's line table puts the `vabs` at `rect.h:44` (no `CMaths::Abs` inlined anywhere
in the unit), and `fabsf` directly matched with the whole build unchanged.
