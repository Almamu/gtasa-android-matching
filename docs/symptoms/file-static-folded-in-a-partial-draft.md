# File static folded in a partial draft

Family: 4.10

**Symptom:** in a draft that holds only part of a unit, a function is missing loads of a non-const file-scope or
function-local static, a test on it (`DirectionIsLooking == 3`), or a range check that depended on it (a `< 0` clamp
of a `uint32` converted to float); stores to such statics vanish from initialisers (`CCam::Init` 420 bytes against
456).

**Try:** nothing in the partial file writes the static, so GlobalOpt treats it as a constant. Measure with the
unit's other writers present, or add a temporary writer outside the blocks (`void dummy() { gStatic = opaque(); }`)
and drop it before committing: `CCam::ProcessDWBustedCam1` (`gTimeDWBustedCamStarted`), `CCam::Process_FollowPed_SA`
and `CCam::Process_AimWeapon` (`DirectionIsLooking`) in Camera.cpp's split drafts.
