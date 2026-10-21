**Symptom:** the unit's functions all match, but `make` says `.init_array` is 4 bytes short: the original has a
`_GLOBAL__sub_I_<unit>.cpp` and ours doesn't, because clang folded the global's constructor into constant data.

**Try:** find the store clang could fold and write it as a call. `CModelInfoAccelerator::Init` matched with
`m_FileName[0] = 0`, but only `strcpy(m_FileName, "")` (which clang still turns into the same byte store) keeps
`gModelInfoAccelerator`'s constructor dynamic, as in the original.
