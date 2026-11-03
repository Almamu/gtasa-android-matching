# A shared ternary block keeps an `ite` diamond

Family: 4.2

**Symptom:** the original ends with one tail call whose argument comes from `cmp; ite eq; movweq #A; movne #B`. That
is an if-converted diamond of phi copies with no line-table rows of their own. Every `if`/`?:` spelling of that last
choice gives a select instead (`movw #B; cmp; it eq; movweq #A`). Moving the IR into branches only matches with
`-mllvm -arm-atomic-cfg-tidy=0`, because the SimplifyCFG passes speculate an empty single-predecessor block into a
select.

**Try:** let one of the two values come from a block that another path also reaches, often a ternary in a later
`else`. That block has two predecessors, so `SpeculativelyExecuteBB` doesn't apply and the branch reaches codegen.
`CTaskComplexEnterCarAsPassengerWait::CreateFirstSubTask` (#1229) matched with `else if (NULL == m_pWaitForPed &&
m_pTargetVehicle) return CreateSubTask(ENTER_TIMED); else return CreateSubTask(NULL == m_pTargetVehicle ? FINISHED :
GO_TO_POINT);`. Its FINISHED for no wait and no target comes through the wait side's ternary. The line table had
pointed there all along: both tests on one line, the first at the `&&` column and the second at the condition's start.
About 80 hand-written shapes had missed it. It was found by enumerating every if/else/ternary tree over the two
members (2,400 sources, depth 2) in a cut-down file of a few stub classes. Each compiled in half a second with
`tools/cc-debug.sh`, and 24 matched. The line table then picked the source among them.
