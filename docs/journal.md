# Journal

Newest entries first. Each entry: what was done, what was learned, what was decided and why.

## 2026-10-21 (latest): naming issues

**Done**

- `tools/chunks.py --naming` creates a naming issue ("Name constants in ...", label `naming`) for each unit chunk
  with a decompiled unit, recorded in `config/chunks.csv`'s new `naming_issue` column (`docs/workflow.md#naming`).

**Decided**

- The user wants the magic numbers named, tracked as issues like the decompilation chunks. Names come from the DWARF
  where it has them; otherwise we choose them from how the values are used and mark them as ours (unconfirmed).

**Next**

- Rerun `tools/chunks.py --naming --create` when a chunk gets its first decompiled unit.

## 2026-10-21 (unit): Code/FrontEnd WidgetVitalStats and WidgetWager (#57, 2 of 3)

**Done**

- `WidgetVitalStats` (23/23, first compile) and `WidgetWager` (25/25) build from `src/`; `make` is identical from a
  clean build.
- `CStats::StatReactionValue[59]` added to `Stats.h`.

**Learned**

- `CWidgetWager::Draw` came out the right size with two variables' registers swapped; moving where `fBottom` is
  updated (`fBottom -= fCellHeight * 2.5f;` at the end of the roulette block) fixed it.

**Next**

- #57: `Frontend_PC.cpp` (14 KB).

## 2026-10-21: the PC version's compiler

**Done**

- Recorded from the user: the PC version 1.0 executable was built with Visual Studio .NET 2002 RTM (`cl` 13.00.9466,
  `link` 7.00.9466, no service pack). In `docs/toolchain.md`, for phase 2. **Unconfirmed** here: the executable's
  Rich header would show the tool builds.

## 2026-10-21 (unit): Code/FrontEnd SteeringSelection and TouchLayoutSelection (#55, 9 of 9)

**Done**

- `WidgetRegionSteeringSelection` builds from `src/`, and `WidgetRegionTouchLayoutSelection` moves there from
  `wip/`: #55 is complete. `make` is identical. This is also the first pull request checked by the new `verify.yml`.
- `CRect::IsInside(const CVector2D &)` is now `if (v.x >= left && v.x <= right && v.y >= bottom && v.y <= top)
  return true; return false;`. All the units that use it still match.

**Learned**

- The shape of an inline decides how its users' else-if chains fold. With `IsInside` as one `&&` expression, clang
  folded the last two choices of `OnInitialTouch` into a select (both selection widgets), and `Update` shared one
  block where the original duplicates a test. The if/return form gives the original's code in all of them.
- The first attempt (`if (outside) return false;`, chosen because the DWARF columns of `Rect.h`'s line seemed to
  fit it) matched both widgets but broke `CWidget::CoordsAreInsideWidget`. My local build missed that: an
  earlier test had deleted the `.d` dependency files, so `Widget.o` wasn't rebuilt when `Rect.h` changed. The new
  `verify / match` check caught it on its first real run, building from scratch. Trying each candidate body
  against every user of `IsInside` settled it; the column reading was wrong.
- Clang orders the operands of float adds and multiplies by when their values were computed. Swapping them in the
  source does nothing; moving where a value is computed does. `DrawButtons` reads one rect's centre into `fCenterX`
  before the call that follows, as the DWARF's inlined `GetCenter` call lines (242, 251, 268) show.

**Next**

- The FrontEnd chunks after #55. The `wip/` FrontEnd units (`WidgetButtonAttack`, `WidgetPlayerInfo`,
  `WidgetRegionDriveHybrid`) don't change with the new `IsInside`.

## 2026-10-21: CI for outside contributions

**Done**

- Pull requests no longer run `build.yml` (now `main` only). `pr.yml` is an empty trigger; `verify.yml`
  (`workflow_run`, the default branch's copy) checks out `main`, takes the pull request's `src/` and
  `config/nonmatching.csv` as data (`tools/ci-pr-files.sh`), compiles them before the original or the secrets are on
  the runner, then fetches the original, links, compares and posts the `verify / match` commit status
  (`docs/workflow.md#ci`). The first version (#286) used two workflows and an artifact between two runners; at the
  user's suggestion it's now this single job.
- `tools/configure.py` writes separate compile and graft rules (`make compile` needs no original) and checks
  `config/nonmatching.csv`'s rows, which reach recipes. `tools/ci-summary.py` is the job summary both workflows share.
- CI's NDK is trimmed to the parts the build uses (577 MB instead of 3 GB; it was about 5 of a run's 9 minutes, plus 2
  minutes freeing disk for it) and `NIX_BUILD_SHELL=bash` skips a nixpkgs channel download. A `build.yml` run went
  from about 9 minutes to about 3. A Nix store cache (`nix-community/cache-nix-action`) didn't help (the NDK was
  rebuilt despite the hit) and was dropped.
- `.github/CODEOWNERS`: the user owns everything but `src/`, `wip/`, `docs/` and `config/nonmatching.csv`.

**Decided**

- The user wants the repository public later, open to contributions from other agents. Pull request code must never
  run where the APK secrets or the original are.
- The trigger stays `workflow_run`, not `pull_request_target`: the same exposure as written, but harder to break by
  accident in a later edit.

**Next**

- (user, on GitHub) branch protection for `main`: `verify / match` required, "Require review from Code Owners". The
  single-job `verify.yml` is **unconfirmed** until the first pull request after it's merged (the two-job version
  passed on #287).

## 2026-10-21 (unit): Code/FrontEnd WidgetSlider (#55, 7 of 9)

**Done**

- `WidgetSlider` builds from `src/`, 27/27 on the first compile; `make` is identical.
- `WidgetRegionTouchLayoutSelection` is in `wip/` with 28 of 29 matching (its header is under `src/`).
  `OnInitialTouch` is 16 bytes long: clang turns the last 1/-1 choice into a select where the original keeps
  separate blocks. The notes in the file list the shapes tried.

**Learned**

- In a double expression, `x - y * 0.4f` becomes an add of `y * -0.4` with `x` first, while `x + y * 0.4f` puts the
  multiply first. The operand order tells the two apart (`CWidgetSlider::Update`).

**Next**

- #55: `WidgetRegionSteeringSelection`, then `TouchLayoutSelection`'s `OnInitialTouch`.

## 2026-10-21 (unit): Code/FrontEnd widgets from SwipeRadio to ThumbCircle (#55, 6 of 9)

**Done**

- `WidgetRegionSwipeRadio`, `WidgetReplay`, `WidgetRouletteSpin`, `WidgetSaveNotification`, `WidgetTapMeter` and
  `WidgetThumbCircle` build from `src/`; `make` is identical.
- New and extended headers:
  - New: `ReplayScreen.h`, whose screen-recording inlines read and write `isRecording` (defined in
    `WidgetReplay.cpp`).
  - `WidgetReplay.h` is complete.
  - `WidgetPosition`'s default constructor (0, 0, 10, 10) and its destructor are inline in `Widget.h`.

**Learned**

- `CWidgetTapMeter::Update`'s pool holds 0.20000001: the source writes `0.3f - 0.1f`.
- `CWidgetThumbCircle::Update` assigns its member rects from constructed `CRect`s; copies plus field writes give
  other store orders.
- Undefined globals only show up in `.dynsym`/`.symtab`: every object matched while `isRecording` was only declared.
- `CWidgetReplay::OnReleasedTouch` calls `OS_TimeMS()` and drops the result (line 78); the call is kept as is.

**Next**

- #55: `WidgetSlider`, `WidgetRegionTouchLayoutSelection` and `WidgetRegionSteeringSelection`.

## 2026-10-21 (unit): Code/FrontEnd WidgetRegion Look, Hydraulics and RhythmSelect (#54, 16 of 17)

**Done**

- `WidgetRegionLook`, `WidgetRegionHydraulics` and `WidgetRegionRhythmSelect` build from `src/`; `make` is identical.
  Only `WidgetRegionDriveHybrid` (in `wip/`, 24 of 25) is left in #54.
- New header `OSWrapper/OS_BASE/LIB/LIBInput.h` (`LIB_PointerGetButton`, `LIB_PointerGetCoordinates`); that the
  original declared them in such a header is **unconfirmed**.

**Learned**

- `CWidgetRegionHydraulics` combines its float compares with a bitwise `&`, which gives the original's predicated
  `itt eq` chains; its model switch only matched with the cases in the order of the original's blocks.
- `CWidgetRegionLook` squares with `powf(x, 2.0f)`; clang keeps the call.
- `CWidgetRegionRhythmSelect::Update`'s `nPrevDir` switch needs an explicit `default: break;`: without it, the
  cases' shared tail rematerializes 255 instead of reusing the register.

**Next**

- #54: `DriveHybrid`'s `Update`. Then #55.

## 2026-10-21 (unit): Code/FrontEnd WidgetRadar and the WidgetRegion units (#54, 13 of 17)

**Done**

- 13 units build from `src/`:
  - `WidgetRadar`, and `WidgetRegion` (the base class, with its nine-slice `DrawFrame`).
  - `WidgetRegion` `ArcadeStick`, `BasketBallJump`, `ColorPicker`, `Flick`, `Gang`, `Move`, `PoolBallInHand`,
    `PoolEnglish`, `Response`, `Sprint` and `Steer`.
- `WidgetRegionDriveHybrid` is in `wip/`, with 24 of 25 matching (`Update` is 8 bytes long). Its notes give the
  source shape the DWARF line table's columns pin down.
- New and extended headers:
  - New: `WidgetReplay.h` (partial: its layout) and `Vehicles/Floater.h` (`cBuoyancy`, `mod_Buoyancy`).
  - `CRect(CVector2D, float)` is inline (the original has no out-of-line copy).
  - `CVector2D`'s `operator/` and `/=` multiply by the reciprocal, as the original's inlines do.
  - `sprite2d.h` gains `DrawRectXLU` and `SetTexture(name, mask)`.
  - `TouchInterface.h` gains `IsTouched` and `IsDoubleTapped` for a widget ID.

**Learned**

- Several widgets scale by float literals in a double expression (`m_fElapsedTime * m_fFadeRate * 0.39f`): the pool
  holds the float widened to double.
- In `CWidgetRegionResponse::Update`, two stores to statics in one block come out in the opposite order to the
  literal pool's, so the source has them the other way round.
- `CWidgetRegion::DrawFrame` computes each rect field from the size expressions. Writing them from the previous
  rect's fields makes the compiler reload them after every call.

**Next**

- #54: `WidgetRegionLook`, `WidgetRegionRhythmSelect`, `WidgetRegionHydraulics`, and `DriveHybrid`'s `Update`.

## 2026-10-20 (unit): Code/FrontEnd WidgetListShop (#53, 7 of 8)

**Done**

- `WidgetListShop` (`CWidgetListShop` and the `SFileEntry` table it loads from `data/ShopUVs.dat`) builds from
  `src/`, 30/30 on the first compile.
- `WidgetPlayerInfo` (the HUD's clock, money, bars, weapon icon, ammo and wanted stars) is in `wip/` with 33 of 35
  functions matching. Its notes say what's left: `Draw` is 16 bytes short, so it can't be taken from the original,
  and `PassesDisplayConditions` is the same size.
- New and extended headers:
  - `WidgetListShop.h` and `WidgetPlayerInfo.h` are new, and so is `Control/darkel.h` (`CDarkel::FrenzyOnGoing`).
  - `TouchInterface.h` gains `LoadAllTextureDBs` and `UnloadAllTextureDBs`.
  - `Widget.h`'s `GetTapHoldTime` and `GetHoldEffectPeriod`, and `HoldEffect.h`'s `ExplicitRender`, are inline
    (the original has no out-of-line copies).
  - `hud.h` gains `m_ItemToFlash` and `Sprites`, `Sprite.h` gains `RenderOneXLUSprite`, `Camera.h` gains
    `gbCineyCamProcessedOnFrame`, and `rwstring.h` gains `rwstrupr`.
  - `VehicleModelInfo.h` makes `CWidgetListShop` a friend: `Draw` reads the private `ms_vehicleColourTable`
    directly. **Unconfirmed** how the original allowed that (the DWARF has no friend entries).

**Learned**

- `SFileEntry` only has trivial members, but `CRGBA` declares `~CRGBA() {}`, so the static `m_FileEntry[800]` still
  registers an (empty) array destructor with `atexit`.
- `PlayerInfo::Draw` resists every rewrite of its swipe-colour condition, because the IR comes out the same each
  time. The original's DWARF line table has columns, which pin down most of the source text of lines 138-142 (the
  ped state compared is `PED_ANSWER_MOBILE`). They also show `m_bInVehicleDontAllowWeaponChange` and
  `m_bDontAllowWeaponChange` are tested by one expression. That expression compiles to two branches (an `or` of
  compares split by the backend), which also explains the original's layout.

**Next**

- #53: `WidgetPlayerInfo` (`Draw`, `PassesDisplayConditions`).

## 2026-10-20 (unit): Code/FrontEnd WidgetMap to WidgetMissionTimers (#53, 6 of 8)

**Done**

- Six FrontEnd units build from `src/`:
  - `WidgetMap`, `WidgetListText`, `WidgetPool`, `WidgetRacing` and `WidgetRaceResults`, all matching.
  - `WidgetMissionTimers`, all matching except `Draw`, which is taken from the original (`config/nonmatching.csv`).
- `onsctime.h` gains `COnscreenCounterEntry::GetColourID` inline.
- **Fixed `tools/graft.py --from-piece`:** a local variable shadowed the list of taken functions, so a taken function
  kept the compiled object's mapping symbols. Earlier taken functions happened to have theirs in the same places;
  `MissionTimers::Draw`'s jump table doesn't.

**Learned**

- `CWidgetRacing` counts its cells as `if (m_nMaxLaps) nCells = 3; else nCells = 2;`, then `if (nCells == 3)`.
  clang folds that test back to `m_nMaxLaps != 0`.
- `MissionTimers::Draw` is the right size, but its counter loop's blocks are placed differently, and `this` stays in
  a register across the loop. Rewriting the loop in equivalent forms gives identical code, and reordering the weight
  switch's cases makes it worse. **Unconfirmed** where the difference comes from.

**Next**

- #53: `WidgetListShop` and `WidgetPlayerInfo`.

## 2026-10-20 (unit): Code/FrontEnd WidgetHelpText (#52, 4 of 4)

**Done**

- `WidgetHelpText` (`CWidgetHelpText`, the queued help-message box, 39/39) builds from `src/`. That completes #52.
- New and extended headers:
  - `WidgetHelpText.h` is complete, with `QueuedMessage`'s inline constructors and `Clear`.
  - `hud_colour.h` is new (`CHudColours`, `HudColour`).
  - `messages.h` gains `GetGxtStringLength`, `GxtStringCopy` and `GxtStringCompare`; `text.h` gains `gGxtString`.
  - `Widget.h` gains `GetCachedEnabled`, `GetScreenRect` and `GetElapsedTime` inline.
  - `sprite2d.h` gains `DrawBarChart`, and `TouchInterface.h` gains the per-widget `IsReleased`.

**Learned**

- A double constant in the literal pool whose low word is zero (`0xbfccccccc0000000`) is a float literal promoted to
  double: `GetElapsedTime() * 0.225f`, not `* 0.225`.
- `RenderStat` computes the bar chart's X, then sets it back to `fX` in the mid-screen branch. The width-based X
  survives only in the other branch, and the `GetStringWidth` call stays before the branch.
- A tail call that's 4 bytes off in an otherwise matching function can be a branch distance to a later function in
  the unit that's the wrong size (`ProcessTopStyle` → `RenderTopStyle`, across `RenderStat`).

**Next**

- #52 is done. `WidgetButtonAttack` is still in `wip/` (#51). Then the next FrontEnd chunk.

## 2026-10-20 (unit): Code/FrontEnd WidgetList (#52, 3 of 4)

**Done**

- `WidgetList` (`CWidgetList`, the scrolling list widget) builds from `src/`. 32 of 33 functions match;
  `CWidgetList::OnInitialTouch` (same size) is taken from the original through `config/nonmatching.csv`.
- New hand-written `WidgetList.h`, with `ItemData`'s inline constructors and `Reset`.
- `Pad.h` gains inline bodies for `GetUpArrowJustDown`, `GetDownArrowJustDown`, `LeftShoulder1JustDown`,
  `RightShoulder1JustDown` and `GetAmountWheelMoved`. `Widget.h` gains `GetTouchAnchor` and `SetTouchAnchor` inline.

**Learned**

- `CRect::Init` assigns `left, bottom, right, top`, in the constructor's argument order. Our old order
  (`left, top, right, bottom`) let the SLP vectorizer merge the four stores into one `vst1`. The original keeps them
  scalar (`movw`/`movt` + `str`/`strd`) inside `ItemData`'s constructor. Every other unit still matches with the new
  order.
- The scroll deceleration is `m_fScrollVelocity - m_fRowHeight * 35.0f * m_fElapsedTime`. The `+ ... * -35.0f`
  form keeps the `vadd` operands the other way round.
- `CWidgetList` has no `GetName`, so it's abstract: `D0` is a `trap` and only `C2` is emitted.
- `OnInitialTouch` differs by one instruction pair. LICM hoists the x half of `Rect.IsInside`, and ours tests it
  with `cmp #1; beq` where the original has `cmp #0; bne`. Neither the loop exit (`break`, flag, index), the rect's
  construction (constructor, copy, members) nor the anchor's form changed it.

**Next**

