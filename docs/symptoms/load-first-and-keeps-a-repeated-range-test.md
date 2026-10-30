# A repeated range test kept only when the `&&` tests the member first

Family: 4.2

**Symptom:** a run of `if (randNum < X && m_pInfo == NULL)` tests whose thresholds all fold to the same constant: the
original tests `cmp r4, #0x63` again in each `if`, and its block loads the member *before* that compare (`ldr r0,
[r5]; cmp r4, #0x63; bgt; cbnz r0`). Ours loads after the compare and jump threading skips the later tests (the
function comes out 4 bytes short).

**Try:** test the member first: `if (m_pCurrInteriorInfo == NULL && randNum < 100 - probAtSink)`. The cheap compare
is then speculated into an `and` with the loaded test, which jump threading doesn't thread through, and codegen
still branches on the compare first (`CTaskInteriorBeInHouse::GetInfoForPedToUse`). Rewriting the thresholds alone
(`<= 99`, sums in other orders, `100 - probAtSink`) didn't help. The DWARF's constant locals (`probInChair` has
`DW_AT_const_value 10`, so it is never reassigned) told which probability the gang test changes.
