**Symptom:** two virtual calls (`m_pSubTask->GetTaskType()` twice) run before a null test of a member that was loaded
with them (`ldrd r0, r5, [r4, #8]` ... `cbz r5`), though the line table puts the test (line 817) before the calls
(lines 820-821) and calls can't move above a branch.

**Try:** the same calls in both arms of the test, so SimplifyCFG hoists them: the DWARF had two lexical blocks with
an `iSubTaskType` local each (lines 820 and 834). `CTaskComplexSmartFleeEntity::CreateNextSubTask` matched with
`if (m_pFleeEntity == NULL) { const int iSubTaskType = ...GetTaskType(); switch (...GetTaskType()) {...} } else
{ the same two calls, then the real switch }`; its one tail call to `CreateSubTask` then stays out of line.
