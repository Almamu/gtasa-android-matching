# A MIN/MAX clamp's selects or branch need the DWARF's non-const statics

Family: 4.6

**Symptom:** a clamp written with the `MIN`/`MAX` macros on line constants becomes `vmin`/`vmax` (or one `vmax`) where
the original has a chain of `vcmpe`/`it lt`/`vmovlt` selects or a `vcmpe; it gt; vorrgt` branch, a few bytes longer;
no spelling of the clamp (macro argument orders, ternaries, `if`s, casts, const globals) gives the original's shape.

**Try:** the compile unit's `DW_TAG_variable`s typed plain `float` with a `_ZL` name and no location (see
`non-const-file-scope-constants.md`): use them as the clamp's bounds and steps, as `static float NAME = value;`. The
loads make each macro expansion's arms too costly for the first SimplifyCFG, so `MAX(0.0f, MIN(x, K))`'s two MINs
stay apart until InstCombine folds the outer compare into the first (three selects:
`CAEAudioEnvironment::GetPositionRelativeToCamera`, `MAX(0.0f, MIN(fDistToPlayer - AE_MIN_MIKE_DIST_TO_PLAYER,
AE_BOOM_MIKE_LENGTH))`), and a `MAX` written in an `if`/`else if` arm keeps its false edge as a branch into the
shared store (`CAEWeatherAudioEntity::UpdateParameters`, `sfOldFreqLeft = MAX(sfOldFreqLeft -
AE_WIND_FREQ_STEP_DOWN_SIZE, 1.0f)`). The DWARF lists them in first-use order, which helps tell which value is which.
