**Symptom:** every function matches and `.text` is identical, but `.ARM.extab` and `.ARM.exidx` differ (a few dozen
bytes): a weak inline function's unwind table (a template destructor registered with `atexit`, say) lands before
the unit's main `.ARM.extab` instead of after it.

**Try:** move the global's definition. The assembler numbers sections as they're first used, so a global with a
destructor defined at the top of the file emits the destructor's section before any function of the main `.text`
needs an unwind table. `RQES2Shader.cpp` matched with `pixelShaders`/`vertexShaders` defined just before their first
user (`GetCompiledShaderWithCode`) instead of above `ES2RQShaderBinding::Setup`. Compare the section order with
`llvm-readelf -S` of `build/obj/<unit>.o` against the piece's (sizes identify them).
