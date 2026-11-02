# A constant array copied by a loop: one vector constant, not a memcpy

Family: 4.5

**Symptom:** a small local array with a constant initialiser is copied into a member by a one-line loop. The original
stores it as one vector constant from the literal pool (`adr; vld1.64; vst1.8`), and the DWARF's loop counter is 0,
then 1 after the store. The plain copy (`key[i] = temp[i]`) is a `memcpy` loaded from `.rodata` in ours; unrolling it
by hand gives the bytes, but the counter then steps by the unroll factor (`=+0 =+4` in `tools/dwcmp.py --loclists`).

**Try:** a copy whose load and store don't share a stride. LoopIdiomRecognize turns a same-stride load and store
into a `memcpy` (`isLegalStore` in `build/clang-r15c-src/llvm/lib/Transforms/Scalar/LoopIdiomRecognize.cpp`). Any
other copy is left to the loop vectorizer, which makes it one 16-byte iteration (the `i` of 0, then 1) and folds the
load from the constant into a vector constant. `CAEStreamTransformer::Initialise` (#440) matched, with the DWARF, with
the array written last byte first and `key[i] = temp[15 - i]` (the store at the `=`'s column). `key[15 - i] =
temp[i]` gives the same code but puts the store at another column. Building the file with `-fno-builtin` also
matches, which the binary can't tell apart from the reversed copy.
