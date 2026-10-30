# An accessor's extra GEPs keep a field reloaded

Family: 4.6

**Symptom:** in `Length = Sqrt(v.x * v.x + v.y * v.y)` after `v.x = ...; v.y = ...;` the adds come out swapped
(ours `y*y + x*x`), and x is copied into the stack vector as an integer (`ldr`, then `vmov`) while y is loaded as a float.

**Try:** write the stores with fewer instructions. InstCombine forwards a store to a later load only within 6
instructions, and `pVehicle->GetForward().x` costs two GEPs per access, pushing the x store out of the window: x is
reloaded, ranks after y, and Reassociate puts it second. `OurFront.x = pVehicle->GetMatrix().xy; OurFront.y =
pVehicle->GetMatrix().yy;` matched in `CCarCtrl::SlowCarDownForOtherCar` (as `pedpath.cpp` reads them).
