# arm64: a product's operand order shows in the line table's columns

Family: 4.6

**Symptom:** arm64 only (armv7 already matches): the same instructions with two loads or conversions swapped
(a global's GOT load before or after a member's `ldr s`, an `scvtf` of an `int` before or after a call), or two
registers swapped around an `fmadd`/`fmul`. The line table gives each load its own column on the statement's line.

**Try:** write the operands in the order of their columns (`lines.py --cols`): `m_fElapsedTime * m_fRate` for
`m_fRate * m_fElapsedTime`, `nLines * m_fTextHeight`, `RsGlobal.screenWidth * CCamera::m_f3rdPersonCHairMultX`,
`m_fScaleX * (RsGlobal.screenWidth / 640.0f) * m_fTouchLimit` for `m_fTouchLimit * (m_fScaleX * ...)`, an `a = a - b`
for `a -= b` when the left operand's address is computed first, `FrontEndMenuManager.m_PrefsLanguage !=
MobileSettings::Get(...)` with the compare's sides swapped. Fixed 17 functions in FrontEnd and Animation
(`docs/journal/2026-11-04-1648-arm64-b5-frontend.md`). An index written before the pointer
(`n - 1 + (T *)p`) put the count's load first where `p[n - 1]` didn't (`CAnimBlendNode::GetEndTranslation`).
