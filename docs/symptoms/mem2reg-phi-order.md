# A loop's phis (and their copies) in another order: mem2reg's processing order, not the declaration order

Family: 4.9

**Symptom:** a function matches only with two locals declared against the DWARF's declaration lines
(`tools/locals.py`): with the DWARF's order, a loop's preheader copies or zeroings come out swapped (`movs r5, #0;
mov.w r11, #6` for `mov.w r11, #6; movs r5, #0`), two locals get each other's registers, or two predicated moves
swap. Swapping the two allocas in the unoptimised IR fixes it.

**Cause:** the order of a block's phis comes from mem2reg's processing order (LLVM 5, deterministic; the Windows
host's `qsort` doesn't enter into it). SROA passes the promotable scalar allocas to mem2reg from the last declared to
the first. mem2reg removes each one it can promote on a quick path (one store that dominates every load, or all uses
in one block) by moving the list's *last* entry into its slot, and inserts every other one's phis at the front of
their blocks. So the phis of a loop's variables come out in the reverse of an order that depends on *how many*
quick-path allocas the function has and where they are declared, not only on the two locals' own order: a local
the DWARF lists and the source lacks, an initialiser on a declaration (a second store), a dead assignment or a copied
temporary flips it. Declaring the two locals in the "wrong" order is a stand-in for one of those.

**Try:** declare everything as the DWARF says (lines, and every local it lists, used or not), then run
`tools/m2rorder.py SRC MANGLED --search A,B -v`: it prints which allocas take the quick path, the simulated order, the
real phi order after SROA, and the changes to the alloca population that give the wanted order (a quick path
flipped, an alloca added or deleted). Then look for the source shape that makes that change:

- `CAEPedAudioEntity::Service` (#446): `float fForwardSpeed = 0.0f;` then `fForwardSpeed = ....Magnitude();` (the
  DWARF has the declaration on line 459 and the call on 462); the initialiser takes `fForwardSpeed` off the quick
  path.
- `CPhoneInfo::FindNearestFreePhone` (#234): `float fNearest = 60.0f, fDistance = 0.0f;`, the same way.
- `CRunningScript::ProcessCommands800To899` case 886 (#814): `pObj->Teleport(CVector(TempCoors.x, TempCoors.y,
  TempCoors.z), false)` instead of passing `TempCoors`: the copied temporary is split into three quick-path allocas
  in SROA's first run, a constructed one isn't.
- `openglSkinAllInOneAtomicInstanceCB` (#812): the four morph target locals the DWARF lists (lines 760-766, no
  location) were missing; they need four allocas off the quick path (assigned in both branches of a dead `if`; the
  dead code's shape is a reconstruction).
- `nvGetSystemCapabilities` (#32, OSWrapperInt): the `/proc/config.gz` counters swapped registers (and the final
  `&&`'s compare order with them, whatever the source order of its terms) because the draft passed pointers straight
  to the next call where the DWARF has locals that are reassigned (`findstr` holding each `findDataStringEOL` result,
  `tmparch`/`tmppart` reassigned by both `findDataNextToken` calls, the meminfo block's `findstr += strlen(mts)`):
  reassigned locals are off the quick path. The same meminfo shape also turned its `cbz` into the original's
  `cmp`/`beq`.

Two of the issues were the DWARF's *listing* order taken for the declaration order (§4.11): `#219`'s and `#532`'s
sources already had or only needed the declaration lines' order.
