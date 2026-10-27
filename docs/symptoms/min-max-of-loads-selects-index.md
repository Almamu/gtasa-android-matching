**Symptom:** the original loads both values once and picks the smaller and larger with `cmp; it hi; movhi` on the
loaded registers; ours compares, selects the array index (`movlo r2, r5`) and loads the chosen element again.

**Try:** load the values into the locals first and order them there (`index1 = v[j]; index2 = v[(j + 1) % 3];
if (index1 > index2) swap`) rather than `index1 = RwMin(v[j], v[k]); index2 = RwMax(v[j], v[k]);` over the array:
clang sinks a select of two loads into a load of a selected address (`_rpTriStripMeshCreate`,
`wip/RWMBR/SDK/world/bameshop.cpp`).
