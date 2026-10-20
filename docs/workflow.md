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
  to the original. Work in progress stays in a draft PR, in `wip/` (same layout as `src/`, not built): copy a file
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

## CI

The original can't be in the repository (it's copyrighted), so CI fetches it with secrets (`APK_URL`, `APK_USER`,
`APK_PASSWORD`). Pull requests may come from anyone once the repository is public, so nothing a pull request brings
runs where those secrets or the original are. CI is split in two:

- **`compile.yml`, the untrusted half.** On every pull request: `make compile` with the pull request's own tree. No
  secrets, no original; it only tells the author early whether `src/` compiles. Compiling needs just `src/`, the NDK
  and the public third-party sources (`tools/fetch-thirdparty.sh`).
- **`verify.yml`, the trusted half.** Started by `compile.yml` finishing (`workflow_run`), it runs the default
  branch's copy of itself, the Makefile and every tool, and takes from the pull request only `src/` and
  `config/nonmatching.csv`, as data (`tools/ci-pr-files.sh`, which refuses symlinks, submodules and unusual file
  names). Its jobs:
  1. `compile`: `make compile` on a runner with no secrets and no original. The compiler only reads the pull
     request's files; the checkout's token is dropped before it runs. The objects go on as an artifact.
  2. `match`: fetches the original, links those objects with its pieces (`make PREBUILT=build/pr report`: graft,
     link, compare; `tools/configure.py` checks `nonmatching.csv`'s rows, which end up in recipes) and writes the
     progress summary.
  3. `status`: posts the result on the pull request's head commit as the **`verify / match`** commit status, with a
     link to the run.
- **`build.yml`** builds and compares `main` itself (pushes and manual runs) and uploads the progress report
  (`docs/progress-tracking.md`).

Because `verify.yml` compiles the objects itself, a pull request can't hand it objects that weren't built from its
`src/`. Changes to `verify.yml` only take effect once merged (`workflow_run` uses the default branch's copy).

**Speed.** CI's Nix shell (`nix/ci-shell.nix`) unpacks only the NDK parts the build uses (577 MB of 3 GB;
`components` in `nix/android-ndk-r15c.nix`), and the workflows set `NIX_BUILD_SHELL=bash` so `nix-shell` doesn't
fetch a nixpkgs channel for its shell. Every job caches the Nix store (`nix-community/cache-nix-action`, keyed on
`nix/*.nix`), so the shell is restored rather than rebuilt; caches saved on `main` are readable from pull requests,
not the other way round. devenv keeps the whole NDK.

**Ownership.** `.github/CODEOWNERS` makes the maintainer the owner of everything but `src/`, `wip/`, `docs/` and
`config/nonmatching.csv`: CI runs `main`'s copy of the rest, so a change to it (the Makefile, `tools/`, the workflows,
`config/units.csv`, `CLAUDE.md`) only takes effect once merged, and the merge is what has to be reviewed.

**Repository settings that go with it** (done by hand on GitHub, branch protection for `main`): `verify / match` as a
required status, and "Require review from Code Owners".
