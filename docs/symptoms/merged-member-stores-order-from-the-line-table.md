# Member initialisations merged into other `strd`/`vst1` groups: their order from the line table

Family: 4.3

**Symptom:** an `Init`-style run of member stores has the same instructions but merged differently: a `vst1` over
four floats starting at another member, a `strh` of two bool members placed earlier or later.

**Try:** list every `this`-relative store with its line (`tools/anno.py -l`) and give each statement the line of the
store it appears in: a store merged into another statement's `strd` shows no line of its own, so the gaps in the line
numbers are where those statements were. `CCam::Init` matched with `BetaSpeed` right after `m_fRealGroundDist` (its
store merges into `Beta`'s `strd` 10 lines later), `DistanceSpeed` right after `Distance` (one `vst1` with
`CA_MIN/MAX_DISTANCE`) and `m_bFixingBeta` after `m_fTiltSpeed`.
