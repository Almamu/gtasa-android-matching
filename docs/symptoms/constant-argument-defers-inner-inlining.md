# A constant argument inlines a helper into its callers and keeps another out of it

Family: 4.4

**Symptom:** an inline helper the original emits as a weak COMDAT and calls out of line (`blx`) is inlined into one
of our callers at a call site that passes a constant (`NULL`, `0`); the helper's own copy, in turn, calls a smaller
inline function the original inlined into it (`-Rpass-missed=inline` says "Cost of inlining ... increases the cost of
inlining ... in other contexts", clang's deferral). The original passes the constant too (`movs r0, #0` before the
`blx`).

**Try:** pass a value the inliner can't see as a constant but later passes fold to it, such as the slot the caller
has just cleared (`HandleTextureEnhancements(RenderState.texRaster[RenderState.activeTexUnit])` right after
`RenderState.texRaster[...] = NULL`, in `_rwOpenGLSetRenderState` and `_rwOpenGLSetRenderStateNoExtras`,
barstate.cpp): the call site's cost goes up, the deferral no longer applies, `HandleForceZOff(0)` is inlined into
`HandleTextureEnhancements` and the callers still pass `0`. The DWARF can't tell the argument's expression apart;
check with `-Rpass=inline -Rpass-missed=inline -Rpass-analysis=inline`.
