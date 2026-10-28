# Serialize member loaded after the data fence

Family: 4.9

**Symptom:** in an inline `Serialize()`, the original loads a member (`ldr r0, [r4, #0xc]`) after the
`UseDataFence`/`AddDataFence()` test and just before the `malloc` copy of `SaveDataToWorkBuffer`, where ours loads it
before the fence into a callee-saved register (or the other way round).

**Try:** a load after the fence means the member is passed directly (`SaveDataToWorkBuffer(&m_animID, 4)`); a load
before the fence means a block-scoped copy (`{ int animID = m_animID; ... SaveDataToWorkBuffer(&animID, 4); }`).
Both occur in one unit: `CTaskComplexFallAndGetUp::Serialize` saves its members directly, while
`CTaskComplexFallAndStayDown::Serialize` copies them first (`TaskJumpFall.h`). Bitfields always go through a copy.
