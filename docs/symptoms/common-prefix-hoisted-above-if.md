**Symptom:** ours computes a subexpression (`w / 640.0f`) before an `if` and reuses it in both branches; the
original computes it in each branch.

**Try:** clang hoists the instructions both branches start with. Change the first operand in one branch:
`CTheScripts::MessageWidth * (RsGlobal.screenWidth / 640.0f)` instead of `RsGlobal.screenWidth / 640.0f * ...`
(`CHud::DrawSubtitles`). The same hoisting of a load is what's left in `CHud::DrawAreaName`/`DrawVehicleName`
(`wip/Code/FrontEnd/hud.cpp`); `-mllvm -opt-bisect-limit=N` on `tools/cc.sh` finds the pass that does it.

The reverse also happens: the original hoists more than ours. `FxEmitterBP_c::Render` loads all of `prtPtr->m_pos`
above `if (trailId == 2)` because both branches start by reading it (`CVector(prtPtr->m_pos) - ...` and
`RwV3d prevPos = prtPtr->m_pos; prevPos.x -= ...`); with `prevPos.x = prtPtr->m_pos.x - ...` only `m_pos.x` was
hoisted.

The same for a load both branches start with: after `if (binListArray[tri->adjCount].head == tri)`, writing the
then-branch as `head = binListArray[...].head->next` rather than `head = tri->next` keeps ours from loading
`tri->next` above the compare; GVN only replaces `head` with `tri` after the hoisting had its chance
(`TriStripMarkTriUsed`, `wip/RWMBR/SDK/world/bameshop.cpp`).
