# Two arms of an if-chain merged, the third if-converted

Family: 4.3

**Symptom:** an `if / else if / else` sets the same locals in each arm. The original keeps one arm as its own block
and shares a tail between the other two: line 0, an add with a phi of the two arms' constants. Ours turns that one
arm and one of the others into `it eq` selects (`vmoveq`, `moveq`, a two-entry constant table) and leaves the third
arm alone.

**Try:** move the statement that only two of the arms have to the end of those arms. SimplifyCFG sinks common code
from the end of the predecessors, so a final statement the third arm lacks keeps that arm out of the merge. In
`CAECollisionAudioEntity::ReportWaterSplash(CPhysical *, float, Bool8)`, the ped and default arms needed
`fEventVolume += ...` after `OoshTimeMs`, `fFrequencyScaling` and `OsshCategory`. The vehicle arm doesn't change the
volume. The line table agrees: the volume adds are on the arms' last lines (507, 521).
