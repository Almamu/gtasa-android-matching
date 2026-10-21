**Symptom:** the original reads a member before an inlined call's loop of virtual calls and tests it afterwards. Ours
reads it after the loop. The loop calls virtual functions, so clang can't move the read above it.

**Try:** test the member first and duplicate the call in both branches:
`if (m_killStatus == 1) { Stop(); m_killStatus = 2; } else { Stop(); }`.
SimplifyCFG hoists the identical inlined stores into the predecessor and leaves the read before the loop
(`FxSystem_c::Update`).
