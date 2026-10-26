# Decompiling a unit

The playbook for taking a chunk issue to a merged pull request, for people and agents alike. The process around it
(claiming, branches, PRs) is in [workflow.md](workflow.md); why the techniques work is in
[headers.md](headers.md#hand-written-headers). Agents: the `decompile-unit` skill (`.claude/skills/`) follows this.

## 1. Know the unit

```sh
grep ",Code/Maths/Vector.cpp," config/units.csv          # object, link order, code size
P=build/split/obj/ARM-Android-NVIDIA/OSWFinalRelease/Vector.o
readelf -s -W $P | awk '$5!="LOCAL"'                      # what it defines and uses
llvm-objdump -dr --no-show-raw-insn $P                    # its code, with the relocations the linker needs
readelf -x .rodata -x .data $P                            # its data (.bss has no bytes)
python tools/defsites.py lib/armeabi-v7a/libGTASA.so Code/Maths/Vector.cpp   # its functions, in source order
```

The piece's DWARF (`llvm-dwarfdump`, on the original binary) has the unit's types, the parameter names and every
function's source line. `tools/locals.py` prints one function's parameters, locals (with their declaration lines and
blocks) and inlined calls: the names and block structure to write it with. `tools/lines.py` shows which source
line each of its instructions came from: the statement order, which line a branch or a shared return belongs to,
and how far apart the statements were. Reference headers: `build/dwarf-headers` (`tools/dwarf2h.py`). Logic: from the code itself.
**Don't use re3 or gta-reversed as a source** (user decision, 2026-10-20): nothing checks them against the binary,
and their constants and statement order are often wrong (`CBirds::Render`'s fade and index list were).

## 2. Headers

Hand-write what the unit needs under `src/`, at the original paths, from the reference headers: member layouts,
virtual function order, and inline functions where the DWARF says they were defined (`tools/defsites.py`: in the
class body, further down the header, or not inline at all). Check with:

```sh
python tools/dwarf2h.py lib/armeabi-v7a/libGTASA.so --check-src src --only Code/Maths
```

For classes with virtual functions, `python tools/vtables.py lib/armeabi-v7a/libGTASA.so src/Code/Core/Entity.h`
checks the vtable against the original's, slot by slot.

An inline body can only be checked through a function that uses it: `tools/inline_users.py` lists the smallest.

## 3. Source

- **Define the functions in the original's source order** (DWARF line numbers): LLVM lays functions out in the
  order it first references them, and a function used before its definition lands right after its first user.
- Globals are laid out in definition order; file-static variables and static data in `.rodata` in order of first use.
- Write the obvious version first, then compile and compare:

```sh
make diff                                       # each decompiled unit: which functions differ
python tools/funcdiff.py lib/armeabi-v7a/libGTASA.so build/cc/<object> -v -f MANGLED   # side by side
```

Iterate on one function in a scratch file with `tools/cc.sh` and `funcdiff.py`; when it's right, put it back.
`funcdiff.py` skips the bytes the linker fills in, so a literal pool whose entries point at two globals the other way
round still shows as matching: only `make` catches that (two stores to globals written in the other order,
`RsDestroyPresetViews`, `COctTree::ReduceTree`).

## 4. When a function won't match

In rough order of likelihood (newer findings not folded in yet are in [symptoms/](symptoms/), one file each):

| Symptom | Try |
|---|---|
| Different float results order (`a+b+c` vs `c+a+b`) | Without fast-math the source order of operations is kept: follow the original's |
| Same instructions, multiply/add operands swapped | Operand order follows where loads and calls are in the function (LLVM Reassociate's ranks, lowest first). Move the statements that load or call: `tools/permuter.py` searches orders between `// PERMUTE BEGIN`/`END` |
| `vnmul` vs `vmul` + `vsub` | `-(a * b)` vs `-a * b` |
| Branches merged or not | `x != 0` vs `x == 0` in an inline helper |
| A copy as 8+4 bytes (`vldr d16`) vs words (`ldm`/`ldr`) | Struct/`memcpy` copies vs component-wise ones |
| A copy's registers differ only when inlined | `memcpy` vs `memmove` |
| Stores in a different order | Pointers that may alias keep source order: reorder the statements |
| A call to a function the original inlined | The function must be inline in the header (`CVector()`) |
| Loads scheduled elsewhere; `volatile` puts them right but unmerged | An ordering constraint is missing: try a construct that orders memory there |
| A function at a different address | Definition order (step 3) |
| A value loaded once before a loop (or before calls) where ours reloads it | The source kept it in a local: `CPedIntelligence *p = pPed->GetPedIntelligence();` before the loop (`CEventGlobalGroup::AddEventsToPed`) |
| A value reloaded from memory after a call where ours keeps it in a register | The source wrote the expression again (`m_events[i]`), not the local (`CEventGroup::Flush`) |
| Two registers swapped for a few locals | Their declaration order: three flags matched declared in the reverse of their use (`CEventGroup::Add`) |
| Two counters zeroed in the other order | Where the loop variable is declared, and `a[n++] = x` vs a separate `n++` (`CEventGroup::Reorganise`) |
| A `uxtb` before a bool's last test | The flag is a `Bool8`/`unsigned char`, not a `bool` (`CAESoundManager::AreSoundsPlayingInBankSlot`) |
| `x = a \|\| b` gives the right logic but the wrong size | Try it as `if (!a && !b) x = false;` over a default (`CEventGroup::Add`) |
| A pointer reloaded where the original loads it once (or the reverse) | An accessor declared without a body is a call that blocks CSE: give it its inline body (`CMatrix::GetRight`, `CEventKnockOffBike::CalcForcesAndAnims`) |
| The literal pool's entries in another order | They're created in IR block order: reorder the `case`s of a switch (`CalcForcesAndAnims` needed `FALL` first) |
| A small constant materialised before a switch and copied in a case | A `+=` over a fall-through (`x = 1; case B: x += 1;`): LLVM folds it into a phi of constants (`CEventDamage::ComputeDeathAnim`) |
| A clamp `max(x - 4, 0)` kept where ours folds it to `x - 4` | The guard (`x >= 4`) comes after the clamped value's use in the source, e.g. tested by the caller after an inline call (`GetHitFallFlagSet`) |
| Multiply operands swapped in an unrolled loop | One loop vs two loops over the same range changes the load order (`CEventVehicleCollision::AffectsPed`) |
| Early returns laid out differently around a passenger/loop test | Try the loop unrolled as one `\|\|` condition, and `if (a != b) { if (!c) return false; } else ...; return true;` (`CEventKnockOffBike::AffectsPed`) |
| A bool call tested with `cmp r0, #1; bne` where the original has `cmp r0, #0; beq` (or the reverse) | The `if`/`else` the other way round: `if (!f()) A; else B;` vs `if (f()) B; else A;` (`CCopPed::ProcessControl`) |
| A call through the vtable in a constructor where the original calls directly | The class's vtable isn't emitted in this unit (a virtual declared but not defined, e.g. an implicit destructor declared): the call can't be devirtualised (`CEmergencyPed`) |
| A call's bool result compared with 1 (`cmp r0, #1` before use) where ours uses it directly | The header may declare it returning a byte type (`Bool8`) while the definition, which is what the DWARF records, says `bool`; compare with `== true`. **Unconfirmed**: it reproduced `CEventGunShot::AffectsPed` (wip) with `CWorld::GetIsLineOfSightClear`, but `CBirds::CreateNumberOfBirds` needs that one to return `bool`, so the declaration stays `bool` and the compare is unexplained. Check any other case against the function's other callers |
| A load before a call that ours puts after it | The source reads it first; but check the DWARF's inlined-call list with care: an inlined call whose instructions all fold away (`GetForward`, a `GetMatrix` CSE'd with an earlier one) leaves no record, so its absence proves nothing |
| A loop compared as `i < 15` (the old value) in two latches, not strength-reduced | The increment is in the middle of the body: `while (i < 16) { CAccident &a = m_accidents[i]; i++; ... }`; the line table (`tools/lines.py`) shows the `i++` on its own line (`CAccidentManager`) |
| `cmp #C; bls` where ours has `cmp #C+1; blo` (or `bhi`/`bhs`) | The `if` body wasn't the next block when the compare was selected (block placement inverted the branch later): a one-shot `while (x > C) {...}` instead of `if` did it (`CClock::NormaliseGameClock`) |
| A string in a plain `.rodata` (16-byte aligned, not `.rodata.str*`) passed to `puts` | `printf("...\n")`: LLVM turns it into `puts` with a new, unmergeable string (`CDirectory::AddItem`); a mergeable string section moves the string at link time |
| `__aeabi_memcpy4` where the original calls `__aeabi_memcpy` | The arguments' alignment: an explicit cast (`(void *)p`) drops it, the implicit conversion keeps the pointee's (`CPools::MakeSureSlotInObjectPoolIsEmpty`) |
| A loop's counter and pointer increments in the other order (`add.w` vs `adds`) | The address form: `&a[i] + 1` vs `&a[i + 1]` (`CReferences::Init`) |
| Dead stores of a member's default values before the copy | The member is initialised in the constructor's initializer list (`m_rect(bb)`), not assigned in the body; the line table shows which members are (`CQuadTreeNode`) |
| A switch's cases recompute from the object where the original uses the local copy's registers (or the reverse) | Compute from the copy (`newBB.left + newBB.right`), not the member it was copied from (`CQuadTreeNode::InSector`) |
| A compare's operands the other way round (`vcmpe a, b` vs `vcmpe b, a`) | `a <= b` vs `b >= a`: write the comparison in the original's direction (`CRect::DoesIntersect`) |
| `vneg`s hoisted to the top where ours computes `vabs` alone | An `ABS(x)` macro (`x < 0 ? -x : x`) instead of `fabsf`: the negations are shared with later uses (`CGeneral::GetATanOfXY`) |
| A guard `n < 1` then a counter from `n + 1` down to 1 | `while (len-- > 0)` (`CKeyGen::GetKey`) |
| A `uint16` trip count and a decrementing pointer where ours indexes | Count up and index from the end: `for (i = 0; i < n; i++) p[n - 1 - i] = ...` (`IntToStr`) |
| Two components' loads in the other order after an if/else that picks the source | The following statement (`v *= 50.0f`) repeated inside each branch (`CLoadMonitor::EndFrame`) |
| A `bool8` getter that compares with 0 | `return flag != false;` (the flag is a byte, the result a 0/1 value) (`CLocalisation`) |
| A function in its own COMDAT section (`.text._Z...`, group) where the original has it in `.text` | Drop the `inline` keyword: `tools/defsites.py` reports "inline" for a `.cpp` function whenever it was also inlined, not because it was declared inline (`GetOSWPerformanceTime`, `CTimer::UpdateVariables`) |
| A field read twice where one load would do, or a dead load kept (an unused return value of an inlined call) | The pointer is `volatile`-qualified: `tools/locals.py` prints each local's type (`volatile CdStreamReadInfo *pReadInfo` in `eecdstream_osw.cpp`). Reads through it keep their source order: read a field through it, not through the global it points into (`CdStreamThread`) |
| Loads or stores scheduled differently, though the statements are in the original's line order | Where a local is declared: `jpeg_destination_mgr dest_mgr;` after the global assignments (the DWARF's declaration line, 100), not at the top of the function, changed the scheduling (`JPegCompressScreenToBuffer`) |
| Two loads before a call in the other order, both tested after it | The order of an `\|\|` condition's operands, even when the branches come out in the original's order (`a == NULL \|\| b == NULL` vs the reverse in `CdStreamInitThread`) |
| A 4-bit field updated with `eor`/`tst` and `lsrs`/`bfi` (or `and`/`and`/`cmp` and `bic`/`orr`) | `if ((m & Mask) != (v & Mask)) m = (m & ~Mask) \| (((v >> s) & 0xf) << s);` with `Mask = 0xf << s`; at `s = 0` it gives the `and`/`bic` form (`ApplyPanelDamageToCar`) |
| Two `str` where ours has one `strd` (or the reverse) for two ints written into a `char` buffer | `memcpy(buf, &value, sizeof(value))`: the unaligned stores aren't merged (`CBug::SetField`) |
| `cmn`/`movlt #-1` before `operator new[]` that the original doesn't have | The length is unsigned in the original: `new char[int]` checks for a negative length (`CBug::BeginField`) |
| A copy loop indexed with two counters where ours walks pointers (or the reverse) | `while (src[i] != c) { dst[j] = src[i]; j++; i++; }` vs `dst[j++] = src[i++]` (`ParseParameterLine`) |
| A compare against an immediate where ours uses a register holding the same constant | The `if`/`else` the other way round: `if (x < 0) { create } else { get }` (`COctTree::InsertTree`) |
| `cmp #2; blt` where ours has `cmp #1; ble` for a count | An empty first branch: `if (n < 2) {} else {...}` matched where lines in between left no code (`COctTree::ReduceTree`) |
| Values kept in callee-saved registers across calls where ours reloads them later (or the reverse) | The source reads them before the calls: copy the result (`*pos = *RwMatrixGetPos(m)`) first; and an arithmetic result stored after a call was computed after it in the source (`CameraElAzPosFromLTM`) |
| Separate exits that set the same result where the original shares one | Nested `if`s around one `return result;`, with `result = FALSE` up front (`RsSavePresetView`) |
| A `switch` that keeps the default result in a register before the jump table where ours materialises the cases' | A static helper returning `TRUE` (RenderWare's `RsSetDebug`) instead of the constant in one case: it leaves no DWARF trace once inlined (`RsEventHandler`) |
| A static helper inlined where the original calls it out of line | It has two call sites in the original (merged later): `if (dict) { ... if (!x) x = Create(); } else x = Create();` (`CreateDummyAnim`) |
| One more callee-saved register; a global read before a call where the original reads it after | Read it after the call: `t = GetTime(); dt = t - old; old = t;` rather than saving `old` first (`CTimer::Update`) |
| An 8-byte field compared with two `ldrd`/`eor` where ours calls `memcmp` | Compare it as the 64-bit integer it is (`CZone::TextLabel`) |
| A shared tail call where the original makes one per branch (or the reverse) | `if (p) f(g(p)); else f(NULL);` vs `x = p ? g(p) : NULL; f(x);` (`CCurrentVehicle::Display` vs `CPlaceName::Display`) |
| A run of zeroed members stored as one vector (`vmov.i32 q`, `vst1`) where the original has `strd` pairs | A `char`-typed store (a `Bool8` member, a static `Int8`) sits between them in the source: it may alias, so SLP can't bundle across it. Follow the line table (`CAERadioTrackManager::Initialise`) |
| An inlined helper's failure path merged into a phi where the original jumps straight to the caller's error path | The helper's shape: an early `return Channel;` from the loop instead of `result = Channel; break;` lets jump threading see the constant (`CAEAudioHardware::AllocateChannels` inlined in `CAESoundManager::Initialise`) |
| `movw #0xffff` where ours has `mov.w #-1` for a value returned as `Int16` | The same shape question; one form of the helper gave each (`AllocateChannels`) |
| Stores of a short run of members in another order, all to the same object | A brute-force over the statements' orders is cheap for up to ~6 statements (the order that matched `CAEAmbienceTrackManager::Initialise` wasn't the line order) |
| Float constants in the literal pool in another order, feeding values that meet after an `if`/`else` chain | Their order is the merge block's phi order, which follows the variables, not the statements: swap which variable holds which value (`V1`/`V2` in `CTrafficLights::DisplayActualLight`). Statement order inside the branches changed nothing |
| A `0/1/2` value materialised with selects and compared, where ours folds the comparisons into ranges of its input | A `switch` on the inline call's result, with the remaining case as `default:` falling through into another (`switch (LightForPeds())` in `DisplayActualLight`; an explicit `case` adds a compare) |
| One of several `MAX(x, 50)` → float conversions turned into a float select (`vmovlo`), the others into integer `movls`/`movhi` | The operand order of that one: `MAX(50, x)` (InstCombine folds the conversion into the select only when it's not a recognised max pattern) |
| A branchy tail (`movs r0, #0; bge; ...; movs r0, #1`) where ours has selects, or the reverse | `return a && b;` vs `if (a && b) return true;`; mixing them per branch matched `ShouldCarStopForLight`'s last block. Where a local is declared mattered too: brute-force small sets of variants with a script |
| A 2-byte function that differs from ours (`bx lr`) | A tail call (`b.n`) to the next function in the object: `Render_BeforeClouds() { CPlaneTrails::Render(); }`. Its callee is also placed right after it (first reference) |
| A `min`/`max` result recomputed in one branch of a select (`cmp; it hi; movhi` twice) | `MIN`/`MAX` macros with their double evaluation, not `CMaths::Min` (`CPlaneTrails::Render`) |
| The early-return test after the prologue where the original returns before it (`bxlt lr` up front) | Declare the locals after the early return, so shrink-wrapping can move the prologue (`CVector Coors;` in `CPlaneTrails::Update`) |
| An inlined header helper that gives the right logic but other code (a count of free slots, a matrix update) | Its body: the DWARF's locals inside the inlined copy show the shape (`GetNoOfFreeSpaces` inlines `GetNoOfUsedSpaces`, `UpdateRwMatrix` has a `pRwMatrix` local) |
| A store duplicated into both branches where ours shares one after the `if` (tail-merged in ours) | The original repeats the whole tail with a `return` in each branch; codegen tail-merges what's identical and keeps the differing stores (`_rpMaterialListAppendMaterial`) |
| A `select` of two shifts where ours shifts by a computed amount (`rsb` then `lsl r, r`) | Separate `return` statements per branch: InstCombine folds `cond ? x << 1 : x << 2` but not two returns (`_rpMeshSize`) |
| `cmp #-1; ble` where ours has `cmp #0; blt` | Which block comes first in IR: `if (x < 0) { B } else { A }` instead of `if (x >= 0) { A } else { B }` (`_rpMaterialListStreamRead`) |
| Two type tests on the same field compiled as a switch in ours (cases in value order) | Nest them: an outer `if` with the combined condition, the specific test inside (`_rpMeshWrite`) |
| `funcdiff` says OK but `make` differs by a few bytes in a function's literal pool | The literals point at the right kind of object but the wrong one: `funcdiff` ignores relocation targets. Statics laid out in `.bss` by first reference (`gPhoneInfo` defined after the functions that use the statics, `phones.cpp`), or two stores to statics in the other order (`CPhoneInfo::Initialise`). Compare the relocations (`llvm-objdump -dr`) of ours and the piece |
| A float field kept in a core register (`ldr`, later `vmov s, r`) where ours uses `vldr`, or the reverse | The IR loads it as `i32` when it reaches a phi before its first float use; how the field is reached decides it. `pEntity->GetMatrix().xy` matched where `GetMatrix().GetForward().x` didn't (`CPedPath::AddBlockade`) |
| A float constant one ULP off (`0x41be6667` against `23.8f`'s `0x41be6666`) | A folded product: `28.0f * 0.85f` (`CPedPath::CalcPedRoute`). Search small products of round numbers |
| A loop whose first pass reloads a value the code just stored (`aDistList[0].pNext`) where the original uses it directly | A `for` over the list inside the outer loop, with `break` out on success and the give-up test before the increment (`CPedPath::CalcPedRoute`); a `Done` flag tested in the inner loop's condition stops the forwarding |
| A call the original inlines only for one constant argument (a quick-update loop inlined, the full update called with `false`) | Two calls with literal arguments in an `if`/`else`, not one call with a computed `bool`: the inliner sees the constant (`CPlantMgr::Update`) |
| A short-circuit test whose blocks or hoisted loads come out in another order though the tests are the same | The operands may be the other way round in the source: the compiler moves the cheap test (`== 13`) ahead of the load (`== CGame::currArea`), but the branch layout keeps the source's order (`CEntity::IsInCurrentArea`, PC_PlantsMgr.cpp) |
| A list unlink that re-reads `pTri->m_pNextTri` after storing it to `*ppCurrentList`, where the original reuses the register | Test the stored value: `*pp = p->next; if (*pp) (*pp)->prev = NULL;` (the store forwards to the load); and an explicit `else prev->next = NULL` (`CPlantMgr::MoveLocTriToList`) |
| Four `CVector`s zeroed with three `vst1` (16-byte) stores where ours stores each float | Assign the components (`v.x = v.y = v.z = 0.0f;` per vector), not `CVector(0, 0, 0)`; the DWARF lists no inlined constructor there (`CPlantMgr::ReloadConfig`) |
| Commutative float operands in the other order (`ss * sy` where the source says `sy * ss`), or values in other callee-saved registers around calls | LLVM's Reassociate puts the lower-ranked operand first even without fast-math, and ranks loads and calls by their position in the source (an `fmul`'s rank is its operands' highest plus one). Reorder the loads or calls, not the expression: `EulerToQuat` matched with all three cosines before all three sines. Calls to `sinf`/`cosf` are `readnone` and may come out in another order than written (`BoneNode_c::EulerToQuat`) |
| A float constant one ULP off a degrees/radians factor (`0x42652ee0` against `57.29578f`) | `180.0f / PI` folded by the compiler (`IKChain_c::MoveBonesToTarget`) |
| `movne r, #1` normalising a `bool8` argument the original passes through (`it eq; moveq r2, r1`) | `cond ? flag : false` instead of `flag && cond` for `bool8` (unsigned char) values (`IKChainManager_c::LookAt`) |
| A `GetHead()`/`GetNext()` call where the original reads the list's members directly | The accessors are inline in the header (`fxList.h` lines 122 and 123 in the DWARF); check `tools/defsites.py` before assuming a call |
| `ldrd`/`strd` around a single bit set in a flags word (`CEntity::m_nFlags`), where ours reads and writes 32 bits | The bitfield's storage unit is 64 bits: a full-width bitfield after it (`uint32 bdummy : 32`), which the DWARF shows like a plain member. See [headers.md](headers.md#what-dwarf-cant-give) |
| A loop that resets arguments to `NULL`/`0` and jumps back to the top of the function | Tail recursion, eliminated: the original calls itself (`cTransmission::CalculateDriveAcceleration` calls itself with `fVelocity`, a static, after changing gear) |
| A getter called twice around a compare (`GetNumItems()` again when it's the smaller one) | The `MIN`/`MAX` macros evaluate their arguments twice; the argument order decides which one is re-evaluated |
| `CGeneral::GetRandomNumberInRange(int, int)` scaled by `max - min` | The original has no `+ 1`: `(0, 100)` multiplies by 100. Fixed in `General.h` |
| A switch lowered to a jump table whose shared block preloads another case's value | The order of the case groups decides which value is preloaded; permute them (`CVehicleAnimGroup::ComputeCriticalBlendTime`) |
| An inlined `CPool::New()` loses its "reached the top twice" exit (ours loops on) where the original keeps it | SimplifyCFG deletes the path returning `NULL` when the first use of the result is a store through it. Order the statements as the original does: in `CIplStore::AddIplSlot` the `bb` initialisation goes just before the `strcpy`, after the field stores |
| A loop's blocks in another order (a check block placed before the loop head instead of after the body) | `while ((p = Next()) != NULL)` and `for (p = Next(); p; p = Next())` lay out differently (`CIplStore::LoadIpl`) |
| Fields of a returned struct loaded one by one between stores, where ours loads them all first | The original applies the operator to the call's result (`bb += pEntity->GetBoundRect()`), so the return slot escapes; copying into a local first lets SROA split it |
| A store that the no-`else` path skips, which ours does on both paths | It's inside the branch in the original (`ppEntityArrayToUpdate` only updated for entities with a LOD in `CIplStore::LoadIplBoundingBox`) |
| A boolean set by a chain of `\|\|` compiled to a select on the last test | `bInterior = false; if (...) bInterior = true;` keeps the branches (`CIplStore::SetupRelatedIpls`) |
| Bytes packed into a word (`orr` of `lsl #8`/`#16`) in another order, e.g. an `RwRGBA` built from three `UInt8` locals | The order of the locals' declaration: it decides the merge block's phi order, which the `or` chain follows. The DWARF lists variables declared on one line in reverse: `VertR, VertG, VertB` there means `UInt8 VertB, VertG, VertR;` (`CBirds::Render`) |
| `make` differs only in `.symtab`/`.strtab`: a few `_ZZ<function>E<name>` symbols missing | Local arrays the original declared `static const`: clang promotes them into the function's literal pool, with a local symbol each. A plain local array gives the same code but no symbols (`YCoors`/`UCoors`/`VCoors` in `CBirds::Render`) |
| A function 16 bytes short with a member reloaded around calls where ours keeps it in a register | The source reads the member every time (`Cos(o) * pBird->Scale`, `zz = pBird->Scale`), not a local copy: the original loads it as an `i32` before the calls (`CBirds::Render`) |
| A store to a global and the stack guard's store in the other order at the start of a function | Where the locals are declared: the line table had the store (line 448) before the declarations (450-453); declaring the array after the statement fixed it (`C_PcSave::DeleteSlot`) |
| An unrolled loop selects its return value after the compare (`it eq; moveq`) where ours sets it before | A call result kept in an unused local: `uint32 val = CKeyGen::GetKey(s);` (the DWARF lists `val`), then the same call compared (`CGenericGameStorage::GetSavedVersionNumber`) |
| A fixed-count loop over the last bytes of a buffer stays a loop in ours, or loads them in another order | Give it a constant trip count, in the original's direction: `for (i = 1; i <= 4; i++) sum -= buf[size - i];` unrolled and subtracted last byte first (`CGenericGameStorage::CheckDataNotCorrupt`) |
| Promoted string constants in the literal pool in another order, each `adr` reaching the wrong string | Resolve each `adr` in both builds and print the string it points at before reordering anything: `ReportError`'s save and sync messages are swapped in the original. The pool follows instruction selection's reverse post-order, so a switch's last case's constant comes first |
| `make` differs only in `.rodata` growing a few bytes, all functions matching | A string section's padding: ld merges `.rodata.str1.8` (8-aligned strings) per class, and a compiled unit alone in its class got its last string padded. `tools/split.py` now writes 8-aligned string pieces as `.rodata.str1.8` too (`GenericGameStorage_overlap`) |
| A `new T[n]` with a signed count checks it (`cmp.w r0, #-1; movle`) where the original calls `operator new[]` directly | Cast the count to unsigned: `new char[(uint32)allocSize]` (`BreakableStreamRead`; the local is `int32` in the DWARF, the cast is unconfirmed) |
| Fields written through a local pointer but read back through `*pp` after each call (`ldr r0, [r6]` before every read) | Write the store through the local and the read through the double pointer: `pInfo->verts = ...; RwStreamRead(pStream, (*ppInfo)->verts, n);` (`BreakableStreamRead`) |
| A struct copied to the stack (`vldr d16` / `vstr`) before a computation the original does in registers | Copy it member by member: `inRay.x = group->m_vel.x; ...` instead of `RwV3d inRay = group->m_vel;` (`BreakObject_c::DoCollisionResponse`) |
| An early-out compare branches to the end of the function in the original but to a final call in ours | A separate early return before the loop (`if (m_numGroups <= 0) return;`, its own line in the line table) skips the call after the loop (`BreakObject_c::Render`) |
| A call passes nothing in an argument register or stack slot (whatever was there before) | The callee is defined in the same unit and doesn't use that parameter: LLVM's dead argument elimination passes an undefined value even to an external function. Any side-effect-free argument matches; what the source passed is unknown (`Office_PlaceDesk`'s `pedChance`, `Office_PlaceEdgeDesks`'s `type`) |
| `make` differs although `funcdiff.py` says every function matches | funcdiff only compares the functions ours emits: an out-of-line copy missing from ours goes unnoticed. `defsites.py` says "inline" for any function that was inlined somewhere; if the original also has a global copy, it wasn't declared `inline` (`Interior_c::Office_FurnishCenter`) |
| A same-unit callee is inlined into its callers in ours but called in the original, and the callee itself differs only in register allocation | Its IR is smaller than the original's. Two calls that differ in one argument (`if (type == -1) Place(9, ...); else Place(type, ...);`), which LLVM sinks into one call with a select after allocating registers, instead of a variable set before one call (`Interior_c::Shop_PlaceEdgeUnits`) |
| `orr rX, rY, #1; cmp rX, #3` | `(x \| 1) == 3` tests x == 2 or x == 3; `(x \| 2) == 2` tests 0 or 2 |
| The early-out block of a function placed inline in ours, at the end in the original | Write the work inside `if (ok) { ... return true; } return false;` instead of returning early (`FurnitureSubGroup_c::AddFurniture`) |
| Char buffers or locals in other stack slots, everything else the same | Disjoint scopes share slots by size: try the buffers' sizes (`LoadFurniture`'s strings are 64 bytes, its file name 64, its message 128) and the order of a one-line declaration (`int32 minW, maxW, minD, maxD, ...` though `sscanf` reads minW, minD, maxW, maxD) |
| A value the original computes once inside a branch is hoisted out of the loop (or the other way round), everything else the same | How the global is read: `CTimer::GetTimeInMilliseconds()` (the inline accessor) and `CTimer::m_snTimeInMilliseconds` take different paths through the early passes, and sinking common code from the branches depends on it (`CSkidmarks::Update`) |
| A pointer to the next element run 0x44 bytes ahead, with negative offsets, where the original keeps the element's start | Index the second element directly (`&TempVertexBuffer.m_3d[Point * 2 + 1]`) instead of `vert + 1` (`CSkidmarks::Render`) |
| An inline operator or accessor called out of line in ours (`CRGBA::operator=`) | `defsites.py` says where it's inline; give the header its body (`color.h`) |
| Two compares of a small field against constants (`cmp r0, #1; it ne; cmpne r0, #2`) where ours has a range check (`subs r0, #1; cmp; bhi`), or the reverse | InstCombine turns `x == 1 \|\| x == 2` into a range check; a `switch` gives the range check in 32 bits (`CRealTimeShadow::SetShadowedObject`), and a load hoisted above both of a `&&`'s tests needs the loaded field's test first (`m_usedThisFrame && i < 12`, `CRealTimeShadowManager::Update`) |
| A `bool` computed as a value (`moveq r2, #1`, then `cbnz r2`) where ours jumps straight from the test | Put the other operand of the `\|\|` first (`MobileSettings::Get(...) == 2 \|\| isPlayer`): LLVM swaps the order back but no longer threads the jump (`CRealTimeShadowManager::DoShadowThisFrame`) |
| A 16-bit flag test kept as `ldrh` + `ands`/`bfc` + `cmp` in the original where ours narrows it to `ldrb` + `lsls` (or the reverse) | The order of an `\|\|`: `(geometry->lockedSinceLastInst & mask) \|\| !reinstance` keeps the 16-bit test, `!reinstance \|\| ...` narrows it. LLVM still tests `reinstance` first in both (`openglDefaultAtomicInstanceCB`, `_rxOpenGLAllInOneAtomicInstanceVertexArray`) |
| A second test of the same flag after an `if`, which ours threads away (the branch goes straight to the code after) | Test the other operand first: `if (instanceData->emuArrayRef && reinstance)` leaves the second `if (!reinstance)` in place, `if (reinstance) { if (ref) ... }` doesn't (`openglDefaultAtomicInstanceCB`) |
| A select whose arms are the other way round (`mov r3, #3; it eq; moveq r3, #2` against `mov r3, #2; it ne; movne r3, #3`) | Swap the ternary's arms, or write it as an `if` that adds to a running value (`offset = sizeof(RwV3d); if (normals) offset += sizeof(RwV3d);`) |
| A 4-byte multiply in a packed colour has its operands swapped (`smulbb r, r5, sl` against `smulbb r, sl, r5`) | Mask each product before shifting (`((c * (m + 1)) & 0xFF00) << 16`) instead of `>> 8 << 24` or casts (`openglDefaultWorldSectorInstanceCB`) |
| Static variables in `.bss` in another order than ours | Clang lays statics out in the order the code first references them: reorder the first statements that use them (`openglLightsMaxLights` before `openglOpaqueWhite` in `_rwOpenGLLightsOpen`) |
| A float array copied with `ldm`/`stm` (or `vldr d16` + `ldr` for 12 bytes) where ours uses `vld1.8` or NEON | The original copies element by element or with a struct assignment (`*(RwV3d *)vertexData = *position`); `memcpy` loses the alignment |
| `make` differs although every function matches, and the relinked library has a PLT entry or symbols fewer (or more) | A call goes to the wrong function. funcdiff ignores call targets, and llvm-objdump's PLT labels can be one entry off (`<X@plt+0xc>` is the entry after X). Compare the call relocations: `llvm-readelf -r` on the piece and on `build/obj/...` (`CQuadBike::SetupDamageAfterLoad` calls `SetDoorDamage`, not `SetBumperDamage`) |
| Two `$d` mapping symbols swapped in `.symtab` | A unit's data sections were created in another order: clang creates a section with the first global in it. Define the data globals where the DWARF's `decl_line` puts them (after the constructor, which creates the vtable's `.data.rel.ro`) |
| A clamp compiled to compares and selects (three compares, one of them repeated) where ours has `vmin`/`vmax` | The `MIN`/`MAX` macros from `Maths.h`, which evaluate their arguments twice (`MIN(MAX(x, -1.0f), 1.0f)`); the argument order matters (`MAX(0.0f, MIN(0.1f, x))`) |
| A `vdiv` in ours where the original has `vdiv 1.0/x` then `vmul` | Write the reciprocal: `(1.0f / (1.0f + a)) * b`, not `b / (1.0f + a)` |
| A vector's components loaded before a call and multiplied after it, where ours loads them after | The original builds the vector before the call into a local whose address doesn't escape; reuse such a local (`TurnResistance = fTempTurnForceY * GetMatrix().GetUp() * m_fTurnMass;` before `Multiply3x3`) |
| Two CVector locals in each other's stack slots | Swap their declaration order (`CVector vecTowBarPos, vecTowHitchPos;`) |
| A `float` constant one ULP off (`0x3b83126e` against our `0.004f`'s `0x3b83126f`) | The original folds an expression: search products and quotients of round constants that give the bits (`0.04f / 10.0f`) |
| The pointer test of an `&&` chain one place earlier in the code than in ours | LLVM moves a cheap null test one place up: write it one place later (`m_aWheelRatios[3] == 1.0f && pPad`) |
| A big `switch` that returns constants (a `tbh` table) loads the wrong constant before the table, or its case blocks come in another order | Each case's block is laid out in source order. The constant loaded before the `tbh` is the first case's (its block merges with the entry), so put the case whose value the original loads first (`RsKeyToOSWKey`: `'A'`/`'a'` → `KK_A`). In a `switch` that stores to a variable instead of returning, it was the second case's (`InitialiseLanguage`: Spanish second, after French); try both places. A `default:` can sit between cases, and its block is laid out there. Decode the table with a script: case → handler address → constant, then write the cases in handler-address order |
| A loop of calls the original fully unrolls, which ours keeps at `-O2` | The loop's shape changes clang 5's unroll cost estimate (threshold 150 at `-O2`): `event.cpp`'s loops over buttons 1–16 unrolled once written from 0 (`for (i = 0; i < 16; i++)`, with `i + 1` as the button). `tools/cc.sh SRC OUT -mllvm -unroll-threshold=N` tells how far over the threshold a loop is; `-O3` (threshold 300) matching is a hint, not the answer (no unit has needed it) |
| A chain of `!=` tests on one variable becomes a bit test (`lsls`/`tst`) in ours, where the original computes each compare as a value and `and`s them, with two of them merged into one (`orr rX, state, #4; cmp rX, #4`) | Group the tests as the original wrote them: `!(state == A \|\| state == B) && state != C && flag && state != D` matched `SaveGameForPause` where every flat `&&`, `&` and `if` ordering failed. Brute-force the grouping and the position of the non-state test with `var.py`-style variants |
| A call to a small `CPad` key or mouse helper (`GetReturnJustDown`, `GetKeyJustDown`, …) that the original has inlined | The DWARF puts these in `Pad.h`: define them in the class (`LIB_KeyboardPressed`, `RsKeyToOSWKey`) |
| `make` reports `.rel.dyn` differing (GOT order) though every function matches | Look for a missing or different global symbol: `ld` allocates GOT entries in symbol-table order, so a function pointer in a data initializer that names other functions changes it. `funcdiff.py` doesn't check data relocations: compare `llvm-readelf -r` of the piece's `.rel.data` (`psGetMemoryFunctions`' table holds `CMemoryMgr::Malloc`/`Free`/`Realloc`/`Calloc`, not libc's) |
| A run of `if (call()) flags \|= K;` where the original ORs without branching (`ldr`, `it ne; orrne`, `str` after each call) | Write `flags \|= call() ? K : 0;` (and `flags \|= call();` for bit 1). The `if` form only stores when the test passes, and clang can't make that store unconditional across the calls (`CapturePad`) |
| A `switch` that sets an `int8` field per case becomes a lookup table in ours, or the value stored to a wider field is the `uxtb`'d one | Set every field the original stores in each case (`InitialiseLanguage` sets both `m_PrefsLanguage` and `m_PrefsKeyboardLanguage` per case): each gets its own phi, and the stores follow |
| An inline accessor's loads (e.g. `ms_running \|\| IntroTextIsActiveHack`) don't line up with the original | Check which line each load belongs to with `tools/lines.py`: `IsCutsceneRunning()` reads only `ms_running` (`CutsceneMgr.h:82`); the caller tests `IntroTextIsActiveHack` itself |
| A function being compared is far smaller than the original, while functions it calls are still stubs | A stub that does nothing is inlined, or its calls are deleted, or its arguments go uncomputed. Keep stubs `noinline`, with side effects, using their arguments: `__attribute__((noinline))` and `asm volatile("" :: "r"(&arg) : "memory")` |
| The frame is 8 bytes bigger and a `CVector` local sits on an 8-byte boundary; vectors are copied with `vldr`/`vstr` of a `d` register where the original uses `ldm`/`ldrd` and `str` | A struct copy (`m.GetForward() = v`) is a `memcpy`, which clang lowers with NEON and which raises the locals' alignment to 8. Copy element-wise (`m.GetForward().x = v.x; ...`) |
| Bytes packed from float conversions are masked in the original (`vcvt.u32` then `uxtb`/`uxtb16`/`uxth`) but not in ours | The value goes through a 32-bit integer before its byte: `(RwUInt8)(RwUInt32)(f)` (`RwIm3DVertexSetRGBA`'s casts). A direct `(RwUInt8)f` is UB out of range, so clang drops the masks |
| `.text` is smaller after a unit builds from source, funcdiff reports every function matching, and the piece has global (`T`) symbols ours lacks | The functions `defsites.py` calls "inline" were inlined into their callers but also kept global out-of-line copies: define them in the `.cpp` without `inline` |
| A load in the original sits before an early `return` that should guard it | The source computed the value before the check, e.g. a local initialised at its declaration (`Int32 i = Pool.GetSize();`) |
| A bitfield flag is loaded as a word (`ldr` + `ands #1`) where other users load a byte | The source tested that condition before the one the original tests first: reorder the `&&` operands |
| The temporaries of `Matrix * CVector(...)` are stored with the zero between the two coordinates | The vector is `CVector(a, 0.0f, b)`, not `CVector(a, b, 0.0f)` |
| `make` differs by one literal-pool word in a function funcdiff reports as matching | Two loads of globals (often two stores) are in the other order: the pool keeps the order of first use |
| A loop compares its counter with a float (`vcvt.f32.s32` and `vcmpe` each iteration) where the original compares integers | The bound is converted to an integer in the source: `X < (Int32)CMaths::Ceil(Max)` |
| You need the source line of an inlined helper call whose instructions were scheduled away from it | `llvm-dwarfdump --name=MANGLED --show-children` lists each `DW_TAG_inlined_subroutine` with its `DW_AT_call_line` |
| The original lacks stores (of a global, or a pool's counter) that ours keeps before a call, and overwrites them later | Something between them and the overwrite (a loop, a branch) stops dead-store elimination in ours. Move the overwriting statement up to where the original has it, e.g. before the loop |
| A helper inlined twice in the DWARF but once in ours, and ours a little shorter | The source repeated the code in both branches (each with its own call and tail); tail merging only partly undid it |
| `.rodata` comes out 16 bytes (or a multiple) longer with a unit built from source | A local array's 16-byte initializer went to a mergeable `.rodata.cst16` that the original merged into another object's constant. `tools/split.py` writes such pieces as mergeable; check that the other object's piece qualifies |
| The original passes a call's size argument and compares the result with the same register; ours reloads it after the call | The source reads it first: `size != RwStreamRead(stream, buf, size)` |
| The original tests a stored call result directly; ours reloads the element (and the array pointer) after the store | The assignment is inside the condition: `if (!(list[i] = Read()))` |
| An add's operands swapped whatever order the source writes them in (one of them a phi) | Reassociate orders by rank. Write the other operand again where it's used (`GetFadeDistMult() * 22.0f` in `CalculateFadingAtomicAlpha`): it then ranks from the later block, and GVN merges the copies afterwards |
| The original keeps a masked value (`and r0, r2, #0x300`) in a register for two tests where ours has two `tst` | A variable holds the masked bits; declare it where the original computes it (`doorFlags` in `GetDotProductWithCameraVector`) |
| A stack local realigned to 16 (`bfc` on `sp`, `vst1.64 [r:128]`) for a struct copy | memcpy lowering only raises a local to 8. `__attribute__((aligned(16)))` on the local reproduces it (FAKEMATCH, `FrustumSphereCB`) |
| `cond1 && cond2` tested in the other order, `cond2` the compare of a call made before `cond1`'s loads | The first SimplifyCFG folds them into one `and`, and Reassociate puts the call's compare first. Unsolved: the original tests the loads first and predicates the call's compare (`...HiDetailAlphaCB` in `wip/`) |
| Local `NOTYPE` symbols named after a function's static (`_ZZN...E13WindVariation`) inside `.text` | A `static const` table that ARM constant-pool promotion moved into the literal pool: write a plain `static const float Table[]` |
| `Global.body`/`Global.init` symbols for a static local | GlobalOpt turned a static pointer set once with `new` into a global array plus an "allocated" flag; write the pointer and its allocation |
| Two arms of an if-chain share a tail of two stores in the original, where ours sinks one store into the join | Put the store the arms share first: SimplifyCFG sinks a last instruction common to the arms, while the backend merges the identical two-store tails |
| A constructor's stores come out in another order, and the vtable store sits after them in the line table | Write the member stores as a member initializer list; calls (`ClearListLink`) stay in the body |
| The relink differs from `.dynsym` on although every object matches | A global the unit defines but no function uses (`gbInAnimCallback`) is missing; compare the piece's and our object's symbols with `llvm-nm` |
| `x == call()` reloads `x` after the call in the original but not in ours | Put the call first: `call() == x` |
| `if (!flag) a *= b` gives the select with the inverted `it` predicate (`vmovpl` for `vmovmi`) | Test the flag through the class's `bool IsFlagSet()` inline: `!IsFlagSet(F)` |
| `new T[n]` has a `cmp r0, #-1; movle r0, #-1` the original lacks | `n` is signed; the original passed an unsigned size (write the `size_t` expression) |
| A member store the original pairs with the vtable store (`strd vptr, r3, [r0]`) comes out separate | Assign that member last in the constructor body |
| A size like `(n - i - 1) * 4` compiles to `-4 + (n - i) * 4` where the original has `(0x3fffffff - i + n) << 2` | Write it `(n - 1 - i)` |
| A call's `bool` result is tested with `cmp r0, #1` | The source compares `== true` |
| An inline virtual's weak copy differs in a unit that only emits a vtable | The class header's in-class body is wrong; the original's copies (`llvm-nm` W symbols) show the bodies |
| A function the DWARF puts in a header is weak in its own unit but undefined in the others | Define it `inline` in the unit's `.cpp` |
| The stack frame is smaller than the original's around two inline-constructed temporaries | The original names them as locals (check `tools/locals.py`); each keeps its own slot |
| A switch's jump table is right but its case blocks are in another order, and several cases share a block with no line of its own | Give every case its own statement, duplicates included; the backend tail-merges them |
| Every function matches but the relink differs in a literal pointing at a file-static variable | File statics are laid out in order of first use; reorder the statements that first touch them |
| A `CRect` temporary is copied with NEON into a 16-byte-aligned stack slot (`bfc` on `sp`) where ours passes the member directly | The original built a new rect from the member's fields with the four-float constructor, `CRect(r.left, r.bottom, r.right, r.top)` (`CWidget::Visualize`); no FAKEMATCH needed |
| A pointer equality test has its `cmp` operands the other way round | Swap the `==`'s operands (`pWidget == m_pInitialTouchWidget[i]`, `CWidget::GetPinchDistance`) |
| A loop counter counts down to zero in ours where the original keeps it as `index - 1` (`mov rN, #-1` … `adds rN, #1; cmp rN, #K; blt`) | Something in the loop uses `index - 1`: a `switch (ndx - 1)` with cases from 0 instead of `switch (ndx)` from 1 (`CWidgetHorseResults::Draw`). A loop with no such use may need a variable bound (`ndx < nDataCells`) |
| A condition repeated at the end of a loop body is merged with the same test earlier in the body (`orr` of two compares kept in a register or spilled) where the original tests it again | The original wrote the later one as an `if`/`else` of two statements, not a ternary |
| Four constant stores to a struct are scalar (`movw`/`movt`, `str`/`strd`) in the original where ours merges them into one `vst1` from a literal pool, or the reverse | The order of the assignments in the source. `CRect::Init` assigns `left, bottom, right, top`; `left, top, right, bottom` gets vectorized inside `ItemData`'s constructor |
| A double constant in a literal pool has a zero low word (`0xbfccccccc0000000`) where ours has the full double | The source multiplied by a float literal promoted to double (`GetElapsedTime() * 0.225f`), not a double literal |
| A branch or tail call to another function in the unit is off by a few bytes in an otherwise matching function | A function between the two is the wrong size; fix that one first |
| A `switch` on a count picks the wrong cases, or the original tests a cached flag (`m_nMaxLaps != 0`) where ours tests the count | The count came from that flag (`if (m_nMaxLaps) nCells = 3; else nCells = 2;`) and the source tests `nCells == 3`: clang folds the test back to the flag |
| `make` differs only in `.symtab` (a `$d`/`$t` value) after taking a function from the original | Before the `graft.py` fix of 2026-10-20, a taken function kept our mapping symbols; rebuild with the fixed `graft.py` |
| Every rewrite of a condition chain compiles to the same code, yet two bit tests of one field are merged (`tst r1, 0x808`) where the original tests them separately, and a block the original lays out inline goes to the end of the function | The IR is canonical, so the difference is semantic or in a type, not in the `if` shape. Read the original's DWARF line table with columns (`llvm-dwarfdump --debug-line`): a branch is located at the `&&`/`||` after its operand, and tests sharing one column come from one expression (often a macro). Branch weights decide the layout: `x == 0` tests count as unlikely, an `or` of two compares has no weight |
| A pointer comparison has its registers swapped (`cmp r0, r4` against `cmp r4, r0`) | The operands are the other way round in the source (`this == m_pInitialTouchWidget[i]`) |
| A static array of a struct with only trivial members still registers a `__cxx_global_array_dtor` with `atexit` | A member type has a user-declared destructor (`CRGBA`'s `~CRGBA() {}`), which makes the struct's destructor non-trivial |
| Two stores to file or function statics in one block come out in the other order (a literal-pool word differs in `make`, the function matches) | Swap the two statements: in `CWidgetRegionResponse::Update` the source stores in the opposite order to the pool's |
| Ours reloads a rect's fields from the stack after each call where the original keeps the values in registers | The original assigns each field from the expression (`rect.left + widthSize`), not from another rect's field (`TopLeft.right`), whose address escaped into the call |
| A `CVector2D` argument's y component is computed before x | The vector is a named local (`CVector2D vector(...)`; the DWARF lists it), not a temporary built in the call |
| A vector division is a reciprocal and two multiplies | `CVector2D`'s `operator/` and `/=` multiply by `1.0f / f` (`Vector2D.h`); the same holds for the other vector types' inlines |
| Ours branches once per float compare where the original sets flags with a predicated `itt eq` chain | The conditions are combined with a bitwise `&` (`(d.x == 1.0f) & (d.y == 0.0f)`), not `&&` (`CWidgetRegionHydraulics`) |
| A square is a multiply where the original calls `powf`, or the reverse | The source writes `powf(x, 2.0f)`; clang keeps the call (`CWidgetRegionLook::OnInitialTouch`) |
| A switch's case blocks are laid out in another order | The source lists the cases in a different order; try the order the blocks appear in the original (`CWidgetRegionHydraulics::Update`) |
| A switch's shared tail rematerializes a constant (`movs r0, #0xff`) where the original reuses the register the cases loaded it into | An explicit `default: break;` (`CWidgetRegionRhythmSelect::Update`) |
| A float constant in the pool is one ulp off the literal you wrote (`0.20000001f` for `0.2f`) | The source folds an expression of literals: `0.3f - 0.1f` (`CWidgetTapMeter::Update`) |
| A member rect is stored field by field or with a vector copy where the original interleaves its field stores | The source assigns a constructed rect (`m_RectClient = CRect(...)`, one argument per line), not a copy plus field writes or four field assignments (`CWidgetThumbCircle::Update`) |
| `make` differs only in `.dynsym`, `.gnu.version` and `.symtab`, with every object matching | A global the unit defines is only declared: `readelf --dyn-syms` shows it `UND` in ours (`isRecording` in `WidgetReplay.cpp`) |
| `x - y * 0.4` in double comes out as `x + y * -0.4`, and `y * 0.4 + x` has the multiply first | The first is a subtraction in the source (`m_fSliderPosition - m_fElapsedTime * 0.4f`), the second an addition; clang rewrites a subtracted multiply by a constant and puts the more complex operand first (`CWidgetSlider::Update`) |
| An else-if chain of inline tests folds differently: a select where the original has blocks, or one shared block where the original duplicates a test | Check the inline's own shape: `CRect::IsInside` is `if (inside) return true; return false;`, not one `&&` expression, and that shape decides how its users' chains fold. Test a candidate against every user of the inline, from a clean build (`Rect.h`) |
| The operands of a float add or multiply come out swapped, whatever their order in the source | Clang orders them by when each value was first computed, not by the source. Move where a value is computed: `fCenterX` in `CWidgetRegionSteeringSelection::DrawButtons` is set from the other rect before the call that follows |
| Identical code with two variables' registers swapped | Move where one of them is updated: `CWidgetWager::Draw` matched with `fBottom -= fCellHeight * 2.5f;` at the end of its block, not `fBottom = Rect.bottom;` or the update before the rect |

Looking under the hood: `tools/cc.sh f.cpp f.ll -S -emit-llvm` gives the IR; to see each backend stage, compile the
IR with `-Xclang -disable-llvm-passes -mllvm -print-after-all -mllvm -filter-print-funcs=MANGLED`.

## 5. Workarounds and exceptions

- **FAKEMATCH**: code that matches but probably isn't what the original said (a permuter-found order, an empty
  `__asm__` barrier, an odd copy) gets `// FAKEMATCH: <why>` and an issue labelled `cleanup`. `make fakematches`
  lists them.
- **Not matching at all**: put the unit in `wip/` (not linked, but its matching functions count in
  the progress report as long as it compiles) and say in the PR what's left. Or, if only one or two
  same-size functions resist, list them in `config/nonmatching.csv`: the build takes those from the original, and
  they don't count as decompiled.

## 6. Done

- `make` reports `build/libGTASA.so` identical to the original, with the unit under `src/`.
- `python tools/dwarf2h.py ... --check-src src` passes.
- `tools/format.sh` has formatted the sources ([workflow.md](workflow.md#formatting); CI checks it).
- Findings that apply beyond the unit go in the docs ([headers.md](headers.md), [toolchain.md](toolchain.md)), and a
  `docs/journal/` entry records the session; new symptoms go in `docs/symptoms/` (one file each).
- The PR references the chunk issue (`Closes #N` when the chunk is complete), lists any FAKEMATCH cleanup issues and
  `nonmatching.csv` entries.
