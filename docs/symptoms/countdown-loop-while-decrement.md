**Symptom:** a loop over an array from its end: ours counts the index down with `subs; cmp; blt`, the original
counts a negated counter up to zero (`rsbs r2, r2, #0` before the loop, `cbz r2` as the test).

**Try:** `int32 i = m_number; while (i--) { ... [i] ... }` (or `for (i = n - 1; i != -1; i--)`) instead of
`for (i = n - 1; i >= 0; i--)`. `CVehicleModelInfo::CLinkedUpgradeList::FindOtherUpgrade` matched that way.
