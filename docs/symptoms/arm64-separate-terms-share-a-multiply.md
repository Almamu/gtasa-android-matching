# Two terms of a sum share a multiply that one term with a sum of sizes doesn't

Family: 4.7

**Symptom:** arm64 computes `a * b` twice, once in an inlined callee and once as `mul w10, w10, w8` further on, where the
original has one `mul` and a `madd w10, w11, w10, w13` (`(a * b) * K`) outermost in the sum; 4 bytes longer and a long
stretch of renamed registers. A local for the product shares it but puts the sum in another order.

**Try:** write the size as two statements, not one with `(sizeof(A) + sizeof(B))`: `n * c * sizeof(RwReqEntry)` and
`n * c * sizeof(RwScopeTrace)`. The multiply then has two users before Reassociate, which treats it as a leaf and
factors them, instead of breaking the chain into `(c * K) * n` (`RxLockedPipeUnlock`). `tools/idiff.py` shows the
second `mul`; look at which operand it starts from in the optimised IR.
