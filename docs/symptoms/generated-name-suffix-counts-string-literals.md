# Generated name suffix counts the string literals

Family: 4.10

**Symptom:** a compiler-generated local function has another number in its name than the original's, so funcdiff
reports ours as "not in original" and the original's as missing. In `OSWrapperInt.cpp` the original has
`__cxx_global_array_dtor.42` and ours had `.44`. The bytes were the same.

**Try:** the suffix comes from one counter per module. Every internal name that collides takes the next number:
each distinct string literal (`.str.N`), each `__cxx_global_var_init.N`, and so on. So the number tells you how many
were created before it. List them with `-S -emit-llvm -O0 -Xclang -disable-llvm-passes`, then look for distinct
literals the draft has and the original probably didn't. In OSWrapperInt.cpp these were mutex names passed to
`OS_MutexCreate`, which ignores its argument, so the strings left nothing in the binary to check against. Passing
no name in two of them (`AND_BillingInit`, `AND_GameServiceInit`) gave `.42`. Which two is a guess, and the
comment says so.
