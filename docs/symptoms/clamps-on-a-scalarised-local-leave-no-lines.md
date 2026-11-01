# Clamps on a scalarised local leave no line-table rows

Family: 4.3

**Symptom:** a run of float clamps (`if (CMaths::Abs(v) > K) v = 0.0f;`) before a compression inline: the `vabs`,
`vcmpe` and `vneg`s are scheduled in another order and take other registers; some clamps have line rows, others
none.

**Try:** order the statements by the code-less lines. Clamps on a member of a local that SROA splits up (a
`CQuaternion q` with no location in the DWARF) become selects; the compare is folded into the select, which takes the
line of the inline it was merged into (`CompressNormalFloat`'s line 88 in `CAnimManager::LoadAnimFile`), so those
statements leave no rows at all, while clamps that store to memory keep theirs. The gap they leave tells where they
are: lines 1503-1508 were empty before the translation clamps at 1510-1515, and moving the quaternion clamps ahead
of the translation ones matched the block.
