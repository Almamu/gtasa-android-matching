# The first function to reference a COMDAT sets its FDE's position

Family: 4.10

**Symptom:** every function of a unit matches on arm64, but `.eh_frame` and `.eh_frame_hdr` differ: one kept COMDAT
function's FDE sits elsewhere among the unit's FDEs than in the piece (`Ped.cpp`: `~CEventSoundQuiet`'s, after
`GetBonePosition`'s in the piece, after `UpdateStatEnteringVehicle`'s in ours). Compare the FDE order of the grafted
object with the piece's, ignoring COMDATs the piece doesn't keep.

**Try:** clang lays functions out in the order it first creates them, so the COMDAT goes where the function that first
references it is defined. Move that function's definition to the original's position (its DWARF line): Ped.cpp's
`PlayFootSteps` (line 4761) right after `DoFootLanded` (4649). Functions already referenced earlier don't move in
`.text`. Same idea as `static-definition-position-sets-comdat-fde-order.md` for a static's destructor.
