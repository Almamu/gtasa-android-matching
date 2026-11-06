# Workflow

The decompilation is split into chunks, one GitHub issue each, for people and agents alike.

## Chunks

`tools/chunks.py` builds the plan from `config/units.csv` into `config/chunks.csv`, with each chunk's issue number:

- **Header chunks** (`H1`…, label `headers`) come first: the shared classes most units need (maths, RenderWare
  types, the entity hierarchy, core systems, tasks and events, audio). They let unit pull requests add to headers
  instead of all writing the same ones.
- **Unit chunks** (label `decomp`, plus the area): units of one directory, in link order, up to about 20 KB of code
  each, so one fits a pull request. A unit bigger than that is a chunk of its own. Chunks under 2 KB are labelled
  `good first issue`.

Third-party code with upstream source isn't in the plan, and neither are the NDK's objects ([third-party.md](third-party.md)).

```sh
python tools/chunks.py             # rewrite config/chunks.csv from units.csv (keeps recorded issue numbers)
python tools/chunks.py --show 12   # an issue's title and body
python tools/chunks.py --create    # create the missing issues with gh (asks nothing: check the plan first)
```

## Taking a chunk

1. **Claim it** with a comment on its issue, so nobody else starts it. If you stop, say so there ([Claims](#claims)).
2. **Branch** from `main` (`chunk-<issue>-<short-name>`).
3. **Decompile** each unit (step by step in [decompiling.md](decompiling.md); agents can use the `decompile-unit`
   skill) into `src/<its source path>` (`config/units.csv`, e.g. `src/Code/Core/General.cpp`), with
   hand-written headers at the original paths. The generated headers (`tools/dwarf2h.py`, [headers.md](headers.md))
   are the reference, not the source.
4. **Check** with `make`: it builds the library with your units from source and compares it with the original.
   `make diff` lists each decompiled unit's functions that differ, and `tools/funcdiff.py -v` shows them side by side.
5. **Open a pull request** that references the issue (`Closes #N` once the whole chunk is done, `Part of #N`
   otherwise). Draft PRs are welcome for work in progress. **Start the title with the issue number**
   (`#142: Code/Interiors InteriorOffice and InteriorInit_overlay from source`) so the PR list shows which issue each
   change belongs to (user decision, 2026-10-20).
6. **Merge it**: a maintainer merges once `verify / match`, `verify / match arm64` and `verify / format` pass (or, while GitHub Actions
   can't run, once `tools/verify-pr.sh` says so). The maintainer's own agents merge their own PRs (user decision,
   2026-10-20); invited contributors open the PR and leave the merge to a maintainer.
   The repository only allows squash merges (since 2026-10-20). A squash leaves PRs stacked on the merged branch with
   commits that are already on `main`: rebase each one onto `main` (`git rebase --onto origin/main <old base>`),
   check `make` again, force-push and retarget it before merging it. Merge a stack bottom-up.

## Claims

- **A claim** is a comment on the chunk's issue ("Claimed.", with the branch if there is one). It says someone is
  working on the chunk's units and will open a pull request; nobody else starts them meanwhile. Claim one chunk at a
  time per person or agent.
- **It stays valid while there's activity**: a pull request (a draft counts), a push to its branch or a comment on
  the issue. **After 7 days with none of these** (user decision, 2026-10-27), anyone may take the
  chunk: ask on the issue first ("Still working on this? I'll take it on <date> otherwise"), wait 2 days for an
  answer, then claim it. Work already pushed is the new claimer's starting point.
- **Parking (releasing) a claim**: whenever you stop working on a chunk that still has work left (out of turns, a
  snag you're not going to solve now, the end of the session, moving on to another chunk), release it on the issue
  right after its last pull request merges: `tools/release.py N --note "<the snag, or what you'd try next>" --post`.
  It posts a "Released." comment saying where each unit stands (built from `src/`, a draft in `wip/` with its first
  comment and matching count, or not started). A released chunk is free at once: anyone may claim it, with no
  waiting. Don't hold a claim you aren't working on, and don't leave unpushed work behind: a draft that compiles goes
  into `wip/` through a pull request, where it counts toward progress and the next person can pick it up. The stale
  rule above is only the backstop for claims nobody released.
- **Partly done chunks**: a chunk whose pull requests said `Part of #N` stays open, with its remaining units in
  `wip/` (or not started). To continue one, claim the issue again and start from each `wip/` file's first comment,
  which says what's left and what's been tried. Name the units in the pull request's title
  (`#29: RWMBR/SDK/world bameshop to src/`), say `Part of #N` until every unit is in `src/`, and `Closes #N` with the
  last one.
- **Cleanup issues** (label `cleanup`, FAKEMATCH workarounds) are claimed the same way.
- **Nonmatching issues** (label `nonmatching`, titled `Nonmatching: <source>`): one per object with functions in
  `config/nonmatching.csv`, listing them with their notes (user decision, 2026-11-02). Their unit builds from `src/`
  and its chunk is usually closed, so this is what keeps those functions visible. They're claimed, parked
  (`tools/release.py` lists the object's rows left) and listed by `tools/claims.py` like chunks; a pull request that
  makes one match removes its row and says `Part of #N`, or `Closes #N` when it removes the object's last row.
- **arm64 issues** (label `arm64`, titled `Match on arm64: <chunk>`): one per chunk with a unit in
  `config/nonmatching-arm64.csv`, and one per third-party library with one (`Match on arm64: third-party <library>`),
  opened by `tools/chunks.py --arm64 --create` (user decision, 2026-11-04). They're claimed, parked and listed like chunks. A pull request removes the rows of the units that now link
  (`tools/arm64link.py --write`), says `Part of #N`, or `Closes #N` when the issue's last unit links, and has to keep
  both `make` and `make ARCH=arm64` identical.
- **Keeping them current**: the maintainer runs `tools/claims.py` now and then. It lists the claimed chunk issues
  with their claimant and last activity (comments, and pull requests titled `#N: ...`), and flags the stale ones;
  `--stale` shows only those, to ask on. `--available` lists the open chunks and nonmatching issues nobody holds,
  parked ones first (their last comment says where each unit stands): the place to pick work from.
  `tools/nonmatching.py` checks that every object in `config/nonmatching.csv` has an open nonmatching issue and that
  no open one has run out of rows (`--create` opens the missing ones).

New contributors working with agents: start with [contributing-with-agents.md](contributing-with-agents.md).

## Done

- A unit goes under `src/` only once it matches: with it, `make` must still report `build/libGTASA.so` identical
  to the original. Work in progress stays in a draft PR, in `wip/` (same layout as `src/`, not linked; its matching
  functions count in the progress report, so it has to compile): copy a file
  to `src/` to test it, and say in its PR which functions are left.
- **A unit with one or two stubborn functions can go in anyway**: list each in `config/nonmatching.csv` (object,
  mangled name, why). The build takes that function's bytes, relocations, mapping symbols and unwind entry from the
  original (`tools/graft.py --from-piece`); the source keeps the best attempt, which must compile to the original's
  size. `make diff` reports these functions as taken from the original, and they don't count as decompiled. Each
  object with rows has a `nonmatching` issue ([Claims](#claims)): after the pull request that adds an object's first
  row merges, run `tools/nonmatching.py --create` (agents may run it without asking, like opening a `cleanup` issue;
  the maintainer does if you can't create issues).
- **Workarounds are marked**: code that matches but probably isn't what the original said (an order found with
  `tools/permuter.py`, an empty `__asm__` barrier, an odd copy) gets a `// FAKEMATCH: <why>` comment, and an issue
  labelled `cleanup` to find the natural form. `make fakematches` lists them. They're fine to merge: the unit counts
  as matching, the issue keeps the debt visible.
- Headers stay partial but right: member layouts and virtual function order as in the original, inline functions in
  the shape that matches.
- **No other draft loses a match.** A header change made for one unit can cost another `wip/` draft functions that
  matched. `tools/wipcheck.py` compares the drafts' matching functions (`build/wip-matching.csv`) with `main`'s and
  fails on a loss in a draft the change didn't touch; CI runs it ([CI](#ci)), and `tools/verify-pr.sh --ref HEAD`
  runs it locally against a build of `main`. A branch behind `main` can show losses it didn't cause (`main`'s
  headers moved on): rebase and check again.
- The docs that a finding belongs to are updated ([CLAUDE.md](../CLAUDE.md#keeping-the-docs-current)).

## Naming

Matching code can keep magic numbers: an enum value, a flag, an index or a struct member spelled as a literal
compiles the same as its name. Naming them is separate work, tracked like the chunks: every unit chunk gets a
**naming issue** ("Name constants in ...", label `naming`) once one of its units builds from `src/`, created with
`tools/chunks.py --naming --create` (its number goes in `config/chunks.csv`'s `naming_issue` column; run it again
after decompiling the first unit of a chunk).

- Names come from the DWARF first (the generated headers, `llvm-dwarfdump --name=...`): `HIDMapping`,
  `CTouchInterface::WidgetIDs`, `VehicleType`, `eWeaponType` and other enums the code already has types for.
- **Compare the unit's enum list with the original's** first: `tools/cuenums.py lib/armeabi-v7a/libGTASA.so
  build/cc/<obj>` lists the enum types and named constants (`DW_AT_const_value`: file- and class-scope constants,
  function-scope `const` locals such as tweak floats) in the original's compile unit for the unit and in our object's
  DWARF. **Only in the original**: the original's source used that name in an expression or declared entity where
  ours writes a number (the tool prints every enumerator's value, so find the number in the unit), or ours spells
  it differently (`differ` pairs enums by shared enumerators). **Only in ours**: a name the original didn't write in
  this unit; make it a `#define` of the same name (macros leave no DWARF) or go back to the number with a comment.
  `case` labels don't put an enum into the DWARF (the switch folds them), only expressions (`x == B`, arguments,
  assignments) and entities declared with its type do, so an enum the unit lacks rules out expression uses, not
  case labels: name those only with other evidence. Tweak floats and other constants appear only in the units (and
  functions) that use them. After turning a header's defines into the original's enum, rerun it (`--brief`) over every
  object that uses them: none may gain an `only in ours`.
- The DWARF has no names for some (stat indices, menu screen IDs, font styles) and leaves some types empty
  (`sMenuScreen`): those get names we choose from how they're used, marked
  `// name ours, not the original's (unconfirmed)` where they're defined (user decision).
- Enums and defines go in the header that owns the type or the function taking them.
- Names don't change code: `make` stays identical.

## Intent

Matching code can also read like a translation of the assembly: a union member tested where its other member is
meant, raw offsets or casts where the class has members and accessors, an `int` holding a flag. Cleaning that up is
tracked the same way: every unit chunk with a decompiled unit gets an **intent issue** ("Clean up for intent: ...",
label `intent`), created with `tools/chunks.py --intent --create` (its number in `config/chunks.csv`'s
`intent_issue` column; run it again after decompiling the first unit of a chunk). User decision, 2026-11-03: one per
chunk.

- The code must say what it means: e.g. `CCutsceneObject`'s union holds a bone index when `m_pObj` is set and an
  `RwFrame *` when it isn't, so each use names the member its branch means.
- Bytes and DWARF don't change: `make` stays identical and the DWARF's local names and types stay. Where two
  spellings compile the same on armv7, the arm64 build (`lib/arm64-v8a/libGTASA.so`) often tells them apart (an
  `int32` and a pointer have different widths there).
- A shape the line table or DWARF backs stays even if another reads better; FAKEMATCH code belongs to its `cleanup`
  issue, magic numbers to the `naming` issue. Bugs in the original stay, marked `// original bug: ...`.
- Header inlines' own parameter and local names and types: `tools/inlinecmp.py lib/armeabi-v7a/libGTASA.so
  [--header Task/]` lists, over the whole build, the header-declared functions whose names or types differ from the
  original's (their abstract DIEs, which no single unit's `tools/dwcmp.py` compares). A rename there changes the
  DWARF of every unit that inlines the function: check a sample of them with `tools/dwcmp.py -a --types`.

## CI

The original can't be in the repository (it's copyrighted), so CI fetches it with secrets (`APK_URL`, `APK_USER`,
`APK_PASSWORD`). The repository is private and the maintainer invites contributors, but their pull requests are
treated as untrusted all the same: nothing a pull request brings may run where those secrets or the original are.

- **`verify.yml`** runs on `pull_request_target`, which uses the base branch's copy of the workflow. This means a PR
  cannot replace the workflow steps that run on the self-hosted runner. Its jobs use the repository's
  `[self-hosted, Linux, X64]` runner labels. They set up pinned rootless Nix Portable and static Git because the worker
  has neither `sudo`, Nix nor Git; build tools come from the pinned `nix-shell`. Status updates use the GitHub API, and the draft baseline uses
  `actions/download-artifact`, so these workflows don't need the `gh` CLI. Three jobs, each on a checkout of `main`
  (the Makefile, the tools, `config/units.csv`,
  `.clang-format`) that takes from the pull request only `src/`, `wip/`, `config/nonmatching.csv` and
  `config/nonmatching-arm64.csv`, as data
  (`tools/ci-pr-files.sh`, which refuses symlinks, submodules and unusual file names; `tools/configure.py` checks
  the lists' rows, which end up in recipes):
  - **match**, one job per architecture, side by side (a matrix, so one failing doesn't cancel the other):
    1. drops the checkout's token and runs `make compile` (`make compile ARCH=arm64`) while the runner has no
       original and no secrets: the compiler only reads the pull request's files. It then deletes the compiler's
       dependency files (Makefile fragments written from those sources) and checks with `make -q compile` that
       nothing is left to compile;
    2. fetches that architecture's original and runs `make report` (`make compare ARCH=arm64`), which only split,
       graft, link and compare. A unit the change breaks on arm64 fails here, unless the pull request adds its row to
       `config/nonmatching-arm64.csv`, which shows in the diff. Functions lost in a unit that's already listed aren't
       caught (#1681);
    3. on armv7, checks with `tools/wipcheck.py` that no `wip/` draft the pull request didn't touch lost a matching
       function, against `main`'s last successful build (`build.yml` uploads its `build/wip-matching.csv` and `wip/`
       as the `wip_matching` artifact); if no successful build artifact exists, it warns and skips the draft
       comparison;
    4. posts the result on the pull request's head commit as the **`verify / match`** (armv7) or
       **`verify / match arm64`** commit status, with a link to the run and, on armv7, the progress summary.
  - **format** runs `tools/format.sh --check` with `main`'s `.clang-format` (passed explicitly, so a
    `.clang-format` the pull request adds under `src/` changes nothing) and posts **`verify / format`**, listing
    the files to format in the run's summary ([Formatting](#formatting)).
- **`build.yml`** builds and compares `main` itself (pushes and manual runs) on the same self-hosted runner labels and
  uploads the progress report (`docs/progress-tracking.md`) and the drafts' baseline for the check above.

The pull request cannot change the `verify.yml` workflow used for its own run; edits to that workflow take effect
on later runs after they merge into the base branch.

**Locally: `tools/verify-pr.sh`.** The same checks without GitHub Actions (the fallback while it can't run, and a
way to check a branch before opening a pull request): `direnv exec . tools/verify-pr.sh 42` for pull request #42, or
`--ref BRANCH`. It keeps a worktree of `origin/main` at `../gtasa-verify` (`VERIFY_DIR`) and follows `verify.yml`'s
order: the pull request's `src/`, `wip/` and nonmatching lists come in as data (from the local clone, with the
refusals of CI's `tools/ci-pr-files.sh`, which checks a separate checkout against the GitHub API and needs a token), then
`make compile` runs inside a [bubblewrap](https://github.com/containers/bubblewrap) sandbox, and only then do `main`'s
tools link, compare, report and run `tools/wipcheck.py` against a build of `main` (made once per `main` commit,
outside the sandbox: it's `main`'s own code). It prints a verdict per check: compile, match, format, regressions.

What the sandbox guarantees for the compile, the only step where the pull request's files drive a program (the
compiler, and `make` reading the dependency files they produce):
- no network (`--unshare-all`), no other processes (new PID namespace), killed with the script;
- the filesystem is only `/nix/store` and the worktree (`main`'s tree with the pull request's sources, including
  `main`'s committed `thirdparty/`), read-only, plus a fresh, empty build directory, the one writable place. Not
  `$HOME`, `~/.config` (the decompilati.onl key), the original in `lib/`, the split pieces or `build/.cache` (both
  made from the original), nor this checkout (but its `thirdparty/`, read-only, for a `main` from before that was
  committed: below);
- a cleared environment: `PATH` limited to `/nix/store`, `HOME=/tmp` on a private tmpfs;
- afterwards its dependency files are deleted before anything outside reads the build directory, `make -q compile`
  checks nothing is left to compile, and the compiled objects are only read as data by `main`'s tools.

The compiler is the Windows NDK's `clang.exe` under wine (`docs/toolchain.md#the-windows-host`), `main`'s copy
committed in `thirdparty/ndk-r15c-windows` (read-only; a `main` from before it was committed gets the verifying
checkout's `thirdparty/` bound as `build/thirdparty`). Inside the sandbox wine makes its prefix in the fresh build
directory and `wineserver`'s socket lives in the private `/tmp`; through its `Z:` drive it sees only the sandbox's
filesystem. It needs no more than `ndk-clang` did: the bubblewrap flags are unchanged, and objects compiled inside
are byte-identical to ones compiled outside.

Its limits: the kernel is shared (a kernel or bubblewrap exploit would escape it), the sandbox can use as much CPU,
memory and disk (in its build directory) as it likes, and the format check reads the pull request's files with
`clang-format` outside it (it only parses them, as CI does). The `main` baseline build isn't sandboxed. bubblewrap
comes from `devenv.nix`.

**Speed.** CI's Nix shell (`nix/ci-shell.nix`) unpacks only the NDK parts the build uses (577 MB of 3 GB;
`components` in `nix/android-ndk-r15c.nix`), and the workflows set `NIX_BUILD_SHELL=bash` so `nix-shell` doesn't
fetch a nixpkgs channel for its shell: about a minute of setup, then `make`. devenv keeps the whole NDK. (Caching
the Nix store with `nix-community/cache-nix-action` was tried and didn't save anything: the NDK was rebuilt anyway.)

**Ownership.** `.github/CODEOWNERS` makes the maintainer the owner of everything but `src/`, `wip/`, `docs/` and
`config/nonmatching.csv`: CI runs `main`'s copy of the rest, so a change to it (the Makefile, `tools/`, the workflows,
`config/units.csv`, `CLAUDE.md`) only takes effect once merged, and the merge is what has to be reviewed.

**Repository settings that go with it** (done by hand on GitHub, branch protection for `main`): `verify / match`,
`verify / match arm64` and `verify / format` as required statuses, and "Require review from Code Owners".

## Formatting

The decompiled sources (`src/`, `wip/`) follow `.clang-format`: 4-space indents, braces on their own lines, 120
columns, `case` labels at the `switch`'s level, includes in the order written. Run **`tools/format.sh`** before
committing. It formats every C/C++ file under `src/` and `wip/` in place, or only the files given. `--check` lists
the files that aren't formatted.

- clang-format comes from the devenv shell, or `nix-shell nix/format-shell.nix` (what CI uses). Both use the same
  nixpkgs pin, so they agree on the result (clang-format 21).
- Formatting only changes whitespace and splits long macros with line continuations: it doesn't sort includes,
  reflow comments or split string literals. The build doesn't change (the DWARF comes from the original, so moved
  lines don't matter). A table whose layout carries meaning can be kept with `// clang-format off` / `on`.
- CI checks it as `verify / format` ([CI](#ci)).

