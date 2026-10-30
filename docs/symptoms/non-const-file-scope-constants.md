# Clamp kept as a branch with the wrong operand tied

Family: 4.6

**Symptom:** a `MIN`/`MAX` clamp whose store is shared by both arms of an `if`/`else` (so it isn't a `vmin`/`vmax`)
has the same size as the original but the other operand in the callee-saved register: ours computes the sum into
`s16` and conditionally moves the constant in (`vmovge s16, s0`), the original loads the constant into `s16` and
conditionally moves the sum (`vmovlt s16, s0`). Registers shift elsewhere too (here a constant moves to `s20`, so the
prologue pushes `d8-d10`). No form of the clamp (macro, ternary, `if`, swapped operands, `CMaths::Min`) changes it,
because the literal arm of `?:` is an empty block that the first SimplifyCFG removes, so the empty block left over is
always the sum's.

**Try:** look for file-scope variables in the compile unit's DWARF (`DW_TAG_variable` children of the
`DW_TAG_compile_unit`). If they're typed plain `float` (not `const float`) and carry a `_ZL` linkage name, the
original used non-const `static float` tuning values: clang loads them, GlobalOpt only later folds them to constants,
so both arms of the `?:` are emptied in the same SimplifyCFG run and the sum's is removed instead. Declaring them as
`static float NAME = value;` (a `const` one is folded by the front end, like a literal) matched
`CAEPedAudioEntity::UpdateJetPack` (`AE_JETPACK_ROAR_MAX_FREQ` and the rest). A derived value such as
`AE_JETPACK_THRUST_FREQ_RANGE = MIN_FREQ - MAX_FREQ` explains an odd constant (`-0.069999993f`). To test such an
idea before you look for the source: edit the function's IR (`-S -emit-llvm`) and compile it back with
`tools/cc.sh --c f.ll f.o`. **Also:** a `1.0f`
kept in a scratch register and selected (`it eq; vmoveq s16, s0`) where the original holds it in `s16` from the
entry and conditionally moves the other value in: `CAESound::GetSlowMoFrequencyScalingFactor` matched with the
DWARF's `static float AE_SLOW_MO_FREQ_SCALING_FACTOR = 0.5f;` and early returns (`if (GetUnpausable()) return 1.0f;`,
then `return AE_SLOW_MO_FREQ_SCALING_FACTOR;` inside the slow-motion test when the camera mode isn't 46,
`return 1.0f;` last).
