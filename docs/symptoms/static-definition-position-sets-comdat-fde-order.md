# Moved source order fixes FDE order: where a static's definition sits

Family: 4.10

**Symptom:** every function of a unit matches, but `.eh_frame` and `.eh_frame_hdr` differ because a COMDAT destructor's
FDE sits earlier than the original's.

**Try:** move the definitions of the statics with destructors. The COMDAT is created when the static's initialiser
references it. `batexdb_runtime.cpp`'s `TextureDatabaseRuntime` statics go after `TextureDatabaseEntry::Delete`, before
`GetEntry`, the position the piece's FDE order shows.