- `WidgetHelpText` (#52).

## 2026-10-20 (unit): Code/FrontEnd WidgetInfoFrame, WidgetHorseResults (#52, 2 of 4)

**Done**

- `WidgetInfoFrame` (27/27) and `WidgetHorseResults` (23/23) build from `src/`.
- `Widget.h` gains `SDataCell`'s inline constructors. `font.h` gains `GxtCharStrcat`/`GxtCharStrcpy`, `hud.h` gains
  `CHud::bDrawingVitalStats`, and `sprite2d.h` gains the four-colour `DrawRect`.

**Learned**

- `CWidgetHorseResults::Draw` switches on `ndx - 1` (cases 0 to 4), not on `ndx` (cases 1 to 5).
  - Both give the same jump table, but LSR then keeps the loop counter as `ndx - 1`: `mov r6, #-1` … `adds r6, #1;
    cmp r6, #6; blt`.
  - The other loop needed `ndx < nDataCells`, after an early return when `nDataCells != 7`.
  - A loop counter counting down where the original counts up from -1 points at the counter's other uses.
- A row height chosen per row and added after drawing (`fTop += ...`) has to be an `if`/`else`. The same condition as
  a ternary is merged with the identical test at the top of the loop.
- `RectColoredSquare` matched only when assigned with the four-float constructor,
  `CRect(l + p, b + p, l + p + size, t - p)`. Member assignments kept the operands of one `vadd` the other way round,
  in every order.

**Next**

- `WidgetList` and `WidgetHelpText` (#52).

## 2026-10-20 (unit): Code/FrontEnd Widget (#51, 23 of 24)

**Done**

- `Widget` (`CWidget`, the base of every touch widget, 59/59) builds from `src/`.
- New hand-written headers: `HoldEffect.h` (with `SetScreenCoords` and `SetProgress` inline) and `WidgetHelpText.h`,
  both from their reference headers.
- `Widget.h` gains `GetInitialTouchWidget` inline. `sprite2d.h` gains `SetTexture` and `DrawCircleAtNearClip`.
- One FAKEMATCH, with cleanup issue #275: `CoordsAreInsideWidget` passes copies of `vecCoords` to `CRect::IsInside`,
  so both coordinates load before the branch.
- Left in #51: `WidgetButtonAttack` (in `wip/`). The original compiles its weapon switch, one statement per case, to
  a `tbb` jump table, and ours still becomes a lookup table of string pointers.

**Learned**

- A `CRect` built with the four-float constructor from another rect's fields
  (`CRect(r.left, r.bottom, r.right, r.top)`) is copied with NEON. The temporary is raised to 16-byte alignment and
  the stack is realigned (`bfc`), as in `CWidget::Visualize`. That's a real source shape for the realignment
  `decompiling.md` reproduced with `aligned(16)` in `FrustumSphereCB`.
- A pointer comparison's operand order shows in `cmp`: `pWidget == m_pInitialTouchWidget[i]` gives `cmp r0, r2`, the
  reverse `cmp r2, r0` (`GetPinchDistance`).
- `CWidget::SetTexture` and `ClearTapHistory` are used by the constructor before their definitions, so they're emitted
  right after it, as the original's symbol order shows. Nothing special is needed in the source.
- A literal pool vector can be misread by its first lane: check the `adr`'s target alignment before taking constants
  from it (`Visualize`'s `{2, -2, -2, 2}`).

**Next**

- #51 is done but for `WidgetButtonAttack`. Then the next chunk.

## 2026-10-20 (unit): Code/FrontEnd WidgetButtonEnterCar, WidgetButtonHydraulics (#51, 22 of 24)

**Done**

- `WidgetButtonEnterCar` (22/22) and `WidgetButtonHydraulics` (22/22) build from `src/`.
- `Rect.h`'s `operator==` now compares in the order `left, bottom, right, top`. The original's copies test the
  fields in memory order (`left, top, right, bottom`), and clang reorders them only from that source order.
- `Vector2D.h`'s `operator!=` is `!(v1 == v2)`, as the DWARF's inlining shows (`_Zne` inlines `_Zeq`).
- `TouchInterface.h` gains `LoadTextureDB`/`UnloadTextureDB`, `GetTouchPosition`, `GetTouchDelta` and `IsTouchDown`.
  `sprite2d.h` gains `DrawRotated`.
- Left in #51: `Widget` and `WidgetButtonAttack` (in `wip/`).

**Learned**

- In `CWidgetButtonEnterCar::SetEnterCarVehicleType`, each `case` has its own statement, even where two cases set
  the same texture. Duplicates are tail-merged after switch lowering, so the merged blocks carry no line of their own.
  Grouped `case` labels give the same table but a different block order. That includes `NONE` and `NOT_USED` before
  `CAR`, whose blocks merge with `default`. The gaps in the line table (unlabelled lines between labelled cases)
  revealed this.
- File-static variables (`static bool bAnchorSet, bMovementDetected`) are laid out in order of first use, not
  declaration. A wrong order only shows in the relink (a literal pointing at the wrong byte), not in `funcdiff`.
- `CRect`'s fields are `left, top, right, bottom` in memory, while its constructor takes `left, bottom, right, top`.
  A rect written field by field, with no inlined `CRect` constructor in the DWARF, is assigned member by member.

**Next**

- `Widget` (#51), then `WidgetButtonAttack` from `wip/`.

## 2026-10-20 (unit): Code/FrontEnd WidgetButton, WidgetButtonAnimated, WidgetButtonAnimatedArcade (#51, 20 of 24)

**Done**

- `WidgetButton` (the buttons' base class, 28/28), `WidgetButtonAnimated` (24/24) and `WidgetButtonAnimatedArcade`
  (17/17) build from `src/`.
- `sprite2d.h` gains `CSprite2d`'s constructor and both `Draw` overloads.
- Left in #51: `Widget`, `WidgetButtonEnterCar`, `WidgetButtonHydraulics` and `WidgetButtonAttack` (in `wip/`).

**Learned**

- A function the DWARF places in a header (`CWidgetButton::GetName`/`IsButton`, `WidgetButton.h:43-44`) can be weak
  in its own unit's object yet undefined in every other unit that uses it. Defining it `inline` in the unit's `.cpp`
  reproduces that.
- Named `CRect` locals (`RectUnfilled`, `Rectfilled` in the DWARF) keep their own stack slots. Temporaries share
  one, giving a smaller frame.
- `m_RectScreen = CRect(...)` (one inline constructor call) schedules differently from four member assignments.

**Next**

- `Widget`, `WidgetButtonEnterCar` and `WidgetButtonHydraulics` (#51).

## 2026-10-20 (unit): Code/FrontEnd, 17 widget buttons (#51)

**Done**

- 17 of the chunk's 24 units build from `src/`: the `WidgetButton*` classes AutoHydraulics, BasketballShoot, Drop,
  HelpText, Horn, MissionCancel, MissionStart, Rocket, School, SkipCutscene, Sprint, SwapWeapons, Swim, Targeting,
  VCShoot (its file name has a space), VehicleShoot and Zoom.
  - Each unit also emits the weak copies of `CWidget`'s inline virtuals and of its own inline destructor and
    `GetName`; all of them match.
- `wip/Code/FrontEnd/WidgetButtonAttack.cpp` has 20 of 22 functions (see Learned).
- Left: `Widget`, `WidgetButton`, `WidgetButtonAnimated`, `WidgetButtonAnimatedArcade`, `WidgetButtonEnterCar` and
  `WidgetButtonHydraulics`.
- Headers:
  - `Widget.h` and `WidgetButton.h` are complete: layouts, all 35 vtable slots and the inline virtual bodies from
    the original's copies. `tools/vtables.py` matches all 20 vtables.
  - `TouchInterface.h` has both widget enums, the statics and `GetWidget`.
  - Also: `CSprite2d`'s destructor, `CStats::GetStatValue`, and `CRect::Width`/`Height` with the original's `Abs`.

**Learned**

- An inline virtual defined in a class header is emitted as a weak copy in every unit that emits a vtable
  using it. The header's bodies must be exact: every widget unit compares them.
- `== true` on a `bool`-returning call gives `cmp r0, #1` (the original's form in these units). A plain `if (f())`
  tests against 0.
- A clamp `n > 0 ? (n < 255 ? n : 255) : 0` gives `cmp #1; blt` and lets a constant arm skip the clamp; other
  spellings don't.
- Unresolved (`WidgetButtonAttack`): a 47-case switch returning string literals. The original compiles it to a
  `tbb` jump table, both standalone and inlined; ours always becomes a `switch.table` lookup table of pointers.

**Next**

- `WidgetButton`, `Widget` and the remaining buttons (#51).

## 2026-10-20 (unit): Code/Audio AEAudioEnvironment in wip (#33, 3 of 6)

**Done**

- `wip/Code/Audio/AEAudioEnvironment.cpp` has the whole unit: 6 functions, 3 matching, and both data tables. The
  1,280-float path-loss table and the reverb map were generated from the original's bytes. The file's header
  lists what is left.
- New headers: `AEAudioEnvironment.h` (complete) and a partial `audiozones.h`.

**Learned**

- A `switch` on an `Int16` field loads it sign-extended (`ldrsh`); `if (mode == 7 || ...)` on a copied `Int16`
  local loads it zero-extended (`ldrh`).
- Unresolved: a clamp of a `phi` value that the original keeps as three selects with no `vmin`/`vmax`. Every
  spelling tried folds into `vmax`/`vmin` here (`wip` header).

**Next**

- `Code/FrontEnd` (8/17) (#51): `Widget` and the 23 button classes.

## 2026-10-20 (unit): Code/Audio, six of nine units (#33)

**Done**

- `AEAudioChannel`, `AEAudioEntity`, `AEBankLoader`, `AEMP3Decoder`, `AEMP3TrackLoader` and `OALManagement` build
  from `src/`: 80 functions, all matching. `AEMP3BankLoader`, `AEAmbienceTrackManager` and `AEAudioEnvironment` are
  left.
- Headers:
  - New `AEAudioChannel.h`, `AEBankLoader.h`, `AEMP3Decoder.h`, `AEMP3TrackLoader.h`, `OALManagement.h` and a
    partial `AESmoothFadeThread.h`.
  - `OALManagement.h` has the inline `OALBase` and `OALSource` bodies these units use.
  - Partial third-party headers: OpenAL Soft's `AL/al.h` and the game's custom `mpg123.h.in`. Their types and
    enums are from the DWARF; the prototypes are from the libraries' APIs.
  - `LIBArray.h` now has `OSArray`'s template bodies (add, remove, find, grow, shrink), reconstructed from their
    inlined copies. `LIBZipFile.h` has `ZIPFile`.
  - `CFileMgr::ReadEndian` returns the bytes read, or 0 on an error. `CAEBankLoader` uses the return value;
    no earlier user did.

**Learned**

- `new char[n]` with an `int` `n` adds a negative-size check (`cmp r0, #-1; movle r0, #-1`). The original passed
  an unsigned size (the `strlen` expression).
- A function used before its definition is emitted where it is first used, not where it is defined
  (`CAEMP3Decoder::Feed`, `CAnimBlendNode::CalcDeltasCompressed`). That ordering comes out of clang without help.
- A member store paired with the vtable store in one `strd` comes from a member assigned last in the body
  (`CAEAudioChannel`'s `oalSource`). As the first statement or in the initializer list, it stays separate.
- `(n - 1 - i) * sizeof(T)` and `(n - i - 1) * sizeof(T)` compile differently: the first gives `~i + n`
  (`0x3fffffff - i` before the shift).
- An abstract class's deleting destructor is a single `trap`, and only its base-object constructor (C2) is
  emitted.

**Next**

- The rest of #33 (`AEAudioEnvironment`, `AEAmbienceTrackManager`, `AEMP3BankLoader`), `AnimBlendUpdate` (#118).

## 2026-10-20 (unit): Code/Animation, six of seven units (#118)

**Done**

- `AnimBlendAssocGroup`, `AnimBlendAssociation`, `AnimBlendClumpData`, `AnimBlendHierarchy`, `AnimBlendNode` and
  `AnimBlendSequence` build from `src/`: 107 functions, all matching. `AnimBlendUpdate` (seven frame-update
  callbacks of 0.8 to 2 KB) is left for later.
- Headers:
  - `AnimBlendNode.h` is new.
  - The keyframe, sequence, hierarchy, association, clump-data and association-group headers have the
    declarations and inline accessors these units use.
  - `CAnimBlock` and the animation array are in `AnimManager.h`.
  - Compressed keyframes and their (de)compression inlines are in `AnimBlendKeyFrame.h` and `AnimBlendSequence.h`.
  - `IsClumpSkinned` and `AtomicRemoveAnimFromSkinCB` are in `handy.h`.
- `CQuaternion`'s `QuaternionData` and four-float constructors are inline and call `Set`. `CVector * float` calls
  `float * CVector`. Both follow the DWARF's inlined-call trees; the whole build stays identical.

**Learned**

- Constructors whose stores come out in the wrong order, with the vtable store last in the DWARF line table, use a
  member initializer list. The `ClearListLink` call goes in the body.
- A global defined in a unit that no function uses (`gbInAnimCallback`) still has to be defined there. If it
  isn't, `.dynsym` loses an entry and the whole link shifts. Comparing each piece's symbols with our object's
  (`llvm-nm`) finds it.
- The operand order of a compare against a call decides whether a load is redone after the call (the original
  reloads `pHierarchy->GetHashKey()` after `CKeyGen::GetUppercaseKey`, so the call comes first).
- The select polarity of `if (!flag) x *= y` depends on how the flag is tested. `!(bits & F)` gives the inverted
  `it` predicate; `!IsFlagSet(F)` (an inline returning `bool`) gives the original's. That held in all six callers.
- `strcmpIgnoringDigits`' order of tests came from an empty `if` with an `else if (a != b) return false;`.

**Next**

- `AnimBlendUpdate` (#118's last unit), then the next chunks.

## 2026-10-20 (unit): Code/Renderer weather in wip (#80, 13 of 17)

**Done**

- `wip/Code/Renderer/weather.cpp` has everything but `RenderRainStreaks`. 13 of its 17 functions match,
  including the static initializer; the file's header lists what is left.
- Headers:
  - `weather.h` is complete, with the weather-type and region enums and the inline `IsSunny`/`IsExtraSunny`/
    `IsCloudy`/`IsRainy`/`IsSandStorm`. Their groups are confirmed by the bitmasks the switch lowering left
    (`0x4442a`, `0x22845`, `0x9090`).
  - `CClock`'s `GetGameClockHours`/`Minutes`/`Seconds` are inline, as the DWARF says.
  - `CAESound()`, `CAEAudioEntity()`/`~CAEAudioEntity()` and `CAEWeatherAudioEntity()` are inline.
    `CAEWeatherAudioEntity` has no destructor of its own, so the static's atexit registers
    `~CAEAudioEntity`.
  - `CCollision::DistToLine`, and `CPostEffects`' heat-haze settings.

**Learned**

- A `static const float` table used by one function shows up as local symbols inside `.text`
  (`_ZZN8CWeather6UpdateEvE13WindVariation`). LLVM's ARM constant-pool promotion moved it into the literal pool,
  and a plain `static const float` reproduces it.
- `name.body`/`name.init` symbols for a static local are GlobalOpt's work: a static pointer stored once with
  `new` became a global array plus an "allocated" flag (`RenderRainStreaks`' `xCoor`).
- Two stores in each arm of an if-chain: the order decides what is merged. Store A then B in two arms whose last
  stores match is shared as a tail at machine level. If a third arm ends with the same store, SimplifyCFG sinks
  that store into the join instead (`pPrevRain` and `StreamAfterRainTimer` in `AddRain`).
- An inlined helper with several returns can come out with its pointer selected rather than branched on
  (`Coors = TheCamera.GetPosition(); if (pCoors) Coors = *pCoors;` in `UpdateWeatherRegion`).

**Next**

- The next chunks. `weather` (layout, `Pos` in memory, `RenderRainStreaks`) and `VisibilityPlugins` (four
  functions) can be finished later.
## 2026-10-20 (unit): Code/RwStuff VisibilityPlugins in wip (#151, 85 of 89)

**Done**

- `wip/Code/RwStuff/VisibilityPlugins.cpp` has the whole unit: 89 functions, 85 matching. It stays in `wip/`;
  the file's header lists what is left.
- Headers:
  - `VisibilityPlugins.h` is complete. Its inline `AddWeaponPedForPC`/`ResetWeaponPedsForPC` were checked against
    their copies in `CPed::Render` and `Idle`.
  - A partial `Core/Renderer.h`: `GetFadeDistMult`, `GetLowLodDistanceScale` and `RenderOneNonRoad`.
  - `RwMatrixGetRight`/`RwMatrixGetUp` and `RpAtomicGetClump`.

**Learned**

- When an add's operands come out swapped whatever the source order, Reassociate is ordering them by rank.
  `CalculateFadingAtomicAlpha` matched once the fade distance (`GetFadeDistMult() * 22.0f`) was written again in
  the final expression. Its rank then comes from the last block, and GVN merges the two copies after Reassociate.
- An `and r` kept in a register for two later tests (where we get two `tst`) is a variable holding the masked
  bits (`doorFlags` in `GetDotProductWithCameraVector`). The variable is declared where the original computes it.
- A tail that returns early in the original (`return dotProduct1 + dotProduct3 * 2.5f`), where ours merges both
  arms into a select, is an explicit `return` in that arm. The arm's value is also a separate variable.
- A stack local realigned to 16 (`bfc` on `sp`, `vst1.64 [r:128]`) for a 16-byte struct copy isn't explained by
  memcpy lowering, which stops at 8. `RwSphere sphere __attribute__((aligned(16)))` reproduces it; it is marked
  FAKEMATCH.
- `-mllvm -print-after-all -mllvm -filter-print-funcs=MANGLED` (extra flags to `tools/cc.sh`) shows which pass
  reorders what.
  - `&&` conditions are folded into one `and i1` by the first SimplifyCFG, then ordered by Reassociate's ranks.
    A call before the loads ranks lower, so its compare goes first.
  - The original tests the loaded condition first with the call's compare predicated (`itt gt; vcmpegt`), which
    still isn't reproduced (three `...HiDetailAlphaCB` functions).

**Next**

- The four functions left in `VisibilityPlugins`, or `weather.cpp` (#80) and the next chunks.
## 2026-10-20 (unit): Code/RwStuff ClumpLoad, handy and lights (#150, 10 of 10)

**Done**

- `ClumpLoad` (6 functions), `handy` (46) and `lights` (25) build from source, with every function matching. #150
  is complete, and 133 units now build from source.
- `tools/split.py` writes small constant-pool sections of pieces as mergeable `.rodata.cst16`
  (`docs/source-layout.md`). The plain relink stays identical.
- Headers:
  - The skin plugin's C functions in `rpskin.h`.
  - `handy.h`'s `GETATOMICFROMCLUMP`/`GETSKINFROMATOMIC`/`GETANIMHIERARCHYFROMATOMIC`/
    `GETANIMHIERARCHYFROMSKINCLUMP` as inline functions.
  - `CTimeCycle`'s directional and sky-top getters inline.
  - `RpLightSetFlags`, `RpClumpSetFrame`, `rwObjectSetFlags`/`rwObjectSetParent` and `RpWorldRemoveLight`.
  - `CWeather::LightningFlash` and `CPostEffects::m_fInfraredVisionHeatObjectCol`.

**Learned**

- With `lights.cpp` built, `.rodata` grew by 16 bytes. Its two `RwRGBAReal` initializers sit in a `.rodata.cst16`.
  In the original, ld had merged one of them into `WidgetListShop.o`'s identical constant, but the pieces' plain
  `.rodata` couldn't merge. The fix is the same as for string literals.
- `size != RwStreamRead(...)` and `RwStreamRead(...) != size` differ. The first loads `size` before the call;
  the second reloads it after, since `&size` escaped.
- `if (!(list[i] = Read()))` tests the returned value. Assigning first and then testing `list[i]` reloads the
  element and the array pointer, because the store could alias them without strict aliasing.
- A final struct copy written as separate member copies (`radius`, then `center`) can explain a register
  difference that a single assignment (one `vld1`/`vst1` pair) doesn't.

**Next**

- `weather.cpp` (#80), or the next chunk.
## 2026-10-20 (unit): Code/RwStuff NodeNamePlugin, PipelinePlugin, RwCam, MemoryMgr, TexturePool, TxdLoad and TxdStore (#150, 7 of 10)

**Done**

- Seven `Code/RwStuff` units build from source, with every function matching:
  - `NodeNamePlugin` (9 functions) and `PipelinePlugin` (8).
  - `RwCam` (2).
  - `MemoryMgr` (31).
  - `TexturePool` (no code).
  - `TxdLoad` (12).
  - `TxdStore` (31).
- 130 units now build from source.
- New headers:
  - `Animation/MemoryHeap.h` (the inline accessors the memory manager uses) and `Templates/gtastack.h`.
  - A partial `RWMBR/SDK/src/texdb/batexdb.h`: `TDBArray::Find`, and `TextureDatabaseRuntime` with its inline
    `SetParentName` and `IsRegistered`.
  - `CTxdStore` in full, with its inline slot accessors.
  - `CSprite2d::DrawRect` and `CLoadingScreen::RenderSplash`.
  - `RwCameraGetZRaster`, `RwEngineGetVideoModeInfo` and `RwEngineGetCurrentVideoMode`.
- `CRect`'s four-float constructor is `(left, bottom, right, top)` and stores in that order: the DWARF's parameter
  names and `ConvertingTexturesScreen`'s stores both show it.
  - `IplStore` was its one user. Rewritten as `worldBB(-3000, -3000, 3000, 3000)`, it still matches; its stores
    agree with the new order too.
- `ClumpLoad`, `handy` and `lights` are the rest of #150.

**Learned**

- When the original drops stores that ours keeps, look for code between them and the store that overwrites them.
  - In `InitMemoryTracking`, the original's `PopMemId()` comes before the clearing loop. That lets dead-store
    elimination remove the intermediate `m_id`/heap stores across the `malloc` calls.
  - With the loop in between, the overwrite sits in another block and the stores stay.
- Two inlined copies of a helper in the DWARF can mean the source repeated a whole tail. `InternalRealloc` has
  `InternalMalloc` plus the copy-and-free in both branches. Tail merging kept only part of the duplication, which is
  why a shared tail came out 12 bytes shorter.
- A compare's operand order follows the source: `ms_curDB != db` gives `cmp r0, r4`.

**Next**

- `ClumpLoad`, `handy` and `lights` (#150), then `weather` (#80).
## 2026-10-20 (unit): Code/Renderer windmodifiers and zonecull, worldscan in wip (#80, 2 of 4)

**Done**

- `Code/Renderer/windmodifiers.cpp` (2 functions, plus the inline `Update` in its header) builds from source.
- `Code/Renderer/zonecull.cpp` (25 functions) builds from source. Every function matched on the first compile.
- 123 units now build from source.
- `Code/Renderer/worldscan.cpp` waits in `wip/`:
  - `CalcNewDeltaVal` and `SetExtraRectangleToScan` match.
  - `ScanWorld` is complete but 28 bytes longer than the original. The register allocation diverges: the original
    keeps `Floor(lowestY)` and `Floor(highestY)` as floats across the left edge walk, while ours converts them
    first. Details are in the file's header comment.
- `weather.cpp` is the rest of #80.

**Learned**

- An inlined call's `DW_AT_call_line` gives the source line of every `Floor`/`Ceil`/helper call, even when its
  instructions were scheduled elsewhere. Dump them with `llvm-dwarfdump --name=MANGLED --show-children` and filter
  for the call lines. In `ScanWorld` they fixed the order of the statements around the delta computations.
- A loop bound written as `X < CMaths::Ceil(Max)` compares floats on every iteration. The original casts the bound
  to `Int32`, so the compare is an integer one and the inner loop gets vectorised (`SetExtraRectangleToScan`).
- `CalcNewDeltaVal`'s `isfinite` is libc++'s global template (`_Z8isfiniteIfE...`), not `std::isfinite`.

**Next**

- `Code/Renderer/weather.cpp` (#80), then back to `ScanWorld`.
## 2026-10-20 (unit): Code/Renderer glass (#72, 4 of 4)

**Done**

- `Code/Renderer/glass.cpp` builds from source: 20 of its 22 functions match. The other two are in
  `config/nonmatching.csv`; both are the same size as the original.
  - `CFallingGlassPane::Update`: one `vmul` in the gravity step has its operands swapped.
  - `CGlass::GeneratePanesForWindow`: register allocation (two row pointers swap `r1`/`r2`, and two vector
    subtractions load `y` before `x`).
- 121 units now build from source, and #72 is complete.
- Headers:
  - `glass.h` (from the reference header, plus inline `IsObjectGlass` and `GlassObjectKeepsOwnModel`).
  - `CColTrianglePlane` in `ColTriangle.h`, and `CCollision::CalculateTrianglePlanes`/`TestSphereTriangle`.
  - `CSurfaceInfos_c::IsGlass`, `Fx_c::AddGlass`, and RenderWare's `RWRGBALONG` macro in `bacolor.h`.
  - `CCamera` declares `CGlass` a friend, because `CalcAlphaWithNormal` reads the protected `m_cameraMatrix`.
    **Unconfirmed**: the DWARF records no friends. A public accessor would work as well.

**Learned**

- A function can be inlined into its callers and still have a global out-of-line copy: `FindFreePane`,
  `CalcAlphaWithNormal` and `FindWindowSectorList`.
  - `defsites.py` reports these as "inline", but the piece's symbol table shows them as `T`.
  - They are ordinary functions in the `.cpp`. Declaring them `inline` drops their copies, `.text` shrinks, and
    funcdiff doesn't notice: it only checks the functions we emit.
- Watch for a load hoisted above an early return. `BreakGlassPhysically` loads the pool size before its timer check
  returns, so the source initialised `i` at its declaration (`Int32 i = ObjPool.GetSize();`).
- A condition tested second in the original can be the first in the source. `WindowRespondsToSoftCollision` reads
  as `if (pEntity->GetUsesCollision() && ImpulsMagnitude > 50.0f && ...)`.
  - The original tests the impulse first, then loads the entity flags as a word (`ldr` + `ands`), not a byte.
  - Written in the order the original tests, the flag became a byte load.
- When a temporary vector's stores land in an odd order, check the components. The pane triangles lie in the
  matrix's X–Z plane, so the temporary is `CVector(x, 0.0f, y)`: the zero sits between the two coordinates on the
  stack.
- The order of two global stores can show only in the literal pool. Swapping `RenderHiLightPolys`'s two counter
  resets matched in funcdiff (which ignores pool words) but changed `make`'s `.text`.

**Next**

- `Code/Control/roadblocks.cpp` (#97), or the next chunk.
## 2026-10-20 (unit): Code/Renderer gridref, lightning and Lines (#72, 3 of 4)

**Done**

- `Code/Renderer/gridref.cpp` (5 functions), `lightning.cpp` (no code) and `Lines.cpp` (3 functions) build from
  source. 120 units now build from source. `glass.cpp` is the rest of #72.
- `RwIm3DVertexSetRGBA` (`baim3d.h`) now converts each channel through `RwUInt32` before its byte. Its four users
  (`fluff`, `skidmarks`, `birds`, `Lines`) all match with it.

**Learned**

- `CLines::RenderLineWithClipping` passes float colour channels to `RwIm3DVertexSetRGBA`, and the original masks each
  converted channel (`uxtb`, `uxtb16`, `uxth`). A float converted straight to a byte isn't masked; a float converted
  to `RwUInt32` and then truncated is.
- `ImmediateLine2D` sets both vertices' positions, then both colours. `tools/permuter.py` found the order.

**Next**

- `Code/Renderer/glass.cpp` (#72).
## 2026-10-20 (unit): Code/Control roadblocks in wip (#97)

**Done**

- `Code/Control/roadblocks.cpp` is written and waits in `wip/`. 5 of its 8 functions match: `Init`,
  `ClearScriptRoadBlocks`, `GenerateRoadBlocks`, `RegisterScriptRoadBlock` and `ClearSpaceForRoadBlockObject`.
  - `GetRoadBlockNodeInfo` and `GenerateRoadBlockPedsForCar` are the same size as the original and differ in register
    allocation and store placement.
  - `CreateRoadBlockBetween2Points` is 3240 bytes against 3260.
- Headers for it:
  - From the reference: `Core/Fire.h` (plus `gFireManager`) and `Peds/pedplacement.h`.
  - `CZoneInfo` and `CPopCycle::m_pCurrZoneInfo`, `CTaskSimpleStandStill`, the inline `CTaskComplexWanderCop`
    constructor, `CVisibilityPlugins::SetClumpAlpha`, `CCarCtrl::JoinCarWithRoadSystem` and
    `CPopulation::PickRiotRoadBlockCar`.

**Learned**

- `CreateRoadBlockBetween2Points`'s frame was 8 bytes too big. Struct copies of a `CVector` into a `CMatrix` row
  (`OurMat.GetForward() = DiffUnit`) become a `memcpy` that clang lowers with a NEON `d` register, and that raises the
  source local's alignment to 8. The original copies element-wise: `ldm`/`ldrd` into core registers, and stores
  relative to `sp`. Symptom row in `docs/decompiling.md`.
- `(CGeneral::GetRandomNumber() & 255) < 64` and similar bit tests come out as `and #0xc0; cmp #0x40` (unconfirmed which
  source form the original used; both compile the same).
- `tools/permuter.py` needs `-I` with the source's own directory when the file uses relative includes. It compiles a
  copy in a temporary directory.

**Next**

- Another chunk; come back to `roadblocks.cpp` (#97) with fresh eyes.

## 2026-10-20 (unit): Code/Control Route (#97, 1 of 2)

**Done**

- `Code/Control/Route.cpp` (the pool `operator new`/`delete` of `CPointRoute`, `CPatrolRoute` and `CNodeRoute`) builds
  from source. 117 units now build from source.
- `roadblocks.cpp` (the rest of #97) is in progress. `Init`, `ClearScriptRoadBlocks`, `GenerateRoadBlocks`,
  `RegisterScriptRoadBlock` and `ClearSpaceForRoadBlockObject` match. `GetRoadBlockNodeInfo` is the same size and
  differs only in register allocation. `GenerateRoadBlockPedsForCar` and `CreateRoadBlockBetween2Points` aren't written
  yet.

**Learned**

- To compare one function while others are still stubs, a stub must keep its side effects and use its arguments
  (`asm volatile("" :: "r"(&arg) : "memory")`). Otherwise clang inlines it, deletes its calls (an empty function is
  side-effect free) or stops computing its arguments, and the caller's code shrinks.

**Next**

- The rest of `roadblocks.cpp` (#97).

## 2026-10-20 (unit): Code/win (#199, 5 of 5), osw and event

**Done**

- `Code/win/osw.cpp` (40 functions: the `ps*` platform hooks, `InitialiseLanguage`, `MainGameFunc`, the
  `OS_Application*` entry points, `DoesPadHaveInput` and `CapturePad`, plus the globals) builds from source at `-O2`.
  `Code/win/event.cpp` (2 functions) moves from `wip/` to `src/` at `-O2`: its button loops match once written from 0
  (`for (ButtonNum = 0; ButtonNum < 16; ButtonNum++)`, with `ButtonNum + 1` as the button). 116 units now build from
  source, and #199 is complete.
- Headers:
  - The reference's `win/win.h`, `MSVC PC files/msvc_pch_emu.h`, `OS/OSEvent.h` and `OS/OSLanguage.h`.
  - Partial `Animation/CutsceneMgr.h` (`IsCutsceneRunning`) and `FrontEnd/TouchInterface.h`.
  - Inline `MobileSettings::Set` and `Setting::Set`, and `rwstrchr`.
  - `MousePointerStateHelper`, and declarations for `CMemoryMgr`, `RenderQueue::Initialize`/`Kill`,
    `CText::Unload`, the `CControllerConfigManager` set-up functions and `SCCloudSaveStateUpdate`.

**Learned**

- `funcdiff.py` doesn't check data relocations. With `psGetMemoryFunctions`' table filled with libc's
  `malloc`/`free`, every function matched but `make` showed `.rel.dyn` differing; the table holds `CMemoryMgr`'s
  functions.
- `CapturePad` ORs each button bit without branching: `joyState |= OS_GamepadButton(...) ? K : 0;`.
- In a `switch` that stores rather than returns, the value loaded before the jump table came from the second case.
- `IsCutsceneRunning()` reads only `ms_running`; the line table showed the caller testing `IntroTextIsActiveHack`
  itself.
- `event.cpp` never needed `-O3`. Clang 5 fully unrolls a loop at `-O2` only if its estimated cost stays under 150
  (300 at `-O3`). Writing the loops from 0 brought them under it. `-mllvm -unroll-threshold=N` shows how far over a
  loop is: 160 unrolled the 15-call loop, 170 both.
- Four new or extended symptom rows in `docs/decompiling.md`.

**Next**

- The next chunk.

## 2026-10-20 (unit): Code/win (#199, 3 of 5), GameState

**Done**

- `Code/win/GameState.cpp` (6 functions: `IsPlayingGame`, the `gGameState` switch `DoGameState`, `DoGameRestart`,
  the empty `SaveCheckpoint`, `SaveGameForPause` and `IsSaveGameForPause`) builds from source at `-O2`. 114 units now
  build from source.
- Headers:
  - The `MobileMenu` class with its full layout and inline `IsActive`, and `gMobileMenu`.
  - The reference's `OS/OSPointer.h`.
  - Inline `CPad` key and mouse helpers: `GetReturnJustDown`, `GetAltJustDown`, `GetTabJustDown`, `GetKeyJustDown`,
    `GetLeftMouseButtonJustDown`.
  - Inline `CGenericGameStorage::Get/SetStorageFailed` and `OSArray::n`.
  - Declarations for `AudioEngine`, `CLoadingScreen::SetChunksToLoad`/`DoPCScreenChange`, `CHud::SetHelpMessage`,
    `CMenuManager::UnloadTextures` and `CControllerConfigManager::GetJoyButtonJustDown`.

**Learned**

- `SaveGameForPause`'s save-slot test only matched with its state tests grouped as
  `!(state == eCheckpointSave || state == eOddjobSave) && state != eStartmissionSave && mission && state != eExitSave`.
  Every flat ordering of the same tests (with `&&`, `&` or separate `if`s) stayed 23 or more bytes off. Symptom row
  in `docs/decompiling.md`.

**Next**

- `Code/win/osw.cpp` (#199, about 37 functions, 3.6 KB), then `event.cpp` once there's a way to compile one unit at
  `-O3`.

## 2026-10-20 (unit): Code/win (#199, 2 of 5), protCheck and osw_input

**Done**

- `Code/win/protCheck.cpp` (5 functions: the SecuROM test stubs and trigger/trap display) and `osw_input.cpp`
  (`RsKeyToOSWKey`, a 1019-entry jump table) build from source.
- (**Corrected** in the osw/event entry above: `event.cpp` matches at `-O2` with zero-based loops; no `-O3`.)
- `Code/win/event.cpp` is in `wip/`. `AttachInputDevices` matches, but `PadHandler` only matches when the unit is
  compiled at `-O3`. At `-O2`, clang keeps the loops over the 16 joypad buttons that the original unrolls. Recorded as
  an unconfirmed per-file override in `docs/toolchain.md`.
- Corrected the unit count: 113 units build from source (the docs said 112 before this chunk; one of the earlier
  counts was one too high).
- Headers:
  - The reference's `Renderer/font.h` (with `AsciiToGxtChar`) and `OS/OSKeyboard.h`.
  - `CControllerConfigManager` (layout-complete), `ControlsManager` and `rwstrcmp`.
  - Inline `CPad::GetMapPadOneToPadTwo`.
- Removed `bamesh.cpp`'s own `RWMESHGLOBAL`, which duplicated the one `bamesh.h` got in #31 and warned.

**Learned**

- Two symptom rows (`docs/decompiling.md`): the constant a `switch` jump table loads first comes from the first case
  in the source; and checking `-O3` when the original unrolls a loop of calls that ours keeps.
- Small string constants used by one function go into its literal pool (`adr`), as clang 5 promotes them. Our
  compiler does the same, so `sprintf` formats need nothing special.
- `-O3` makes the units that don't match yet worse (`openglpipe.cpp` 13/20, `InteriorShop.cpp` 7/10), so the game
  as a whole is `-O2`.

**Next**

- `Code/win/GameState.cpp` (a switch on `gGameState` and the save/restart helpers) and `osw.cpp` (#199); then see
  whether they need `-O3` too.

## 2026-10-20 (unit): Code/Vehicles (7/11) (#190), QuadBike and Trailer

**Done**

- `Code/Vehicles/QuadBike.cpp` (12 functions) and `Trailer.cpp` (14) build from source. The library is identical
  with 112 units from source.
- Headers:
  - New `Vehicles/QuadBike.h` and `Trailer.h`, from the reference.
  - The reference's `FrontEnd/HID.h` (with `OSGamepad.h` and `LIBArray.h`) and `Control/record.h`.
  - Inline `CPad::GetAmountMouseMoved`, `mod_HandlingManager` and `CCollision::ProcessColModels`.
  - `RpGeometryGetNumMorphTargets`/`GetNumTexCoordSets` and `RwFrameGetParent`.
  - `CVehicleModelInfo::m_wheelScale` is now public, as the DWARF says.

**Learned**

- Eight symptom rows (`docs/decompiling.md`), among them:
  - wrong call targets that funcdiff can't see (llvm-objdump's PLT labels are one entry off);
  - section creation order and `$d` symbols;
  - the double-evaluating `MIN`/`MAX` macros;
  - reciprocal multiplies;
  - a constant one ULP off, which is a folded expression.
- `ProcessControl`'s damping needed the variables' roles worked out from which values the compiler keeps in core
  registers (`ldr`, `movw`/`movt`) and which in VFP registers. The roles only came out once the code was written with
  `TurnResistance.x` as the per-case value.

**Next**

- The next unclaimed chunks; `_rxOpenGLInstance` (#31) and `Shop_FurnishAisles` (#142).

## 2026-10-20 (unit): RWMBR/SDK/world (5/5) (#31), the OpenGL pipelines

**Done**

- Four of the chunk's five units build from source: `wrldpipe.cpp` (7 functions), `opengllights.cpp` (16),
  `nodeOpenGLWorldSectorAllInOne.cpp` (5) and `nodeOpenGLAtomicAllInOne.cpp` (7). The library is identical with 110
  units from source.
- `openglpipe.cpp` is in `wip/`: 19 of 20 functions match. `_rxOpenGLInstance` is 76 bytes too big. The code is the
  same, but the original keeps `instanceCB` and `meshHeader` in callee-saved registers and ours spills more. None of
  the shapes tried changes it: the loop counter's type, the order of the field stores, the callback test. Being
  bigger, it can't go in `config/nonmatching.csv` either, so #31 stays open for it.
- One FAKEMATCH: the texture coordinate lock test in `_rxOpenGLAllInOneAtomicInstanceVertexArray` is a bitwise `|`
  (cleanup issue #254).
- Headers:
  - New `opengllights.h`, `openglpipe.h`, `wrldpipe.h` and the two node headers.
  - New pipeline headers: `bapipe.h`, `p2define.h`, `p2renderstate.h`, `p2stdcls.h`, `bapipew.h` and the driver's
    `barstate.h`.
  - The emulator's array, lighting, material and matrix calls in `emuinternal.h`, and the OpenGL constants they take
    in `stubbedgl.h`.
  - RenderWare macros: link lists (first, terminator, next, data, add, remove), object sub-type and flag tests, light
    type, world flags, sector atomic type, node parameter data, resource use (`RwResourcesUseResEntry`), mesh prim
    type, matrix flag test, geometry morph targets and texture coordinate sets.
- `docs/workflow.md`: the repository only allows squash merges now. Stacked PRs need a rebase onto `main` after the one
  below is merged.

**Learned**

- Six symptom rows (`docs/decompiling.md`):
  - the order of an `||` decides whether a 16-bit flag test stays 16-bit;
  - testing the other operand first stops a second `if` on the same flag from being threaded away;
  - select arms;
  - masking each product of a packed colour;
  - `.bss` order follows the first reference to each static;
  - element-wise copies against `memcpy`.
- LLVM shrinks a static that only ever holds 0 and one other constant into a `bool`: `openglLightsMaxLights` is a
  `RwUInt32` set to 8, but the binary keeps one byte and selects 8 with `movne r, #8`. Write the `RwUInt32` the DWARF
  has.
- The original has a bug: the world sector instancer declares the prelit colours as `GL_FLOAT` (the atomic one uses
  `GL_UNSIGNED_BYTE`). Reproduced as is.

**Next**

- The next unclaimed chunks (#190 and on); `_rxOpenGLInstance` (#31) and `Shop_FurnishAisles` (#142).

## 2026-10-20 (unit): Code/Renderer (13/16) (#77), skidmarks and RealTimeShadow

**Done**

- `Code/Renderer/skidmarks.cpp` (9 functions) and `RealTimeShadow.cpp` (51: the shadow cameras, the real-time shadows
  and their manager) build from source; the library is identical with 106 units from source.
- One FAKEMATCH: `CRealTimeShadow::Update`'s type test, written as two branches with the same body (cleanup issue #252).
- Headers:
  - `CRGBA::operator=` is now inline in `color.h`, as the DWARF says. It changed none of its 23 users' matches.
  - `Renderer/RealTimeShadow.h` comes from the reference. New partial `RwStuff/VisibilityPlugins.h`,
    `Pipes/CustomBuildingRenderer.h` and `Pipes/MBR/CustomBuildingDNPipeline.h` (the day/night balance inlines), and
    RenderWare's `baimras.h`.
  - Added `CShadows::StoreRealTimeShadow`, `CTaskSimpleJetPack` (the whole class; 6/6 vtables match), and handy.cpp's
    `_BUGFIX` Im2D wrappers and `RpClumpGetBoundingSphere`.
  - RenderWare macros: Im2D vertex setters; the camera's raster, frame and current camera; frame matrix; light frame;
    geometry flags; atomic flags, render callback and bounding sphere; texture filter and addressing; raster size.
- `docs/workflow.md`: PR titles start with the issue number (user decision).

**Learned**

- Five symptom rows (`docs/decompiling.md`): how a global is read (accessor or field) changes what gets hoisted; a
  second element indexed directly; inline operators; two compares against a range check; a `bool` value against a
  threaded jump.
- RenderWare's texture filter and addressing macros are read-modify-writes of a 32-bit field. LLVM narrows them to
  byte stores (`strb` at +0x50 and +0x51), which is what the original has.
- Counting funcdiff's `!` lines is a poor guide once a function's size changes: everything after the change shifts.
  An edit distance over the instructions with the registers normalised (a scratch script, not in the repo yet) showed
  what was left much faster. Worth adding to `tools/`.

**Next**

- The next unclaimed chunks, smallest first (#190, #31); `Shop_FurnishAisles` (#142).

## 2026-10-20: Code/Interiors (#142, 2 of 3) and a CI disk fix

**Done**

- `Code/Interiors/InteriorOffice.cpp` (7 functions) and `InteriorInit_overlay.cpp` (7: `InteriorManager_c::Init`,
  the furniture loader and its tables) build from source; the library is identical with 104 units from source.
- `InteriorShop.cpp` is in `wip/` with 9 of 10 functions matching: `Shop_FurnishAisles` is left (what was tried is at
  the top of the file). #142 stays open for it.
- Headers: `Interiors/Interior.h`, `FurnitureManager.h`, `InteriorManager.h`, `InteriorGroup.h` (from the reference,
  with `g_furnitureMan` and its stores, `g_interiorMan`), `CFileLoader::LoadLine(u_native)`.
- CI (PR #250): the build on main after #249 ran out of disk while Nix copied the unpacked NDK into the store. A
  first step now deletes the runner's preinstalled SDKs (.NET, Android, GHC, CodeQL...): 14 GB free before, 40 GB
  after, about 3 minutes.

**Learned**

- Six symptom rows (`docs/decompiling.md`): undefined arguments from dead argument elimination, an out-of-line copy
  funcdiff can't see missing, a callee inlined because its IR is smaller (two calls sunk into one), `(x | 1) == 3`,
  early-out block placement, stack slots shared by size.
- `locals.py` doesn't list every local: `Office_FurnishCenter`'s `right`, `top`, `offX`, `offY` only show in
  `llvm-dwarfdump --name=... --show-children`, which also gives the lexical blocks.
- Text order follows first reference (`docs/decompiling.md` §3): `FurnishOffice` calls `Office_FurnishEdges` and
  `Office_FurnishCenter`, so they come right after it although defined later.

**Next**

- `Shop_FurnishAisles`; then the next unclaimed chunks, smallest first (#77 Renderer, #190, #31).

## 2026-10-20: Code/Objects (#145), BreakObject, DummyObject and HandObject

**Done**

- `Code/Objects/BreakObject.cpp` (33 functions: the breakable geometry plugin, `BreakObject_c`, `BreakManager_c`),
  `DummyObject.cpp` and `HandObject.cpp` (8) build from source; the library is identical with 102 units from source.
  Decompiled from the code and the DWARF only.
- Headers:
  - New hand-written: `Objects/BreakObject.h` (the plugin structs and both classes), `Objects/HandObject.h`.
  - New partial: `Objects/ObjectData.h` (`CObjectInfo`), `Effects/fx.h` (`Fx_c`), `fxSystem.h` (`FxSystem_c`, full
    layout), `fxUtils.h` (`FxPrtMult_c`), `fxEmitter.h` (`RenderBegin`/`RenderAddTri`/`RenderEnd`), `RwStuff/lights.h`.
  - Additions: `CDummyObject::CreateObject`/`UpdateFromObject`, `CMirrors::TypeOfMirror`,
    `CPostEffects::IsVisionFXActive`, `GetFirstAtomic`, `RpAnimBlendClumpInit`, RenderWare's `RwObjectGetType`,
    `RpAtomicGetGeometry`, `RpGeometryGetMaterial`, `rwstrlwr` and the hierarchy push/pop flags.
  - `HAND_OBJECT` (5) for `ObjectCreatedBy` is a guess at the name (**unconfirmed**; not in the DWARF).

**Learned**

- Four symptom rows (`docs/decompiling.md`): a signed `new[]` count's overflow check, stores through a local but
  reads through `*pp`, a struct copy that went through the stack, and an early return before a loop.
- `BreakableStreamRead`'s `new char[(uint32)allocSize]` cast is **unconfirmed**: the DWARF has `allocSize` as
  `int32`, and only the cast drops clang's check.

**Next**

- The next unclaimed chunks, smallest first (#142 Interiors, #77 Renderer).

## 2026-10-20: Code/SaveLoad (2/2), GenericGameStorage and PCSave (#153)

**Done**

- `Code/SaveLoad/GenericGameStorage.cpp` (14 functions), `GenericGameStorage_overlap.cpp` (18: the save and load
  loops, the work buffer, the checksum), `PCSave.cpp` (5) and the no-code `MemoryCardFileMgr.cpp` build from source;
  the library is identical with 99 units from source.
- Decompiled from the code and the DWARF only (user decision: not from gta-reversed, which nothing checks against the
  binary). `docs/decompiling.md` and CLAUDE.md say so.
- `tools/split.py` writes 8-aligned string literal pieces as mergeable `.rodata.str1.8` (20 pieces); the plain relink
  stays identical. Without it, this unit's `.rodata.str1.8` was padded 4 bytes longer in the relink.
- Headers:
  - New hand-written: `SaveLoad/GenericGameStorage.h` (the class, `CDate`, `CSimpleVariablesSaveStructure`, the
    `SaveDataToWorkBuffer`/`LoadDataFromWorkBuffer` templates) and `SaveLoad/pcsave.h` (inline error-code accessors).
  - New partial: `Control/garages.h`, `restart.h`, `setpieces.h`, `shopping.h`, `stuntjump.h`, `tag.h`,
    `gangwars.h`, `pickups.h`, `FrontEnd/Radar.h`, `CloudSaves.h`, `MobileMenu.h`, `Renderer/PostEffects.h`,
    `Peds/PopCycle.h`, `Core/ropes.h`.
  - `Save`/`Load` declarations in about a dozen existing headers.
  - `EndianBuffer()` is inline (no out-of-line copy, no static initialiser for `ms_WorkBuffer`).

**Learned**

- Five symptom rows:
  - declarations placed after a statement reorder the stack guard's store;
  - an unused local holding a call result;
  - a backward constant-count loop;
  - promoted strings resolved by `adr` (the original swaps the save and sync error messages);
  - `.rodata.str1.8` padding.
- funcdiff ignores call targets: `__aeabi_memcpy` against `__aeabi_memcpy4` only showed in `make`. The template's
  copy needed `(void *)` casts.
- Inline functions defined in a `.cpp` after their caller (`OpenFileForWriting`, `CloseFile`) are still inlined
  there; their out-of-line copies are ordinary globals. The DWARF marks them inline because they were inlined.
- Bool results and parameters compared with 1 (`cmp r0, #1`) are written `== true` / `!= true` throughout this
  code; `!x` gives `cmp r0, #0`.

**Next**

- The next unclaimed chunks, smallest first (#145 Objects, #142 Interiors, #77 Renderer).

## 2026-10-20: Progress reporting and CI

**Done**

- `tools/report.py` (`make report`) writes the decompilati.onl report: 867 of 15,682 functions, 126,682 of
  3,979,688 bytes matching (3.2%).
- `.github/workflows/build.yml`: on every push to `main` and every PR it downloads the APK and keeps its native
  libraries, then runs `make report`. On `main` it uploads the `armv7_report` artifact for decompilati.onl's GitHub
  App.
- `nix/ci-shell.nix` gives CI the build's tools without devenv's reverse-engineering ones. A clean worktree with
  only `lib/` built identical and wrote the report in about a minute.

**Learned**

- **Corrected:** the progress baseline (15,721 functions, 3,987,406 bytes) counted 39 NDK library functions
  (7,718 bytes) as Game: libandroid_support's musl stdio and multibyte code and libgcc's `_arm_cmpdf2`. The
  baseline is now 15,682 functions and 3,979,688 bytes. RenderWare (1,905) and Platform (459, split as OSWrapper
  50,002 / NVIDIA 19,786 / OpenAL 708 bytes) match the earlier figures exactly.
- The relink needs `libOpenAL32.so` and `libImmEmulatorJ.so` besides `libGTASA.so`, so CI needs the APK's whole
  `lib/armeabi-v7a`.
- Out-of-line copies of inline functions reach their file through `DW_AT_abstract_origin`, not
  `DW_AT_specification`.
- decompilati.onl's GitHub App only parses objdiff's report format from artifacts, and only imports into projects
  whose dashboard artifact setting names the artifact (or is `*`). The report is now objdiff's format by default.

**Decided**

- Reports go through the GitHub App and a workflow artifact, not the API key (user decision).
- CI gets the game's libraries from a password-protected copy of the APK. They live only for the run and aren't
  cached.

**Next**

- Done the same day: the APK is served from `gtasa.alma.mu` (nginx basic auth on alexis.loading.es, set up by the
  user with a script; the session's permission checks refused the SSH hop). The first CI run built identical.
- The user: register the project and install the GitHub App.
- Later: count `data`, and maybe report `wip/` units as non-matching.

## 2026-10-20 (unit): mblur, streamingdebug, 2dEffect, antennas, birds (#67); all PRs merged

**Done**

- The user asked for PRs to be merged by the agent. The 24 open PRs (#210 to #241) are merged into `main`,
  bottom-up with merge commits. Two needed `main` merged into their branch first:
  - #218: one playbook row.
  - #213, the audio headers: it branched off #212 and was never in the stack. `main`'s copies of its headers were
    supersets.
  `docs/workflow.md` and the `decompile-unit` skill now say to merge.
- `Code/Renderer` (3/16):
  - `mblur.cpp`: 14 functions.
  - `streamingdebug.cpp` and `antennas.cpp`: no code.
  - `2dEffect.cpp`: 33 of 34 functions. `CScripted2dEffects::GetIndex` is in `config/nonmatching.csv`; its
    inlined copy matches. The stream reader's case order is a FAKEMATCH (cleanup #242).
  - `birds.cpp`: 6 of 7 functions. `CBirds::Update` is in `nonmatching.csv`: same size, one commuted `vmul`.
  The library is identical with 95 units from source.
- New partial headers: `Renderer/birds.h`, `Renderer/clouds.h`, `Renderer/mblur.h`. Also a much fuller `2DEffect.h`
  (the attribute structs, `CEffectUserList`, `CScripted2dEffects`) and declarations in `Sprite.h`, `specialfx.h`,
  `weather.h`, `WaterLevel.h`, `Collision.h`, `TxdStore.h`, `handy.h`, `batextur.h` (`RwTextureGetRaster`) and
  `baim3d.h` (`RwIm3DVertexSetU`/`V`).

**Learned**

- Three symptom rows: bytes packed in declaration order, `static const` local arrays as `_ZZ` symbols in the literal
  pool, and a member re-read instead of cached.
- The DWARF lists variables declared on one line in reverse order: `VertR, VertG, VertB` means
  `UInt8 VertB, VertG, VertR;`.
- **Corrected:** #216 made `CWorld::GetIsLineOfSightClear` return `Bool8` to reproduce a compare with 1 in
  `CEventGunShot::AffectsPed` (wip). `CBirds::CreateNumberOfBirds` only matches with `bool`, so it's `bool` again,
  and that compare is unexplained.
- In the original, `operator*(const CVector &, float)` inlines `operator*(float, const CVector &)` (the DWARF nests
  them), but writing it that way breaks `CreateNumberOfBirds`. **Unconfirmed** how the original wrote them.
- gta-reversed's `Birds.cpp` had the constants guessing would have missed: the index list, `6.28f`, a `/ 6` phase
  offset, and a fade from `0.7` of the range.

**Next**

- The next unclaimed chunks, from `main`, merging each PR when `make` is identical.

## 2026-10-19 (unit): Building.cpp and IplStore.cpp (#43)

**Done**

- `Code/Buildings/Building.cpp` (20 functions with the vtables' inline copies) and `IplStore.cpp` (33) build from
  source; the library is identical with 90 units from source. gta-reversed's `IplStore.cpp` gave the logic, with
  differences:
  - `SetIplsRequired` passes `SetIfInteriorIplIsRequired` for high interiors and `SetIfIplIsRequired` for the current
    area (the other way round in gta-reversed).
  - `LoadIpls` only takes mission vehicles that are SIMPLE, PHYSICS or ABANDONED.
  - `LoadIplBoundingBox` only records entities that have a LOD in `ppEntityArrayToUpdate`.
- Header fixes:
  - `CRect::IsInvalid` is `left > right || bottom > top`, and `CRect::DoesIntersect(v, r)` is
    `v.x >= left - r && ...`. Their compare forms come from the code; no other decompiled unit uses them.
  - `CEntity` befriends `CIplStore`, which reads `m_iplIndex` directly.
  - The streaming flags (`STREAMING_GAME_REQUIRED` and so on) and the cleanup types (`CLEANUP_CAR`, `CLEANUP_CHAR`)
    are defines with values from the code.
- New partial headers: `Buildings/IplStore.h`, `Core/FileLoader.h`, `Collision/ColAccel.h`, `Vehicles/cargen.h`,
  `Objects/DummyObject.h`; `CMissionCleanup::GetMissionEntities`, `CMenuManager::MessageScreen`.

**Learned**

- Five symptom rows. Two are worth repeating here:
  - The null path of an inlined `CPool::New()` survives or not depending on the statement order after it.
  - `bb += call()` and a local copy compile differently.

**Next**

- More unit chunks.

## 2026-10-19 (unit): Transmission, VehicleAnimGroupData, WaterCreatures (#194)

**Done**

- `Code/Vehicles/Transmission.cpp` (6 functions), `VehicleAnimGroupData.cpp` (5) and `WaterCreatures.cpp` (20) build
  from source. All 31 functions match, and the library is identical with 88 units from source. Two FAKEMATCHes with
  cleanup issues: #238 (a clamp in `CalculateDriveAcceleration`), #239 (the speed-burst reset in
  `WaterCreature_c::Update`).
- New partial headers: `Animation/AnimBlendSequence.h`, `AnimBlendHierarchy.h` and `AnimBlendKeyFrame.h`;
  `CAnimBlendStaticAssociation` in `AnimBlendAssociation.h`; `Vehicles/VehicleAnimGroupData.h`, `WaterCreatures.h`
  and `WaterLevel.h`.

**Learned**

- `CEntity::CFlags::bdummy` is a full-width bitfield (`uint32 bdummy : 32`). Clang writes its DWARF exactly like a
  plain member's. Only as a bitfield do writes to `m_nFlags` become the original's 64-bit `ldrd`/`strd`. The other
  decompiled units are unaffected. `tools/dwarf2h.py --check-src` skips its `offsetof` (`FULL_WIDTH_BITFIELDS`).
- `CGeneral::GetRandomNumberInRange(int, int)` has no `+ 1`; `General.h` had one (no decompiled unit used it yet).
- `CalculateDriveAcceleration` is self-recursive in the source. The compiler turned the recursion into the loop.
- Symptom rows for those, for `MIN`'s double evaluation and for the order of case groups in a jump table.

**Next**

- More unit chunks.

## 2026-10-19 (unit): BoneNode.cpp and IKChain.cpp (#163)

**Done**

- `Code/Ragdoll/BoneNode.cpp` (30 functions: the bone nodes, Euler/quaternion conversion, limits, slerp blending) and
  `IKChain.cpp` (46: the IK chains, the CCD solve in `MoveBonesToTarget` and the look-at and point-arm manager) build
  from source; the library is identical with 85 units from source. gta-reversed's `BoneNode.cpp`, `IKChain.cpp` and
  `IKChainManager.cpp` gave the logic; the mobile build skips the task-type checks and has the limit clamps compiled
  out (`ClampLimits*` are empty).
- RenderWare macros reproduced from RenderWare 3.7 (`rtquat.h`, new `tool/slerp/rtslerp.h`):
  `RtQuatConvertToMatrix`, `RtQuatModulusSquared`, `RtQuatReciprocal`, `RtQuatSlerp` and its sine
  (`RwSinMinusPiToPiMacro`, FreeBSD's `__kernel_sin` polynomial in float; its locals `z`, `v`, `r` are in the DWARF).
  Their bodies match the code term by term; which headers define them is unconfirmed.
- Header changes: `CEntity::GetRwMatrix` checks `m_pRwObject` (Entity.h lines 528 to 530); `List_c::GetHead` and
  `GetNext` are inline (fxList.h lines 122 and 123); the IK tasks in `TaskBasic.h`; `AnimBlendClumpData.h`,
  `RwStuff/handy.h`, `Effects/fxManager.h`; `RWPLUGINOFFSET`, `RwV3dAdd`, `RwV3dCrossProduct`.

**Learned**

- Reassociate canonicalises commutative operands by rank even without fast-math, ranking loads and calls by source
  position. `EulerToQuat` only matched once the cosines were all computed before the sines; the constraints on the
  call order could be solved by brute force from the original's operand orders.
- Four more symptom rows (that one, `180.0f / PI`, a `bool8` passed through a ternary, inline list accessors).

**Next**

- More unit chunks.

## 2026-10-19 (unit): PC_PlantsMgr.cpp and its overlay (#64)

**Done**

- `Code/Pipes/PC_PlantsMgr.cpp` (33 functions: the plant and procedural-object triangle cache) and
  `PC_PlantsMgr_overlay.cpp` (6: the mobile `Initialise`, `ReloadConfig` and `CPlantSurfPropMgr::Initialise`) build
  from source; the library is identical with 83 units from source. gta-reversed's `PlantMgr.cpp`,
  `PlantLocTri.cpp` and `PlantColEntEntry.cpp` gave the logic. The mobile build drops the rendering (`Render` is
  empty, the `Dbg*` functions return true) and the texture and model loading in `Initialise`.
- New headers: `Pipes/PC_PlantsMgr.h`, `Pipes/PC_GrassRenderer.h`, `Objects/ProcObjects.h`, `Core/SurfaceTable.h`,
  `Collision/Collision.h`, `Collision/ColTriangle.h`, `RwStuff/TxdStore.h`; `RpAtomicGetFrame`, `CWeather::Wind`
  and the `CMatrix` overload of `TransformPoints`.
- `CEntity::IsInCurrentArea` compares `CGame::currArea` first: the code tests 13 first, but only that source order
  gives the original's block layout and hoisted loads.

**Learned**

- Four more symptom rows: constant-argument calls for partial inlining, short-circuit operand order, list unlinks
  that test the stored head, and component zeroing for vector stores.
- The global `CRGBA m_AmbientColor` registers no destructor although `~CRGBA() {}` is user-provided: GlobalOpt drops
  `__cxa_atexit` calls to empty destructors, so an inline empty destructor is consistent with the original.

**Next**

- More unit chunks.

## 2026-10-19 (unit): pedpath.cpp and phones.cpp (#92)

**Done**

- `Code/Control/pedpath.cpp` (5 functions, the grid route search with its blockades) and `phones.cpp` (21) build
  from source; the library is identical with 81 units from source. Neither has a reference source (re3 is taken
  down, gta-reversed doesn't have them); both were written from the disassembly, the line table and the DWARF's
  locals.
- New headers: `Control/pedpath.h`, `Animation/AnimManager.h`, `Animation/List.h`; `CAnimBlendAssociation`'s
  layout and flag, blend and callback members; `CPhoneInfo` and `CPhone` in `phones.h`. `CPad::EnableControlsPhones`
  and `DisableControlsPhones` are inline (`Pad.h` lines 818 and 819 in the DWARF).
- Two cleanup issues for the FAKEMATCHes in `phones.cpp`: `CPhoneInfo::Update`'s case order (#233) and
  `FindNearestFreePhone`'s declaration order (#234).

**Learned**

- `funcdiff.py` ignores where relocations point, so a function can be OK while its literals name the wrong static.
  `make` caught two: the statics' `.bss` order (first reference, so `gPhoneInfo` is defined after the callbacks)
  and `CPhoneInfo::Initialise`'s store order. Compare `llvm-objdump -dr` of ours and the piece.
- Four more symptom rows: the relocation targets above, a float field in a core register (how the field is reached),
  a constant one ULP off (`28.0f * 0.85f`), and a search loop's first pass forwarding a stored value.

**Next**

- More unit chunks: `Pipes (2/2)` (#64) and the remaining `Code/Control` chunks.

## 2026-10-19 (unit): RenderWare materials and meshes (#28)

**Done**

- `RWMBR/SDK/world/bamateri.cpp` (18 functions), `bamatlst.cpp` (11) and `bamesh.cpp` (15, with the mobile index
  buffers through `emu_Arrays*`) build from source; the library is identical with 79 units from source.
- New headers: `src/plcore/baerr.h` (with RenderWare's `RWERROR` macro: the core plugin ID and `_rwerror`),
  `src/babintex.h`; `RwMalloc`/`RwFree`/`RwRealloc` macros in `balibtyp.h`, the stream helpers in `babinary.h`, the
  plugin stream functions in `batkreg.h`, the `emu_Arrays*` declarations in `gl2toes2/emuinternal.h`.

**Learned**

- Four more symptom rows (a duplicated tail with a store each, two returns against a select of shifts, block order
  and `cmp #-1`, nested type tests against switch formation).
- RenderWare's own idioms help: the material list searches are `while (j--)`, `RpMaterialCreate` sets its colour
  through a local `RwRGBA color` (in the DWARF), and `RpMaterialDestroy` clears the texture with
  `RpMaterialSetTexture(material, NULL)`. The material free list's block size is 256 here (RenderWare's default is
  smaller): `.data` showed it after `make`.

**Next**

- More unit chunks: `Control (10/27)` (#92: `pedpath.cpp`, `phones.cpp`), `Pipes (2/2)` (#64).

## 2026-10-19 (unit): fluff.cpp (#70)

**Done**

- `Code/Renderer/fluff.cpp` builds from source (30 functions: plane trails, escalators, the empty plane banners and
  moving things); the library is identical with 76 units from source.
- Header bodies from the DWARF's inlined copies: `CPool::GetNoOfFreeSpaces` is `m_nSize - GetNoOfUsedSpaces()`,
  `CEntity::UpdateRwMatrix` takes `GetRwMatrix()` into a `pRwMatrix` local first, `CTimeCycle::GetSkyBottom*` are
  inline. New partial headers: `Renderer/fluff.h` (with `CEscalator`'s inline constructor/destructor), `Sprite.h`
  (`TempVertexBuffer`), `RWMBR/SDK/src/pipe/p2/baim3d.h` (Im3D, with RenderWare's vertex macros and the `tempRGBA`/
  `tempV3d` temporaries the DWARF records).

**Learned**

- Four more symptom rows (a 2-byte tail call to the next function, `MIN`/`MAX` double evaluation, shrink-wrapping
  and local declarations, header bodies from inlined locals).
- Reading branch targets wrong cost an hour on `CPlaneTrail::RegisterPoint`: its zero-time path joins the shift
  path's tail (the time is set when the slot was empty too, as in gta-reversed). Check where each branch lands
  before searching for scheduling causes.

**Next**

- More unit chunks: `RWMBR/SDK/world` (2/5) (#28), `Control (10/27)` (#92), `Pipes (2/2)` (#64).

## 2026-10-19 (unit): trafficlights.cpp (#109)

**Done**

- `Code/Control/trafficlights.cpp` builds from source (14 functions, 5.8 KB, gta-reversed as the guide); the library
  is identical with 75 units from source.
- New partial headers from the DWARF: `Core/TimeCycle.h` (with the inline `GetSpriteSize`/`GetSpriteBrightness`/
  `GetLightsOnGroundBrightness`), `Renderer/Coronas.h`, `pointlights.h`, `Shadows.h`, `Control/gamelogic.h`,
  `trafficlights.h`, `FrontEnd/MobileSettings.h` (`Get` inline); `CLightAttr`, `CBrightLights`, `CShinyTexts`,
  `ThePaths`. `CVector::operator/=` now multiplies by `oof = 1.0f / f`, the local the DWARF records.

**Learned**

- Four more symptom rows: literal pool order follows phi (variable) order, a `switch` keeps a select-chain value,
  `MAX(50, x)` vs `MAX(x, 50)` changes InstCombine's select folding, and `return a && b` vs `if (...) return true`.
- `DisplayActualLight`'s pedestrian light corners: the original's `V1` is gta-reversed's `vecCorner2`.

**Next**

- More unit chunks: `fluff.cpp` (#70), `RWMBR/SDK/world` (2/5) (#28).

## 2026-10-19 (unit): AudioEngineInit_overlay.cpp (#42)

**Done**

- `Code/Audio/AudioEngineInit_overlay.cpp` builds from source (19 functions: `CAudioEngine::Initialise` and the
  initialisers it inlines, from the radio track manager to the audio entities' static ones); the library is identical
  with 74 units from source.
- New partial headers from the DWARF (layouts checked): the audio engine, hardware, track managers, frontend, script,
  collision, door, explosion, fire, weather and water cannon entities, `IOPAudioRPC.h`, `AEStreamThread.h`, OpenAL's
  `alc.h`, `FrontEnd/loadingscreen.h`, `Audio/PC/ModelToVoice.h`. `CAEPhysicallyPlayingSound`'s constructor and
  destructor are inline and empty (no symbols for them anywhere; the `new[]` has an array cookie).

**Learned**

- `CAEAudioUtility::StaticInitialise` writes `m_sfLogLookup[1][1]` in its loop, not `[i][1]` (gta-reversed has the same
  bug): LLVM sinks the store out of the loop, so only the last `log10f` is left.
- The symptom table has four new rows: a `char` store blocks SLP vectorisation of the int stores around it, an inlined
  helper's early `return` versus `break` changes jump threading in its callers, and store orders can be brute-forced.
- `CWeaponEffects::Render` (3.7 KB, #198) has no reference source: gta-reversed leaves it unreversed, and the mobile
  version adds coop crosshairs and triangle markers. Parked; `WeaponEffects.cpp`'s other ten functions are simple.

**Next**

- `WeaponEffects.cpp`'s `Render` when there's time for a long one; the unclaimed chunks are now all 5.5 KB or more
  (`trafficlights.cpp` #109, `fluff.cpp` #70, `RWMBR/SDK/world` (2/5) #28 are the smallest).

## 2026-10-19 (unit): string literals merge again; uvanim, WeaponInfo (#18, #198 1/2)

**Done**

- `tools/split.py` writes a piece's string literal sections as mergeable `.rodata.str1.1` sections again, so ld
  merges a compiled unit's literals with them as the original link did (`docs/source-layout.md#next`): the relink
  stays identical, 85 pieces have one, and `CIniFile::LoadIniFile` builds from source (its tail-merged `""`), which
  empties `config/nonmatching.csv`.
- `Code/Weapons/WeaponInfo.cpp` (its weapon names table shares 16 strings with earlier objects) and
  `RWMBR/SDK/plugin/uvanim/rpuvanim.cpp` and `stdkey.cpp` (RenderWare's UV animation plugin) build from source; the
  library is identical with 73 units from source. #18 is done; #198 still has `WeaponEffects.cpp`.
- New partial headers: `uvanim/rpuvanim.h`, `tool/dict/rtdict.h`, `plugin/matfx/rpmatfx.h`, `plcore/babinary.h`, and
  RenderWare macros (`RwFreeListAlloc`/`Free`, `RwMatrixSetIdentityMacro`, `RwStreamWriteChunkHeader`).

**Learned**

- ld.bfd merges string sections in place: each object's surviving strings stay at its position (45 separate string
  runs in `.rodata`), dropping only duplicates of earlier ones and suffixes of others. A section that isn't plain
  `.rodata.str1.1` shows itself by padding before it (`OSWrapperInt.o`'s 16-aligned `"AppThread"`).
- `RwMatrixSetIdentityMacro` on an uninitialised local `RwMatrix` stores flags of -1 (`undef | flags` folds to all
  ones): `CreateDummyAnim`.
- A static function with two call sites stays out of line where one call site gets inlined: `CreateDummyAnim` is
  called from both branches of the dictionary lookup, and the calls merge after inlining was decided.

**Next**

- `WeaponEffects.cpp` (its 3.7 KB `Render`), `AudioEngineInit_overlay.cpp` (#42); more small chunks.

## 2026-10-19 (unit): skeleton.cpp, Code/Bugstar, OctTree.cpp (#164, #121, #148)

**Done**

- `Code/skeleton/skeleton.cpp` (34 functions, RenderWare's sample skeleton with the preset views), the three
  `Code/Bugstar` units (`BugstarInterface.cpp`, `BugstarPC.cpp`, the code-less `BugstarPS2.cpp`) and
  `Code/Clothes/OctTree.cpp` (24 functions) build from source; the library is identical with 69 units from source.
  Stacked on #226.
- `tools/cc.sh` adds libc++'s include paths for C++ (`docs/toolchain.md`): `skeleton.cpp` calls `acos(float)`,
  which needs libc++'s `<math.h>` overloads. No unit changed, libjpeg stays at 186/189. `dwarf2h.py`'s layout check
  now includes `<math.h>` before its `#define class struct`, which broke libc++'s templates.
- New partial headers: `skeleton/skeleton.h` (all its types), `skeleton/platform.h` (the `ps*` layer; the name is
  RenderWare's convention, **unconfirmed** here), `RwStuff/setup.h`, `RwStuff/MemoryMgr.h`,
  `OSWrapper/OS_BASE/OS/OSSystem.h`, `Bugstar/BugstarPC.h`, `Clothes/OctTree.h`; RenderWare macros
  (`RwCameraGetFrame`, `RwMatrixGetAt`/`Pos`, `RwV3dDotProduct`/`Scale`/`Sub`, `rwPI`, `rwsprintf`, `rwstrcat`,
  `rwsscanf`, `rwObjectGetParent`) and the `RwEngine*` declarations.

**Learned**

- `funcdiff.py` can't see a literal pool's entries swapped between two globals (they're relocated bytes): `make`
  caught it twice (`RsDestroyPresetViews`, `COctTree::ReduceTree`), both fixed by swapping two stores.
- `COctTree` lives in a `CPool<COctTree, COctTree>` through class `operator new`/`delete`; the pool's inline
  `GetSlot` check survives where the result is passed to a call and folds away where it's dereferenced.
- Playbook rows for the rest: `memcpy` into a `char` buffer, `new char[int]`'s length check, copy-loop counters,
  `if (x < 0)` first, an empty `if` branch, reading a matrix's position before the calls, one exit for a shared
  result, RenderWare's `RsSetDebug`.

**Next**

- More small chunks (`RWMBR/SDK/plugin` 3/3, `Code/Weapons` 3/3, `RWMBR/SDK/world` 2/5, ...); `TimeCycle.cpp`,
  `Game.cpp`, `Main.cpp`; FAKEMATCH cleanups #217 and #219.

## 2026-10-19 (unit): Code/Network, gl2toes2 (1/4), eecdstream_osw, jpeg.cpp (#144, #11, #61, #149)

**Done**

- `Code/Network` (6 units: `NetMessages`, `NetworkPC`, `network` and the code-less `GameNet`, `NetGames` and
  `netload`), `RWMBR/SDK/gl2toes2/EmuBufferReading.cpp`, `EmuCustomShader.cpp` and `EmuDebug.cpp`,
  `Code/IOP/cdstream/eecdstream_osw.cpp` (17 functions) and `Code/jpeg/jpeg.cpp` (18 functions) build from
  source; the library is identical with 64 units from source. One PR for the four chunks, stacked on #225.
- `NetMessages.cpp`'s callback table (`CBArray`) names 42 callbacks, which needed the task classes they belong to:
  `TaskBasic.h`, `TaskJumpFall.h`, `TaskEmergencyServices.h`, `TaskSecondary.h` (vtables checked) and additions
  to `TaskCarAccessories.h`.
- New partial headers: `rq/RenderQueue.h` (its inline `QueueCommand`/`QueueData`/`ApplyQueued`), `rq/RQMatrix.h`,
  `rq/RQShader.h`, `gl2toes2/emushader.h`, `gl2toes2/emuinternal.h`, and `OSWrapper/OS_BASE/OS/OSMutex.h`,
  `OSSemaphore.h`, `OSThread.h`, more of `OSFile.h`.
- `jpeg.cpp` includes libjpeg's own `jpeglib.h`, configured for the game, from `build/thirdparty/jpeg-6b`:
  `tools/configure.py` has a per-directory `INCLUDES` table for that.
- `tools/locals.py` prints each parameter's and local's type.

**Learned**

- `eecdstream_osw.cpp`'s `pReadInfo` locals are `volatile CdStreamReadInfo *`, although neither the struct nor the
  global is volatile: that's why `CdStreamGetStatus` reads `error` twice and `CdStreamRemoveImages` keeps the inlined
  `CdStreamSync`'s unused return-value load. Hence the type in `locals.py`.
- Where a local is declared changes the code: `JPegCompressScreenToBuffer` matched only with `dest_mgr` declared
  after the three global assignments (its DWARF line, 100), not at the top.
- The order of an `||`'s operands decided the load order in `CdStreamInitThread`, and the statement order of two
  stores to unrelated globals in `emu_DebugDrawWhenBlendEnabled` (the line table had it).
- `ApplyPanelDamageToCar`'s seven nibble updates are one form, `(m & Mask) != (v & Mask)` and
  `(m & ~Mask) | (((v >> s) & 0xf) << s)`: `eor`/`tst`/`bfi`, and `and`/`bic`/`orr` for the first nibble.
- The `CdStream` thread is launched with priority 3, one past `OSTP_HIGH` (how the source spelled it is
  **unconfirmed**).

**Next**

- `gl2toes2` (2/4 to 4/4), the rest of the small chunks; `TimeCycle.cpp`, `Game.cpp`, `Main.cpp`; FAKEMATCH
  cleanups #217 and #219.

## 2026-10-19 (unit): five tiny chunks (#7, #15, #62, #195, #200)

**Done**

- `RWMBR/SDK/os/mbr/osintf.cpp` (2 functions), `Code/VU/CustomGrassPipe/PlantSurfPropMgr.cpp` (5 functions and its
  static initializer), and the code-less `OSWrapper/OALWin8/Soft/xaudio2.cpp`, `Code/MSVC PC files/XboxHelper.cpp`
  and `Code/HASP4/CHasp.cpp` build from source; the library is identical with 53 units from source. One PR for the
  five, as each is a few lines. Stacked on #224.
- RenderWare's `TRUE`/`FALSE` (`batypes.h`), `RwEngineInstance` and `RWSRCGLOBAL` (`balibtyp.h`), and the
  `rwstrcpy`/`rwstrlen` wrappers (`rwstring.h`), as macros (none of them is in the DWARF).

**Learned**

- `CPlantSurfPropMgr::m_SurfPropTab` is declared with an unknown bound and defined as `[57] = {}`: that's what makes
  clang zero it in a static initializer (`__aeabi_memclr4`) although it's in `.bss`.
- `_rwpathisabsolute` is one return expression (the line table has only two lines), not a chain of `if`s.

## 2026-10-19 (unit, wip): Code/Core (14/18), all but TimeCycle (#135)

**Done**

- `Code/Core/Timer.cpp` (17 functions), `user.cpp` (14) and `VarConsole.cpp` (no code) build from source; the
  library is identical with 48 units from source. Left: `TimeCycle.cpp` (a 4.5 KB static initializer and the
  5.5 KB `CalcColoursForPoint`). Stacked on #223.
- New partial headers: `Renderer/specialfx.h` (the four `COLMISSION*` colours every including unit constructs),
  `Control/onsctime.h`, `Control/entryexits.h`, `Core/zones.h`, `FrontEnd/hud.h`, `Core/user.h`,
  `skeleton/skeleton.h` (`RsTimer`), `OSWrapper/OS_BASE/OS/OSTime.h` (`OS_TimeAccurate`).

**Learned**

- `tools/defsites.py`'s "inline" for a function in a `.cpp` means it was also inlined somewhere, not that it was
  declared `inline`: adding the keyword put `GetOSWPerformanceTime` in a COMDAT section and broke the relink.
- `specialfx.h` defines `static const CRGBA COLMISSIONMARKER(255, 0, 0, 255)` and three more, so every unit that
  includes it has four 4-byte statics and a static initializer calling `CRGBA`'s out-of-line constructor.
- `CTimer` on Android keeps PC's logic under other names: `timerDef.GetTime`/`millisecondRatio`, and statics
  `gSuspendDepth`, `gTimerRunning`, `oldTimerValue`, `suspendTimerValue`.
- The line table showed `Initialise`'s chained assignments (four "previous time" fields on one line).

**Next**

- `TimeCycle.cpp`, `Game.cpp`, `Main.cpp`; chunks with smaller units.

## 2026-10-19 (unit, wip): Code/Core (8/18), all but Game and Main (#129)

**Done**

- `Code/Core/General.cpp`, `Globals.cpp`, `inifile.cpp`, `KeyGen.cpp`, `LoadMonitor.cpp`, `localisation.cpp`,
  `MapStats.cpp` (no code), `ModelIndices.cpp` and `obrstr.cpp` build from source (47 functions, plus
  `CIniFile::LoadIniFile` taken from its piece, see below); the library is identical with 45 units from source.
  Left in the chunk: `Game.cpp` and `Main.cpp`, which call into about a hundred classes (several, like `CCamera`,
  needing full layouts). Stacked on #222.
- `tools/graft.py` drops mergeable string sections nothing references.
- New headers: `Core/inifile.h`, `Core/LoadMonitor.h`, `Core/obrstr.h`, `Core/controllerconfig.h`,
  `FrontEnd/Frontend.h` (`CMenuManager`'s full layout), `Renderer/sprite2d.h`; `ABS`/`MIN`/`MAX` macros in
  `Maths.h`; declarations in `fileMgr.h`, `carctrl.h`, `population.h`.

**Learned**

- `CGeneral`'s clamps and `ABS` leave no inlined-call record in the DWARF: macros, not `CMaths` functions.
  `GetRadianAngleBetweenPoints` keeps its odd `π/2` arithmetic literally (`π/2 − t + π/2`), as there's no
  fast-math to fold it.
- `CIniFile::LoadIniFile`'s `SetDir("")` points into `Init_overlay.o`'s strings: the original link tail-merged the
  empty string there. The relink can't reproduce that while the pieces' strings aren't mergeable, so the function
  (which matches) comes from its piece (`config/nonmatching.csv`; `docs/source-layout.md`, Next).
- `strcat(s, "  ")` is folded into two stores, but the `"  "` constant stays in a mergeable string section that
  would have moved `Profile`'s strings in the relink; the original had merged it away, hence the graft change.
- The line table placed the clamps (`MAX` then `MIN` on two lines) and the store orders of `CLocalisation`'s
  setters, and showed `CLoadMonitor::EndFrame` multiplying in both branches.

**Next**

- `Game.cpp` and `Main.cpp` to finish #129; the remaining `Code/Core` chunks; cleanups #217 and #219.

## 2026-10-19 (unit): Code/Core (10/18) decompiled (#131); API 24 headers

**Done**

- `Code/Core/Pools.cpp`, `Profile.cpp`, `QuadTree.cpp`, `Range2D.cpp`, `Range3D.cpp` and `references.cpp` build from
  source (53 functions); with `ps2keyboard` and `PtrList` (done before) the chunk is complete, and the library is
  identical with 36 units from source. Stacked on #220.
- `tools/cc.sh` compiles with `-D__ANDROID_API__=24` (was 14): the original imports `rand`, `srand`, `atof`,
  `strtof` and `sigemptyset`, which the headers only declare as functions from API 21 on (`CRange2D` calls `rand`;
  below 21 it's an inline `lrand48` call). Every decompiled unit still matches, and libjpeg goes from 185 to 186 of
  189 (`output_message` writes to `stderr`, a symbol from API 23 on). See `docs/toolchain.md`.
- New headers: `Core/Profile.h`, `Core/QuadTree.h`, `Core/Range2D.h`, `Core/Range3D.h`, `Core/references.h`,
  `Control/Route.h`, `Task/TaskAllocator/taskallocator.h`, `Vehicles/Heli.h`, `Objects/CutsceneObject.h`,
  `Weapons/ProjectileInfo.h` (partial, with their layouts); `CPtrList()` and `~CPtrListSingleLink()` inline in
  `PtrList.h`; `CRect::DoesIntersect`'s comparisons turned round (its first test case); `GAME_OBJECT`/
  `MISSION_OBJECT`/`TEMP_OBJECT` defines in `Object.h`.

**Learned**

- An explicit cast on `memcpy`'s arguments drops their alignment (`__aeabi_memcpy` instead of `memcpy4`).
- `&aRefs[C] + 1` and `&aRefs[C + 1]` schedule a loop's increments differently.
- A member in the constructor's initializer list (`m_rect(bb)`) avoids the default constructor's dead stores; the
  line table tells which members were initialised there.
- `QuadTree`'s sector rectangles are computed from the local copy, and its point lookup returns directly from each
  branch rather than through `ChildIndex`.
- The piece for `references.cpp` has two `.text` sections (`Init` alone in an 8-aligned one); one compiled `.text`
  relinks identically, so it's how the split records an aligned start, nothing in the source.
- The original also imports `__sF` (pre-API-23 `stdio`), so something was built with older headers: **open**.

**Next**

- The remaining `Code/Core` chunks; FAKEMATCH cleanups #217 and #219; the `Events.cpp` near misses.

## 2026-10-19 (unit): Code/Core (3/18) decompiled (#124)

**Done**

- `Code/Core/accident.cpp`, `Clock.cpp`, `Crime.cpp`, `Debug.cpp`, `Directory.cpp` and `Dummy.cpp` build from source,
  and `animViewer.cpp` and `DebugBugVisualiser.cpp` (no code) as comment-only sources (58 functions); the library is
  identical with 30 units from source. Stacked on #218 for `Core/Dummy.h`.
- New headers: `Core/Accident.h`, `Core/Clock.h`, `Core/Directory.h`, partial `Core/fileMgr.h` (with
  `ReadEndian`'s body, unconfirmed), `Text/text.h` and `Text/messages.h`; additions to `Core/Debug.h`,
  `Core/Dummy.h`, `Core/Stats.h`, `Peds/Ped.h` (`IsPedPointerValid`), `Peds/PlayerPed.h` (`GetWantedLevel`'s body) and
  `OSWrapper/OS_BASE/OS/OSFile.h`.
- FAKEMATCH cleanup #219: `GetNearestFreeAccidentExceptThisOne`'s locals declared against the DWARF's order.

**Learned**

- The line table (`tools/lines.py`) found two shapes no permutation would have: `CAccidentManager`'s loops increment
  `i` mid-body in a `while` (line 93 between the element on 92 and the test on 94), and `CClock`'s rollovers are
  ordered days-then-hours inside the loop.
- A `cmp #31; bls` against our `cmp #32; blo` isn't the operand or its type: the `if` body wasn't the next block when
  the branch was selected. `CClock::NormaliseGameClock` writes its day and month rollovers as one-shot `while` loops.
- `printf("...\n")` becomes `puts` with a fresh string in an unmergeable `.rodata`; a literal passed to `puts` lands in
  `.rodata.str1.1`, which ld moves at link time (`CDirectory::AddItem`).
- `CAccident` declares constructors and a destructor in the DWARF that no unit defines; declaring them makes
  `CAccidentManager` call them, so `Accident.h` leaves them out (with a comment).
- `CClock::Update` tests cheat 18, `FASTWEATHER_CHEAT` in the DWARF's `CCheat::eCheat` (gta-reversed calls it the faster
  clock); the source uses the DWARF's names.

**Next**

- FAKEMATCH cleanups #217 and #219; the remaining `Code/Core` chunks; the `Events.cpp` near misses.

## 2026-10-19 (unit): Code/Peds (2/9) decompiled (#155)

**Done**

- `Code/Peds/CivilianPed.cpp`, `CopPed.cpp`, `DummyPed.cpp`, `EmergencyPed.cpp` and `Gangs.cpp` build from source
  (50 functions); the library is identical with 22 units from source. Stacked on #216 for its headers.
- New headers: `Peds/CivilianPed.h`, `Peds/DummyPed.h`, `Peds/EmergencyPed.h`, `Peds/Gangs.h`, partial
  `Core/Dummy.h` and `Control/carctrl.h`; `CPopulation`'s group tables and two inline lookups.
- `tools/lines.py`: an original function's instructions grouped by the source line they came from.

**Learned**

- A class whose destructor is implicit in the original must not declare one: a declared-but-undefined virtual keeps
  the vtable out of the unit and stops the constructor's calls from being devirtualised (`CEmergencyPed`).
- `if (!f()) A; else B;` and `if (f()) B; else A;` test the bool differently (`cmp #0; beq` vs `cmp #1; bne`).
- The line table (`tools/lines.py`) shows the original's statement order and where each return or branch belongs.

**Next**

- FAKEMATCH cleanup #217 (`AddCriminalToKill`'s store order); the remaining `Code/Peds` chunks.

## 2026-10-19 (unit, wip): Code/Event (1/2), Events.cpp (#114)

**Done**

- Every function of `Events.cpp` is written in `wip/Code/Event/Events.cpp` (777 in the compiled unit, including the
  inline copies it emits): 760 match. The 17 that don't are same-size or a few bytes off; the unit stays in `wip/`
  until they do, as `config/nonmatching.csv` takes only one or two.
- Headers the unit needed: partial `Renderer/2DEffect.h`, `Renderer/weather.h`, `Peds/population.h`,
  `Task/TaskCarAccessories.h`, `Task/TaskCarUtils.h`, `Core/Stats.h`, `Core/Haptics.h` (with the TouchSense
  wrappers), `Core/localisation.h`, `Animation/RpAnimBlend.h`; inline bodies for `CMatrix::GetRight/GetUp`, the fight
  and use-gun tasks' accessors, `CTaskComplexWalkRoundCar`'s getters; defines for `MISSION_CHAR` and the abort
  priorities (not in the DWARF).
- `tools/locals.py`: an original function's parameters, locals and inlined calls from the DWARF.

**Learned**

- The DWARF drops an inlined call whose instructions all fold away (an accessor turned into an address, a
  `GetMatrix` CSE'd with an earlier one): its absence from `locals.py`'s list proves nothing.
- More shapes, now in the playbook's symptom table: inline bodies for accessors (an out-of-line one blocks CSE),
  `case` order for the literal pool, `+=` over a fall-through, where a guard sits relative to an inline call, one
  loop vs two, unrolled `||` conditions.
- gta-reversed's reconstruction (PC) gave `ComputeDamageAnim`'s structure; the Android code differs in places
  (random choices through `GetRandomNumberInRange`, a constant knock-down health).

**Next**

- The 17 near misses (most are block layout or register allocation), then move the unit to `src/` and open the PR.
- FAKEMATCH cleanup issue #215 (`InformRespectedFriends`'s index through a second variable).

## 2026-10-19 (unit): Code/Event (2/2) decompiled (#115)

**Done**

- `Code/Event/EventGroup.cpp` (25 functions), `EventSources.cpp` (1) and the code-less `EventCounter.cpp` build from
  source; the library is identical with 17 units from source. Branched from #5's PR for its headers.
- `tools/graft.py` puts the mapping symbols before a function's static (a named local symbol), as the original
  does; the first unit with one (`GetEventGlobalGroup`'s `pEventGlobalGroup`).

**Learned**

- Shapes that mattered (now in the playbook's symptom table): a pointer kept in a local before a loop, an array
  element written again instead of the local, flags declared in reverse order, a separate `n++`, and
  `if (!a && !b) x = false;` over a default.

**Next**

- More `Code/Event`-related units: `Events.cpp` (#114) has 102 of its 149 functions in `wip/`.

## 2026-10-19 (later): Audio headers (#6)

**Done**

- #6: `CAEAudioHardware`'s header (and what it includes) and the two partial headers of the `AEStreamingDecoder`
  unit completed; the rest of the audio set came with #3. 167 headers pass `--check-src`, the audio vtables and
  in-class virtuals match, the library is identical. Details in [headers.md](headers.md#hand-written-headers).
- Two `CAESoundManager` functions reproduced to confirm `CAESound`'s accessors; they match and wait in
  `wip/Code/Audio/AESoundManager.cpp`.

**Learned**

- A found-flag declared `bool` and one declared `Bool8` (`unsigned char`) give different loops: the original's
  `uxtb` before the final test gives the type away.

**Next**

- All six header chunks are in PRs (#210-#212 and #6's); the unit chunks next, smallest first or by directory.

## 2026-10-19 (latest): Task and event headers (#5)

**Done**

- #5's headers: the task base classes, timers and manager, the event handler and group, and the ~120 event classes
  with their inline bodies, plus what those bodies reach (`CPedIntelligence`, `CPedGroup`, `CPlayerPed`, `CWanted`,
  `CPad`, `CTheScripts`, several task headers' getters). 160 headers pass `--check-src`, 253/253 vtables match, the
  library is identical.
- All 277 in-class event virtuals have bodies that match their out-of-line copies.
- 102 functions of `Events.cpp` that had gone into the header by mistake (see Learned) moved to
  `wip/Code/Event/Events.cpp`, the first file under `wip/`: 92 match, 8 are near misses, 2 need the constructors.
- `tools/vtables.py` reaches classes with only protected virtuals and no virtual destructor; new `tools/virtcheck.py`
  compares in-class virtuals with the original's copies and flags bodies that belong in a `.cpp`.

**Learned**

- **Out-of-line copies don't make a virtual in-class**: virtuals defined in a `.cpp` have them too. Only
  `defsites.py` tells. A check over all headers (emit the vtables, intersect with the out-of-line functions) found
  the 102 event functions and one from #3 (`CVehicle::GetDooorAngleOpenRatio(eDoors)`, fixed on #3's branch).
- A getter's inlined copy may load through the containing object; check the base register before mapping an offset
  to a field (one generated getter was wrong that way and is fixed).
- Two calls that differ in one argument, in an if/else, compile to one call with a select; `if (c) return true;
  return false;` keeps a call's result normalised where `return c;` tail-calls. More in headers.md.
- `extern "C"` on globals in the generated `.cpp.h` files is an artifact (no linkage name for C++ globals).

**Decided**

- Unit code written while doing headers goes to `wip/` until the unit is taken up, in the original's line order.

**Next**

- PRs #210, #211 and #212 (#5) for review; then #6 (audio headers) and the unit chunks; `Events.cpp` has a head
  start in `wip/`.

## 2026-10-22 (later): Core system headers (#4)

**Done**

- #4's headers (`CPools`, `CTimer`, `CGeneral`, `CWorld`, `CStreaming`, the remaining model infos, sectors, pointer
  and entry info lists) with all their inline bodies; 130 headers, 30/30 vtables, library identical. Details and what
  confirmed them in [headers.md](headers.md#hand-written-headers).
- `Code/Core/PtrList.cpp` decompiled whole (8/8 functions): 14 units now build from source.

**Learned**

- Friends aren't in the DWARF; inlines that reach protected members need them.

**Next**

- PRs #210 (#3) and #4's for review; then #5/#6 (the remaining header chunks) and unit chunks.

## 2026-10-22: The entity hierarchy's inline bodies (#3, part 2)

**Done**

- Every inline function the #3 headers define now has a body (about 600 counting template instances; 117 headers,
  all passing `--check-src`, 25/25 vtables, the library still identical). Confirmed through ~40 reproduced users and
  the out-of-line copies of the in-class virtuals; table in [headers.md](headers.md#hand-written-headers).
- New tools: `tools/inline_code.py` (an inline's code inside its users, from the DWARF's inlined-subroutine
  ranges), `tools/refheader.py` (start a header from the reference), `tools/gotrefs.py` (the globals a function
  loads), `inline_users.py --code`.

**Learned**

- In-class virtuals have out-of-line copies: emitting the class's vtable in a probe (defining its key function)
  compares them all at once with `funcdiff.py`.
- An explicit `inline` keyword on an in-class definition raises clang's inlining threshold; the original relied on
  it (`CCamera::IsSphereVisible`).
- `CVector(const RwV3d &)` initialises its base; a file-static global is addressed PC-relative; a loop's bound
  being a parameter or a member changes the code; a switch's default through a variable differs from a return.
  Details in headers.md.

**Next**

- PR #210 for review; then #4 (core systems), and the `cleanup` issues.

## 2026-10-21 (later): Entity hierarchy headers (#3, part 1)

**Done**

- Merged #208 (FAKEMATCH, playbook, skill) and #209 (RenderWare headers); #2 closed.
- #3: the entity hierarchy's 44 headers (the classes and what they include), all passing `--check-src`;
  `tools/vtables.py` checks vtables against the original's, and all 21 match. `CPlaceable`'s most-used inline bodies
  written from their users' code.

**Learned**

- A derived class's trivial destructor is an alias of its base's (constructor aliases), so the original's vtable
  slot carries the base's name.
- Game headers shouldn't take the generator's `X.cpp.h` declarations wholesale (data definitions, include cycles).

**Next**

- The remaining 549 inline bodies of #3, most-used first; then #4 (core systems).

## 2026-10-21: Cleanup tracking, a playbook, RenderWare headers (#2)

**Done**

- Merged #201/#202 (maths headers and units), closed #1 and #143.
- With the user: workarounds that match but aren't likely the original's are tagged `// FAKEMATCH: <why>`, listed
  by `make fakematches`, and get a `cleanup` issue (#203-#207 for the six in `Code/Maths`); `docs/decompiling.md` is
  the playbook for a unit, and `.claude/skills/decompile-unit` follows it for agents (PR #208).
- **#2:** the 44 RenderWare headers the game uses, from the reference plus each file's API, all passing the layout
  checks; `RQVector`'s inlines written and partly confirmed; `Renderer/color.cpp` decompiled with them. Details in
  [headers.md](headers.md#hand-written-headers).

**Next**

- Header chunks #3 (entity hierarchy) and on; the `cleanup` issues.

## 2026-10-20 (night): Functions taken from the original

**Done**

- `config/nonmatching.csv` + `graft.py --from-piece`: a decompiled unit can go under `src/` with a same-size function
  that doesn't match yet; the build takes that function from the piece (bytes, relocations, mapping symbols, unwind
  entry). `make diff` reports such functions separately. Validated with `Code/Maths/Matrix.cpp` (47/48 from source,
  `CCompressedMatrixNotAligned::DecompressIntoFullMatrix` from the original): the library is identical. All six
  `Code/Maths` units now build from `src/`.

**Learned**

- Function order in an object is LLVM's creation order (first reference or definition), so definitions must follow
  the original's source order (DWARF line numbers) for the layout to match; `funcdiff.py` can't see layout.

- Digging into `DecompressIntoFullMatrix` (headers.md, the open item): the instruction-selection scheduler places
  the up vector's copy after `Reorthogonalise`'s loads; IR order and debug intrinsics don't matter; volatile loads
  land where the original's are. A way to look at a function's machine code after every pass: compile its IR with
  `-Xclang -disable-llvm-passes -mllvm -print-after-all -mllvm -filter-print-funcs=NAME`.

- **`DecompressIntoFullMatrix` matches** with an empty memory barrier after reading the cross product's components
  (a stand-in for whatever the original had there; it emits no code). All 48 functions of `Matrix.cpp` and all six
  `Code/Maths` units now match from source; `config/nonmatching.csv` is empty again.

**Next**

- Merge #201 and #202, close #1 and #143; header chunk #2 (RenderWare types).

## 2026-10-20 (evening): Operand order, and a permuter

**Done**

- `Quaternion.cpp` matches (9/9) and builds from source; `Matrix.cpp` is at 47/48 in `wip/` (left:
  `CCompressedMatrixNotAligned::DecompressIntoFullMatrix`). Five of the six `Code/Maths` units now build the identical
  library.
- `tools/permuter.py`: hill-climbs the order of a block of statements against the original.

**Learned**

- The order of a commutative operation's operands comes from Reassociate's ranks, i.e. from where loads and calls
  are in the function: that's what the earlier brute force over operand orders couldn't move. Details in
  [headers.md](headers.md#hand-written-headers).
- `-(a * b)` vs `-a * b`; the 12-byte copy alignment question is open (headers.md).

**Next**

- `DecompressIntoFullMatrix`, then close #143; header chunk #2 (RenderWare types).

## 2026-10-20 (later): Maths headers (#1) and the maths units (#143)

**Done**

- **#1, PR #201:** hand-written maths headers (`Maths.h`, `Vector.h`, `Vector2D.h`, `Rect.h`, `matrix.h`,
  `Quaternion.h`) and the RenderWare types they need; all pass the new `dwarf2h.py --check-src`. New tools:
  `defsites.py` (where each function was defined: inline in a header, or out of line) and `inline_users.py` (the
  smallest functions that inlined each inline, to test its shape). See [headers.md](headers.md#hand-written-headers).
- **#143 (stacked on #1):** `Maths.cpp`, `Rect.cpp`, `Vector.cpp` and `EulerAng.cpp` match and build into the
  identical library. `Quaternion.cpp` matches 8/9 functions (not `Set(float, float, float)`), `Matrix.cpp` 40/48
  (not `RotateX/Y/Z`, `SetRotate(float, float, float)`, `Rotate`, `Reorthogonalise`, `ForceUpVector`,
  `DecompressIntoFullMatrix`); both wait in `wip/Code/Maths/`.
- Header fixes found through them: `CMatrix()` inline, `InitSlerp` inline (and its `!= 0` test), `<stddef.h>` in
  `matrix.h`, `RwMatrixUpdate`/`RwMatrixDestroy` declared in `bamatrix.h`.

**Learned**

- See [headers.md](headers.md#hand-written-headers): `DW_AT_inline` isn't the `inline` keyword; float operation
  order follows the source; commutative operand order doesn't; `memmove` vs `memcpy`; Shoemake's Euler code.
- Brute force over statement orders and operand orders (thousands of compiles, minutes each) didn't crack
  `CQuaternion::Set(float, float, float)` or `CMatrix::RotateY`: the difference is in some other structure. The
  Rotate functions are the re3 shape up to the order of four multiplies' operands.

**Next**

- The open functions in `wip/` (a different approach: compare the LLVM IR shapes that give each schedule).
- The other header chunks (#2 RenderWare types, #3 entities, ...).

## 2026-10-20: The chunk issues

**Done**

- With the user: size-capped chunks (up to ~20 KB of code, by directory, in link order; bigger units alone) and
  header chunks first. `tools/chunks.py` builds the plan (`config/chunks.csv`) and created the **200 issues**: #1–#6
  headers (maths, RenderWare types, entity hierarchy, core systems, tasks and events, audio), #7–#200 units, labelled
  `decomp` and by area, the 10 smallest `good first issue`.
- `docs/workflow.md`: claiming a chunk, branches, checking with `make`, pull requests, what done means.

**Learned**

- The counted code is about 4.0 MB in 638 units; 53 units are over 20 KB (`Core/Camera.cpp` is 148 KB).

**Next**

- The header chunks, then units.

## 2026-10-19 (late night): Per-unit reports, four more units

**Done**

- `make` reports per decompiled unit when the library doesn't match (`funcdiff.py --list`, fed by
  `build/decompiled.txt` from `configure.py`); `make diff` runs that check on its own.
- Four stubbed-out units: `Control/bridge.cpp` (ten `.bss` statics), `Core/ps2keyboard.cpp`, `Renderer/rubbish.cpp`,
  `Vehicles/cranes.cpp`. `src/Code/Core/dma.h` has the game's typedefs. Library identical with all six units.

**Learned**

- Clang lays out a unit's globals in `.bss` in definition order, so the order of the definitions follows from their
  addresses.

**Next**

- Units needing real headers: `Renderer/color.cpp` (RenderWare's `RwRGBA` union), `Audio/AEAudioEntity.cpp`
  (`CAESound`'s layout), `Core/ModelIndices.cpp` (a table of `MI_*` globals). Then a chunk plan for GitHub issues,
  to agree with the user.

## 2026-10-19 (night): COMDAT groups

**Done**

- Pushed the Makefile and the first unit.
- The pieces now put every weak symbol's section (2,191 inline functions, 121 vtables, 5 data objects) in a COMDAT
  group signed with its name, with its unwind section; text and `.bss` are cut at them. The relink stays
  byte-identical.
- Second unit, `src/Code/Audio/AEStreamingDecoder.cpp`: its vtable makes it emit the inline `GetHeader()`, which ld
  now discards in favour of the earlier piece's copy, as in the original. Library identical.
- `graft.py` keeps group sections ahead of their members.

**Learned**

- clang (this version) signs a group with the symbol's own name, and puts the function's `.ARM.exidx` section in it.
  Constructor calls of inline classes go to C2 directly, so there are no C1/C2 alias pairs among the weak symbols.
- Source shape again: `GetHeader()` is `m_pStream ? m_pStream->GetHeader() : NULL`, and the destructor clears
  `m_pStream` only inside its `if`.

**Next**

- More units; `make` naming the units that differ; then GitHub issues per chunk (ask first).

## 2026-10-19 (evening): The Makefile and the first decompiled unit

**Done**

- Pushed the byte-identical relink.
- `Makefile` and `tools/configure.py`: each unit from `src/<source>` when it exists (compiled with `tools/cc.sh`),
  from its piece otherwise; linked with `build/split/link.sh` (now takes the object directory and output) and
  compared. All pieces: identical, about 3 s once the pieces exist. Tested with the partial `General.cpp` from
  `experiments/flags`: it compiles, links and reports the per-section diff; removing it rebuilds just that unit.
  Details in [source-layout.md](source-layout.md#the-build).
- `split.py --diff LIB` compares a library with the original without splitting.

- **The first decompiled unit in the matching build**: `src/Code/Collision/ColLine.cpp` (with partial hand-written
  headers at the original paths). `tools/graft.py` swaps a compiled object's debug info for its piece's;
  `elfwriter.py` gained an object reader and section groups. The library stays byte-identical.

**Learned**

- One original source file name has a space: `Code/FrontEnd/WidgetButtonVCShoot .cpp`.

- The original objects had no `FILE` symbol, but clang writes one; the graft drops it. Every game object lists its
  unnamed `.debug_str` locals before its other locals.
- Declaring `CVector()` without an inline body made `CColLine`'s constructor call it: header shape matters as much
  as source shape.

**Next**

- COMDAT groups in the pieces, before units with inline functions or templates (source-layout.md#next).
- More small units (`ColPoint.cpp`, `Maths.cpp`, ...); `make` reporting which units differ.
- GitHub issues per chunk once that works (ask the user first).

## 2026-10-19 (later): The whole file is byte-identical

**Done**

- The user chose a 1:1 file over accurate debug info: the relink now reproduces **all of `libGTASA.so`**, DWARF,
  `.symtab`, `.strtab` and section headers included (identical SHA-256). Method in
  [source-layout.md](source-layout.md#the-relink).
- Replaced GAS with `tools/elfwriter.py`, which writes the pieces as ELF objects directly.
- `tools/dwarflayout.py` finds each compile unit's slice of every debug section; `split.py` copies the slices into
  its object, with `.debug_str` rebuilt per object from the offsets its DIEs use.
- Pieces are split into the original objects' **input sections**, recovered from ld's `$d` mapping symbols, and
  ownership in the data sections is now per input section.
- `tools/zipmember.py` fetches one file from a remote zip by range reads; `tools/fetch-thirdparty.sh` uses it for
  the Windows NDK's `libgcc.a`.

**Learned**

- **ld.bfd writes a `$d` at the start of every input section without mapping symbols** of its own
  (`elf32_arm_output_arch_local_syms`), in link order, into `.symtab`'s last group. Clang never emits mapping
  symbols in data sections, so these 5,110 symbols are a map of every game object's data input sections, and of
  their order within the object. That's a far better ownership oracle than anchors alone: it found one wrong anchor
  (`.rodata` `0x618e38`).
- An unwind section whose entries were all merged away still gets its `$d`, at the next entry's address; one of
  them (`osw.o`'s `.text.startup`) sits on crtbegin's entry.
- The original was **linked on Windows**: its libgcc debug info (two compile units, two strings) only matches the
  Windows NDK r15c's `libgcc.a`. Its code is the same as the Linux NDK's.
- The order of compile units in `.debug_info` is the link order, for all 715 game objects (now what `units.py`
  uses). ld writes a `FILE` symbol named after the input path when an object has none, so objects are linked by their
  original relative paths.
- An output section's alignment is its inputs' largest: the 16 that rounds the RW segment down comes from
  `.data.rel.ro`, not from a 16-aligned first input (corrects the entry below).

**Decided**

- Debug info and symbols come from the original, per object (source-layout decision 4).

**Next**

- The Makefile: per-unit build (piece or source), link as `build/split/link.sh`, compare.
- How a decompiled object takes its piece's debug slices instead of its own.
- GitHub issues per chunk, once the build can check a unit (ask the user before creating them).

## 2026-10-19: The relink is byte-identical

**Done**

- Wrote `tools/split.py`: one assembly piece per original object (its bytes, symbols, and only the relocations the
  linker needs), assembled and relinked with ld.bfd. **The loadable image is identical to the original's**: all 19
  allocated sections, the program headers and both segments, except `e_shoff` in the ELF header (it points past the
  DWARF). Method and every detail it needed in [source-layout.md](source-layout.md#the-relink).
- Improved object ownership (`elfmodel.py`): data addressed PC-relatively by an object's code is its own (3,095
  anchors); vtables go to the object defining the class's own functions, within link order.
- Improved link order (`units.py`): objects without code go where `.dynstr` has their names, within the window their
  data allows.

**Learned**

- **The full link line**, read off `.dynstr` (ld adds a library's name when it loads it): `-lSCAnd
  libandroid_support.a -landroid -lc -lm -llog libgcc.a -lEGL -lGLESv2 -lOpenSLES -lImmEmulatorJ -lOpenAL32
  -lstdc++ -ldl`. No `--sort-common`.
- **`.dynstr` order is the first-mention order** of symbols across objects, so it checks ownership precisely; the
  hash-ordered `.dynsym` is much less sensitive.
- ld.bfd details that mattered: the RW segment start is rounded down to the relro sections' largest alignment (16 in
  the original; **corrected** above: it's `.data.rel.ro`'s own alignment); unwind sections are sorted by their linked text section; a text section without unwind entries gets
  an `EXIDX_CANTUNWIND`; commons are allocated per object in hash order; a common that a shared library also defines
  takes that library's section alignment, and keeps version 0, only if the library came first.
- GAS 2.25 pads a section's end to its alignment, creates `.text`/`.data`/`.bss` up front, and links every
  `.ARM.exidx*` to `.text`.
- **The `libOpenAL32.so` on the original link line wasn't the APK's** (inferred from `DisabledEffects`: 8-aligned,
  version 0). The relink uses a copy with `.bss` alignment lowered and the common linked after the libraries.

**Decided**

- Pieces are generated into `build/split` (they're the game's bytes, so never committed); `config/units.csv` and
  the tools are.

**Next**

- The Makefile: per-unit build (piece or source), link as `build/split/link.sh`, compare.
- Replacing a piece with compiled code, starting with `Core/General.cpp`; strings in merged sections will need care.

## 2026-10-18 (later): The relink's dynamic tables, proven with stubs

**Done**

- Decided with the user: byte-identical means the **loadable image**.
- Wrote `tools/elfmodel.py`: a model of the original for splitting (sections, symbols, object ownership of every
  address, calls through the PLT, GOT references, dynamic relocations).
- Linked one stub object per original object, holding only its symbols, and got the original's `.dynsym` order
  exactly (all 22,025 symbols).

**Learned**

- The original was linked with **ld.bfd** (2.25.51.20141117), not the NDK's default gold, against **android-24**
  stubs, with `--exclude-libs libandroid_support.a`, `-z now -z relro`, SysV hash. `libgcc.a` comes before
  `-lImmEmulatorJ`.
- `.rel.plt`, the GOT and `.rel.dyn` all follow `.dynsym` order, and `.dynsym` follows from each object's symbol
  names in link order. Most of the 7,801 PLT entries are the game's own functions (default visibility).
- Getting the order right needed accurate data ownership: 560 vtables are anchored to the object defining their
  class's functions, and weak data to its first user.

**Next**

- The splitter: real pieces with bytes and relocations, relinked into an identical loadable image.

## 2026-10-18 (later): Build decisions and the unit list

**Done**

- Decided with the user: **the source tree mirrors the original; the build fully splits the original and relinks it,
  always byte-identical (like GBA decomps); a Makefile drives it.** Written up in the new
  [source-layout.md](source-layout.md).
- Wrote `tools/units.py`, which lists the 734 objects linked into `libGTASA.so` in link order, each with its source,
  language, area and code ranges, into `config/units.csv` (committed: it's metadata about the original build).

**Learned**

- The symbol table has a `FILE` symbol per input object (715 game objects, 19 NDK), followed by its locals; the ARM
  mapping symbols among them locate its code.
- **The symbol table's order isn't the link order**: it lists objects with static constructors first. `.text` holds
  every object's `.text.startup` first, then the main code in link order, starting with `crtbegin_so`. Placing the
  67 objects without code by their variables' addresses, every data section is in the same order, which confirms it.
- The OS wrapper (with the NVIDIA helpers), OpenAL Soft and mpg123 are each one unity-build object under
  `Code/Android/`.
- Visual Studio renamed a second `MemoryMgr.cpp` to `MemoryMgr1.obj`; one source is `WidgetButtonVCShoot .cpp`, with
  a space.
- The original link: GNU ld (bfd) from GCC 4.9, SysV hash, no build ID, standard NDK layout; it links the system
  `libstdc++.so` although the code uses libc++ headers.

**Next**

- Prove the relink with the original's pieces before building the Makefile around it.

## 2026-10-18 (later): Templates rebuilt from DWARF

**Done**

- Decided with the user: **the generated headers are a reference for hand-written headers**, not the source.
- `tools/dwarf2h.py` now rebuilds template definitions from their instances instead of emitting explicit
  specializations. All 12 templates are rebuilt; instantiated with each of the 101 argument lists in the DWARF, every
  instance matches its DWARF layout (588 asserts). Method in [headers.md](headers.md#templates).
- With that and a few smaller fixes, **1,167 of 1,179 headers compile on their own** (from 1,252 of 1,284, which
  counted the 101 specialization headers), and every game header but one.

**Learned**

- Comparing instances settles what depends on a parameter, but only between instances whose arguments can't be
  confused: `int`-like arguments, or two parameters with the same argument (`CPool<CBuilding, CBuilding>`), are
  ambiguous.
- `CPool<T, S>`'s storage is `uint8 StorageType[sizeof(S)]`, found because the array size equals `sizeof(S)` in
  all 28 instances.
- clang sometimes spells a template argument through the instance's own member typedef (`CPool<TxdDef,
  TxdDef>`'s argument is `CPool<TxdDef, TxdDef>::ReturnType` in one unit); the instance's name has the plain spelling.
- RenderWare uses C-style `typedef struct X X;` with the struct defined in a platform header (`skin2/mbr/skinmbr.h`
  for `SkinPlatformData`); using the typedef by value needs that header.
- `ClumpLoad.cpp` has its own copy of RenderWare's `rpGeometryList`.

**Next**

- Decide the source layout and build system, then start curated headers and source.

## 2026-10-18 (later): Headers from DWARF

**Done**

- Wrote `tools/dwarf2h.py`, which generates headers from the DWARF: one per original file in `build/dwarf-headers/`,
  mirroring the original tree, with `--check` to compile each and verify `sizeof`/`offsetof` against the DWARF.
  Documented in the new [headers.md](headers.md).
- Result: **1,252 of 1,284 headers compile on their own; 752 of 753 pass their layout checks (14,241 asserts).**
- Compiled the `CMatrix` sample against the generated `matrix.h`: same 20/22 matches as the hand-written class.

**Learned**

- Streaming `llvm-dwarfdump --debug-info` (5 s, 13 M lines) and parsing it in Python takes ~25 s for the whole
  binary, against minutes for pyelftools.
- The DWARF paths are Windows paths with mixed slashes, `..` segments and inconsistent case (`Matrix.h` and
  `matrix.h`); they need normalising and case-merging.
- Three records were built under `#pragma pack`: `CObjectSaveStructure` (pack 2), and RenderWare's
  `TextureListingContainer` and `TextureDatabaseEntry` (pack 1). Inferred from member offsets.
- clang 5 doesn't record the access of nested types, and records the vtable pointer as an artificial member
  (`_vptr$X`) that mustn't be emitted.
- Templates exist only as instances; `CTaskSimple`-style C-with-classes code and RenderWare's C-style
  `typedef struct X X;` both need forward declarations derived from use.

**Decided**

- Generated headers stay generated (`build/`), not committed, until the source-layout decision.
- Template instances become explicit specializations in their own headers (`<template header>.inst/`), with the
  primary templates in `.inst/templates.h`: exact layouts, and no include cycles in most cases.
- Declarations that were in a source file go to `<file>.cpp.h`.
- Nested types are emitted `public`, since the DWARF doesn't say.

**Next**

- Reconstruct template definitions from their instances; that also fixes most of the 32 failing headers.
- Decide the source layout and build system, including whether these headers become the source headers.

## 2026-10-18 (later): Flags checked on C++, RenderWare and the OS wrapper

**Done**

- Checked the flags on four kinds of code, each a sample in `experiments/flags/`:
  - `Matrix.cpp`: `CMatrix` and `CVector` members (constructors, destructor, inline helpers, RW interop, `sinf`/`cosf`
    calls): 20/22.
  - `TaskSimpleNone.cpp`: `CTaskSimpleNone` and its bases (vtables, inline virtuals, class `operator new`/`delete`,
    deleting destructor): 9/9.
  - `RwSmall.cpp`: RenderWare `RwBBox*`, `RwMatrixUpdate`, `RwFrameGetRoot`/`RwFrameDirty`: 6/6.
  - `OSWrapper.cpp`: OS wrapper mutexes, semaphores, `OS_FileWrite`/`OS_FileGetState`: 10/10.
- Added `-fno-math-errno` to `tools/cc.sh` (for all code; zlib and libjpeg are unchanged, 75/75 and 185/189).

**Learned**

- **`-fno-math-errno` is a missing flag.** `CVector::Normalise` has a bare `vsqrt.f32` with no fallback call to
  `sqrtf`, and `CMatrix::SetRotateZ` only schedules its stores between `sinf` and `cosf` without errno.
  `-ffast-math` and `-funsafe-math-optimizations` still don't match.
- **RenderWare uses `-ffinite-math-only`**, like the game: `RwBBoxAddPoint` and `RwBBoxContainsPoint` match only
  with it. So RenderWare was built with the game's flags, not the libraries'.
- The OS wrapper matches with the same flags, but none of its matched functions use floats, so `-ffinite-math-only`
  is unconfirmed there.
- **RenderWare is compiled as C++** (mangled names such as `_Z14RwBBoxAddPointP6RwBBoxPK5RwV3d`).
- **Correction:** this NDK's clang defaults to `gnu++98` (`__cplusplus` is `199711L`), not `gnu++14`. `nullptr`
  doesn't compile without `-std=c++11`. No sample's code changes between `c++98` and `gnu++14`.
- **The game is C++11 or later**, found right after: libc++'s `std::nullptr_t` is `decltype(nullptr)` in every C++
  compile unit, which only happens in C++11 mode. `tools/cc.sh` now passes `-std=gnu++11` (C++11 vs 14 and `gnu`
  vs strict are unconfirmed). The C++ library is libc++.
- C++ codegen matches without extra flags: vtable stores, deleting destructors (an abstract class's `D0` is a `trap`),
  tail calls to class `operator delete`, and NEON `vld1`/`vst1` for 64-byte copies.
- Source-shape notes: `CMatrix::CopyOnlyMatrix` is a `memcpy` of 64 bytes, but the inlined copy in `CMatrix(const
  CMatrix &)` and `operator=` schedules its loads differently (unresolved). `RwBBoxContainsPoint` only matched with
  the box on the left of each comparison. `CTaskSimple`'s virtual is `IsSimpleTask`, not re3's `IsSimple`.

**Decided**

- `-fno-math-errno` joins the baseline flags for all code until a library shows otherwise.
- RenderWare gets the game flags (`tools/cc.sh` without `--lib`).

**Next**

- Confirm `-fno-math-errno` on a library that calls libm (OpenAL Soft or mpg123), and `-ffinite-math-only` on an OS
  wrapper function with float comparisons.
- Check a virtual *call* site (only vtable setup has been checked so far).
- Generate headers from DWARF.

## 2026-10-18 (later): Compile flags recovered

**Done**

- Wrote `tools/funcdiff.py`: compares each function in our objects with the original, ignoring bytes the linker
  fills in (relocations). Caches the original's function table in `build/.cache`.
- Recovered the compile flags by building zlib 1.1.3, libjpeg 6b and two game functions and diffing them. Results
  in [toolchain.md](toolchain.md#compile-flags).
- Recovered libjpeg's configuration (`jconfig.h` / `jmorecfg.h`) with a greedy search over its feature switches.
  Results in [third-party.md](third-party.md#libjpeg-6b-configuration).
- Made the experiments reproducible from the repo: `tools/cc.sh` (original flags), `tools/fetch-thirdparty.sh` and
  `tools/verify-thirdparty.sh` (zlib and libjpeg, with the libjpeg configuration in `thirdparty/jpeg-6b/`), and
  `experiments/flags/General.cpp` (the two matching game functions).
- Wrote `CLAUDE.md` as a handoff for future agents.

**Learned**

- **Flags:** `-O2 -g -mthumb -march=armv7-a -mfpu=neon -mfloat-abi=softfp -fpic -fno-strict-aliasing
  -fstack-protector -funwind-tables -fno-exceptions -fno-rtti`, no `-ffunction-sections`. **Game code additionally
  uses `-ffinite-math-only`** (or `-fno-honor-nans`); the libraries don't.
- **`-g` changes code generation** in this clang: without it some branches become `cbz` where the original has
  `cmp` + `beq`. Debug info is required for matching.
- **zlib 1.1.3 matches completely** (75/75 functions), unmodified.
- **libjpeg 6b matches 185/189** with a customised configuration: 1-byte `boolean`, `INT32` as `int`,
  `MAX_COMPONENTS` 4, `RGB_PIXELSIZE` 4, and most optional features disabled. The rest are source changes (a cut-down
  message table, something in `jchuff.c`).
- **First game code matches:** `CGeneral::LimitAngle` and `CGeneral::LimitRadianAngle` (`Core/General.cpp`),
  written from the logic known from the PC reverse-engineering projects. `LimitRadianAngle` only matched with the
  clamp written as `Min(Max(angle, -25.0f), 25.0f)`, not as `if`/`else`.
- Struct layouts can be checked against DWARF before diffing code: that's how the 1-byte `boolean` was found.

**Decided**

- Use the flags above as the project's baseline, with `-ffinite-math-only` for game code only.

**Next**

- Check the flags on more game code, especially C++-heavy code (classes, virtual calls, templates), and the
  RenderWare and OS wrapper code, which may have been separate projects with different flags.
- Generate headers from DWARF.

## 2026-10-18 (later): Third-party library versions

**Done**

- Confirmed the versions of the remaining third-party libraries and updated [third-party.md](third-party.md).
- Applied the policy for third-party code with no available source: it's counted, under the Platform area.
- Updated the progress baseline in [binaries.md](binaries.md) and [progress-tracking.md](progress-tracking.md).

**Learned**

- **OpenAL Soft is upstream 1.15.1**, from the `1.1 ALSOFT 1.15.1` string. It isn't Apportable's fork, which is
  based on 1.12.854. The game has every 1.15.1 file it uses, plus Apportable's AudioTrack backend (`android.c`,
  `audiotrack.c`) and a custom `alConfigMob.c`.
- **libjpeg is 6b.** The struct layout is pre-v7, and 6b-only functions (`jpeg_write_m_header`) are present. It was
  built with a customised `jmorecfg.h` (no `jpeg_save_markers`, no progressive JPEG), and its `.C` files were compiled
  as C++.
- **libpng 1.6.34 and zlib 1.1.3** are confirmed by their internals as well as their version strings.
- **NVIDIA code is from an old Tegra samples pack** built around NvEvent (`com.nvidia.devtech.NvEventQueueActivity`).
  The math, DDS, image, shader, log and thread helpers match a later pack by function names. NvEvent itself
  (`nv_event`, `nv_syscaps`, `nv_util`) has no public source we could find: NVIDIA rewrote it incompatibly, and the
  copies on GitHub are in SA-MP mods of this game. `nv_file` / `nv_apk_file` have functions no public copy has.
- The binary contains the original object file names (`ARM-Android-NVIDIA/OSWFinalRelease/*.o`), which should help
  reconstruct the build configuration and link order.

**Decided**

- **RenderWare is counted, as its own area.**
- Third-party code with no available source (NvEvent, the modified NVIDIA file helpers, `alConfigMob.c`: 82
  functions, 20,494 bytes) is decompiled and counted in the Platform area.
- Progress baseline: **15,721 functions, 3,987,406 bytes.** Excluded third-party: 1,477 functions, 491,788 bytes.

**Next**

- Recover the compile flags, starting with the libraries whose source and version are now known.

## 2026-10-18 (later): Third-party code and NDK correction

**Done**

- Wrote `tools/cu_coverage.py`, which assigns every function symbol to the DWARF compile unit covering its address.
- Inventoried the third-party code in `libGTASA.so`. Documented in the new [third-party.md](third-party.md).
- Switched the devenv from NDK r16b to **r15c** (`nix/android-ndk-r15c.nix`).
- Corrected the code size figures in [binaries.md](binaries.md) and [progress-tracking.md](progress-tracking.md).

**Learned**

- **The NDK is r15c, not r16b.** The DWARF include paths reference `C:/NVPACK/android-ndk-r15c` thousands of times,
  in both builds. r15c and r16b both report clang `5.0.300080`, so the version string couldn't tell them apart.
- All code except 3 CRT stubs has a compile unit: the third-party libraries were compiled from source with the game,
  not linked in prebuilt.
- Third-party libraries identified: OpenAL Soft (Apportable fork, built as a unity build), libpng 1.6.34 and
  zlib 1.1.3 (inside the RenderWare SDK tree), mpg123 1.13.3 (unity build), IJG libjpeg (probably 6b), and NVIDIA
  Tegra samples code (`nv_*`) compiled into the OS wrapper's unity build. 1,559 functions, 512,282 bytes.
- The earlier function count (29,645 functions, 4,250,150 bytes) was wrong: `nm` missed weak symbols and counted some
  addresses twice. The correct total is 17,201 functions, 4,479,254 bytes.

**Decided**

- **Third-party code we can source is not decompiled and not counted in progress.** It's built from upstream source
  and verified to match once.
- RenderWare (`RWMBR`) and War Drum's OS wrapper can't be sourced, so they're decompiled and counted, each as its own
  area. Whether RenderWare should count as game progress is still open.
- Progress baseline: 15,639 functions, 3,966,912 bytes.

**Next**

- Recover the compile flags by matching small leaf functions. Third-party libraries built from known source are a
  good way to do this: the source is given, so only the flags vary.

## 2026-10-18: Initial investigation and setup

**Done**

- Extracted the native libraries from `gtasa-v2.10.apk` into `lib/`.
- Analysed the binaries: compiler, debug info, symbols, types. Details in [binaries.md](binaries.md).
- Set up a devenv shell (`devenv.nix`, `.envrc`) with LLVM, GNU binutils, Ghidra, jadx, apktool and Python
  (`pyelftools`, `capstone`).
- Packaged Android NDK r16b, exposed as `ndk-clang` / `ndk-clang++`. **Corrected later the same day: the NDK is r15c.**
- Wrote the project `README.md` and this `docs/` folder.
- Measured the baseline size of the armv7 target for progress tracking.

**Learned**

- Both `libGTASA.so` builds ship full DWARF v4 and an unstripped symbol table: function names and signatures,
  class layouts with member offsets, enums, source file paths and line tables.
- The compiler is `Android clang version 5.0.300080`. NDK r16b's `AndroidVersion.txt` reports `5.0.300080`, and an
  object compiled with it has an identical `.comment` string, so NDK r16b was taken as confirmed. **Wrong: it was r15c, see the entry above.**
- 715 compile units: 537 game files under `C:\Projects\GTASANew\Code`, 174 from the mobile RenderWare SDK
  (`RWMBR`), plus the OS wrapper and audio glue.
- The armv7 target has ~29.6k functions totalling ~4.25 MB of code. **Wrong count, corrected in the entry above: 17,201 functions, 4,479,254 bytes.**
- Compile flags are not recorded in the binary (clang 5 doesn't store them by default).
- The NDK's prebuilt binaries need `libncurses.so.5` / `libtinfo.so.5`; patched with `autoPatchelfHook`.

**Decided**

- **Match armv7 first**, not arm64: its 32-bit layouts match the PC executable, which is what phase 2 needs.
- **Track progress on [decompilati.onl](https://decompilati.onl)**, with areas mirroring the original source
  directories. See [progress-tracking.md](progress-tracking.md).
- **Game files stay out of version control** (`*.apk`, `*.obb`, `data/`, `lib/` in `.gitignore`).
- Expose the NDK clang under an `ndk-` prefix so it doesn't shadow the host LLVM 21 tools.

**Next**

- Recover the compile flags by matching small leaf functions.
