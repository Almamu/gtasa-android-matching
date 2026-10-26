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

1. **Claim it** with a comment on its issue, so nobody else starts it. If you stop, say so there.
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
6. **Merge it** once `make` reports the library identical (user decision, 2026-10-20: agents merge their own PRs).
   The repository only allows squash merges (since 2026-10-20). A squash leaves PRs stacked on the merged branch with
   commits that are already on `main`: rebase each one onto `main` (`git rebase --onto origin/main <old base>`),
   check `make` again, force-push and retarget it before merging it. Merge a stack bottom-up.

## Done

- A unit goes under `src/` only once it matches: with it, `make` must still report `build/libGTASA.so` identical
  to the original. Work in progress stays in a draft PR, in `wip/` (same layout as `src/`, not linked; its matching
  functions count in the progress report, so it has to compile): copy a file
  to `src/` to test it, and say in its PR which functions are left.
- **A unit with one or two stubborn functions can go in anyway**: list each in `config/nonmatching.csv` (object,
  mangled name, why). The build takes that function's bytes, relocations, mapping symbols and unwind entry from the
  original (`tools/graft.py --from-piece`); the source keeps the best attempt, which must compile to the original's
  size. `make diff` reports these functions as taken from the original, and they don't count as decompiled.
- **Workarounds are marked**: code that matches but probably isn't what the original said (an order found with
  `tools/permuter.py`, an empty `__asm__` barrier, an odd copy) gets a `// FAKEMATCH: <why>` comment, and an issue
  labelled `cleanup` to find the natural form. `make fakematches` lists them. They're fine to merge: the unit counts
  as matching, the issue keeps the debt visible.
- Headers stay partial but right: member layouts and virtual function order as in the original, inline functions in
  the shape that matches.
- The docs that a finding belongs to are updated ([CLAUDE.md](../CLAUDE.md#keeping-the-docs-current)).

## Naming

Matching code can keep magic numbers: an enum value, a flag, an index or a struct member spelled as a literal
compiles the same as its name. Naming them is separate work, tracked like the chunks: every unit chunk gets a
**naming issue** ("Name constants in ...", label `naming`) once one of its units builds from `src/`, created with
`tools/chunks.py --naming --create` (its number goes in `config/chunks.csv`'s `naming_issue` column; run it again
after decompiling the first unit of a chunk).

- Names come from the DWARF first (the generated headers, `llvm-dwarfdump --name=...`): `HIDMapping`,
  `CTouchInterface::WidgetIDs`, `VehicleType`, `eWeaponType` and other enums the code already has types for.
- The DWARF has no names for some (stat indices, menu screen IDs, font styles) and leaves some types empty
  (`sMenuScreen`): those get names we choose from how they're used, marked
  `// name ours, not the original's (unconfirmed)` where they're defined (user decision).
- Enums and defines go in the header that owns the type or the function taking them.
- Names don't change code: `make` stays identical.

## CI

The original can't be in the repository (it's copyrighted), so CI fetches it with secrets (`APK_URL`, `APK_USER`,
`APK_PASSWORD`). Pull requests may come from anyone once the repository is public, so nothing a pull request brings
may run where those secrets or the original are.

- **`pr.yml`** runs on every pull request with the pull request's own copy and no secrets, and does nothing but finish:
  it's the trigger.
- **`verify.yml`** starts when `pr.yml` finishes (`workflow_run`, which always uses the default branch's copy of
  `verify.yml`). Two jobs, each on a checkout of `main` (the Makefile, the tools, `config/units.csv`,
  `.clang-format`) that takes from the pull request only `src/`, `wip/` and `config/nonmatching.csv`, as data
  (`tools/ci-pr-files.sh`, which refuses symlinks, submodules and unusual file names; `tools/configure.py` checks
  `nonmatching.csv`'s rows, which end up in recipes):
  - **match**:
    1. drops the checkout's token and runs `make compile` while the runner has no original and no secrets: the
       compiler only reads the pull request's files. It then deletes the compiler's dependency files (Makefile
       fragments written from those sources) and checks with `make -q compile` that nothing is left to compile;
    2. fetches the original and runs `make report`, which only splits, grafts, links and compares;
    3. posts the result on the pull request's head commit as the **`verify / match`** commit status, with a link
       to the run and the progress summary.
  - **format** runs `tools/format.sh --check` with `main`'s `.clang-format` (passed explicitly, so a
    `.clang-format` the pull request adds under `src/` changes nothing) and posts **`verify / format`**, listing
    the files to format in the run's summary ([Formatting](#formatting)).
- **`build.yml`** builds and compares `main` itself (pushes and manual runs) and uploads the progress report
  (`docs/progress-tracking.md`).

A pull request can change `pr.yml` but not what `verify.yml` does; if it removes the trigger, `verify / match` and
`verify / format` never arrive and it can't merge. Changes to `verify.yml` only take effect once merged.

**Speed.** CI's Nix shell (`nix/ci-shell.nix`) unpacks only the NDK parts the build uses (577 MB of 3 GB;
`components` in `nix/android-ndk-r15c.nix`), and the workflows set `NIX_BUILD_SHELL=bash` so `nix-shell` doesn't
fetch a nixpkgs channel for its shell: about a minute of setup, then `make`. devenv keeps the whole NDK. (Caching
the Nix store with `nix-community/cache-nix-action` was tried and didn't save anything: the NDK was rebuilt anyway.)

**Ownership.** `.github/CODEOWNERS` makes the maintainer the owner of everything but `src/`, `wip/`, `docs/` and
`config/nonmatching.csv`: CI runs `main`'s copy of the rest, so a change to it (the Makefile, `tools/`, the workflows,
`config/units.csv`, `CLAUDE.md`) only takes effect once merged, and the merge is what has to be reviewed.

**Repository settings that go with it** (done by hand on GitHub, branch protection for `main`): `verify / match` and
`verify / format` as required statuses, and "Require review from Code Owners".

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

