# A DAG-merged store hides its other stores' lines

Family: 4.3

**Symptom:** a run of member stores matches only in an order the line table seems to contradict, around a merged
store (a `vst1` of four floats, a `str` of four bools): the lines between two known stores have no code.

**Try:** a store merged by the DAG (`MergeConsecutiveStores`) carries the line of its lowest-offset store only; the
others' lines are the free lines the line table leaves. Count them: they bound how many of the merged stores can
follow the one with the line. Then try every placement the free lines allow (generate the variants and compile them
in parallel: each takes under a second with `GTASA_CLANG=linux`). In `CCamera::Init` (#576) the four bools at
0x3e-0x41 merge at `m_bVehicleSuspenHigh`'s line 3988, two lines above the next known store, so at least two of the
other three bools come before it; with them there, all 144 placements of the bools and orders of the three Z extras on
3996-3998 match, and with all three bools after it (as earlier attempts had them) the DAG merges the wrong four floats.
