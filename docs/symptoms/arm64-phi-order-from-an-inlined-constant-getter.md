# Fallback constants come from an inlined getter, not the ternary

Family: 4.9

**Symptom:** arm64 only: after an inlined `m_pMat ? m_pMat->GetUp() : <constants>`, the registers of the three
components are swapped against the original (`ldp s5, s3` / `ldr s4` against `ldp s5, s4` / `ldr s3`, and the
`fmov`s of the fallback in another order). Editing the IR, the order of the join's three phis is all it takes. The
source of the constants isn't in the DWARF: an inlined call that left only constants has no
`DW_TAG_inlined_subroutine`.

**Try:** look for an inline the class declares and nothing seems to define. `CSimpleTransform::GetUp()` is declared
in every compile unit (Placeable.h:50, right after `GetForward`) with no out-of-line copy: with
`{ return CVector(0.0f, 0.0f, 1.0f); }` and `m_transform.GetUp()` as `CPlaceable::GetUp`'s fallback, as its
`GetForward` has, `CHeli::ProcessControl` and `CClouds::MovingFogRender` match. Other copies of a temporary (a cast
through a reference, `* 1.0f`) also change the bytes, which is what pointed at a call there; why the extra temporary
changes the phi order wasn't traced (**unconfirmed**: an HFA's temporary and SROA's promotion order, as in
`arm64-only-quick-path-allocas-flip-a-join-phi-order.md`).
