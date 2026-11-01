# A block placed elsewhere though every branch matches: a tie in block frequencies

Family: 4.2

**Symptom:** a same-size function differs only in where one shared block (a call two branches tail-merged into one)
is laid out: right after the first test that reaches it in the original, further down in ours. Rewriting the
conditions (`||`, `&&`, else-if, inverted) changes nothing.

**Try:** check whether it's a tie before rewriting more. Add `!prof !{!"branch_weights", i32 51, i32 49}` to the
first test's branch in our optimised IR (`-S -emit-llvm -Xclang -emit-llvm-uselists`, edit, `tools/cc.sh --c f.ll
f.o -Xclang -disable-llvm-passes`): if that gives the original, MachineBlockPlacement rejected the fallthrough
because another predecessor's edge into the block is exactly as hot as the threshold (`hasBetterLayoutPredecessor`
compares with `>=`, on integer frequencies scaled so the function's rarest block is 8). The original's frequencies
round differently, so the difference is in some other branch's weights in the function (whatever sets the rarest
block), not at the block. `-mllvm -view-machine-block-freq-propagation-dags=integer -mllvm
-view-bfi-func-name=MANGLED` writes the frequencies as `.dot` files (with `TMPDIR` pointed at the scratch folder;
it then tries to open a viewer). `CPlayerPed::ProcessControl`'s `ClearLookFlag` block at line 962: still open.

Many ties at once: `CWeather::Update` had about ten cold paths inline (both inlined `UpdateWeatherRegion` else-chains,
`ForcedWeatherType < 0`, `CloudCoverage +=`, lightning else paths) that the original lays out at the end; the
`-debug-only=block-placement` trace showed each rejected as a `non-cold CFG conflict` at exactly the threshold
(`F/6 * 0.8` against `2F/3 * 0.2`). Rebuilding the rest of the function from the DWARF (its locals, blocks and the
heat haze code's shape) changed the rarest block and every one of them fell into place.
