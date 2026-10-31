# A constant local the DWARF puts at function scope is a function-local static

Family: 4.11

**Symptom:** a named constant (`LIMIT_RC_PLANE_FORM_LIFT`) is listed by `tools/locals.py` at the function's own scope,
with no location, although it is declared inside a nested block; in the raw DWARF it's the subprogram's first child,
before the parameters. With it written as a `const float` local, our SimplifyCFG speculates the guarded division
(`if (x > LIMIT) y = LIMIT / z;`) into a `vdiv` and a select (`it gt; vmovgt`), where the original branches around the
`vdiv`.

**Try:** `static float LIMIT = 0.004f;` in the block. LLVM 5 emits a block-scope static at the subprogram, and since
nothing writes it GlobalOpt folds it late (so it has no location); until then the division needs a load as well,
which stops the early SimplifyCFG from speculating it. `CVehicle::FlyingControl`.
