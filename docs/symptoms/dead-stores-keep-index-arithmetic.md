# Overwritten stores keep their index arithmetic on their own lines

Family: 4.3

**Symptom:** a run of byte stores through `buf[len - k]` won't merge or schedule like the original on either build, and
the line table puts the address arithmetic on earlier lines than the stores (`add`/`asr` at lines 27 to 29, column 2,
the `strb`s at 62 to 64, column 21), lines that have no store of their own.

**Try:** the earlier lines are stores to the same bytes that DSE removed: GVN reuses their index values, which is what
moves the addresses and chains. `FxManager_c::LoadFxProject` writes `.txd` first (`txdFilename[len - 3] = 't';` and so
on), then `PC.txd` over it, and matched on both builds, which replaced a FAKEMATCH on armv7 (#372).
