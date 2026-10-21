**Symptom:** a small `switch` matches instruction for instruction except for the literal-pool loads: the pool entries
for one case come before another's (ours follows a different block order than the original's, which is in the order of
use).

**Try:** add the case the original lists but does nothing for (`case 0: break;`): it changes the switch's block order.
`CConversations::Update`'s switch on `m_AwkwardSayStatus`.
