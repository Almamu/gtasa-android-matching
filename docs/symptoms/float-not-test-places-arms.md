# A float tested with `!` lays the arms out the other way

Family: 4.2

**Symptom:** An `if`/`else` on a float being zero has the same arms as the original, but the `then` arm falls through
in ours (`bne` to the `else`) where the original branches to it (`beq`) and places it after the `else`, so registers
and addresses differ from there on.

**Try:** Write the test as `if (!f)` instead of `if (f == 0.0f)` (or the reverse): the conversion to bool gives
`fcmp une` with the arms swapped, and LLVM's floating-point branch heuristics then predict the other arm.
`_rpGeometryNativeWrite`'s byte bone-weight loop (native.cpp) matched with `if (!boneWeights->w3) { ... * 255.0f
} else { normFactor ... }`; `== 0.0f`, `0.0f == x`, `== 0` and `<= 0.0f` didn't. The line table had the `255.0f` arm
first, so the source order stays as written.
