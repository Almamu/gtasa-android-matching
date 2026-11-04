# Shared case labels double a block's frequency in the layout

Family: 4.1

**Symptom:** Every instruction matches, but two small `switch` cases are swapped in the layout, on one architecture
only: ours places the case with two labels (`case A: case B:`) first, the original another one. The other
architecture already matches.

**Try:** Machine block placement goes by frequency, and two labels on one block give it twice a one-label case's.
Blocks merged later by tail merging seem not to get that (**unconfirmed**: read from the result, check
with `-debug-only=block-placement` on the debug clang's armv7 target). So two cases with the same body
written apart keep the block at one case's frequency, and the source order decides; they still come out as one block.
`RQ_Command_rqSelectShader` (#1746): `RQCT_Mat33` and `RQCT_Mat44`, each with its own `RQ_GetDataQueue` and `break`. The
other way round works too, to find the cause: on arm64 Float and Vec2 both round to 8 bytes, and giving them one body
also matched arm64 (but not armv7, where their sizes differ).
