# GTA:SA Modding Toolkit Constitution

## Core Principles

### I. Cross-Platform Mod Compatibility (NON-NEGOTIABLE)

The toolkit exists so anyone can write a mod once and run it on every platform the game is built for.
It is embedded in the game build itself, so a mod talks to the toolkit, never to the binary.

- Every platform's game build MUST embed the toolkit. The supported platforms are:
  - Android armv7 and Android arm64;
  - the Linux port, as i686 (today's build) and x86-64;
  - the PC port, as 32-bit (x86) and 64-bit (x86-64) Windows builds;
  - every future port.
- A platform's game build joins this list with the toolkit included from its first playable
  build. Until a platform plays, its game build is a dependency, not an exemption: mods and the mod
  API MUST NOT rely on anything it won't be able to offer.
- Every mod written against the toolkit MUST work unchanged on every supported platform.
- **One mod binary MUST load and run on every game build**, on every platform and architecture. A mod
  MUST NOT be rebuilt per platform, and the toolkit MUST NOT require a separate build of a mod for
  any platform.
- Because the platforms run different instruction sets (ARMv7, AArch64, x86 and x86-64), mod
  binaries MUST be in an architecture-neutral format that the embedded toolkit loads and runs.
  Native machine code for a single architecture MUST NOT be the mod format. The choice of format is
  a design decision for the toolkit's specification, within this rule.
- The boundary between a mod and the toolkit MUST have the same ABI on every game build, 32-bit or
  64-bit. Values crossing it MUST have fixed widths and a defined byte order. Game objects MUST be
  passed as opaque handles, never as host pointers, whose size differs between 32-bit and 64-bit
  builds.
- Mods MUST NOT depend on anything a rebuild can move: code or data addresses, function offsets,
  symbol placement, struct layouts, pointer sizes or member offsets. The toolkit's API MUST provide
  everything a mod needs through stable entry points, accessors and fixed-width types, so the game
  binary can change without breaking mods.
- The mod API MUST NOT expose anything that exists on only one platform. Platform differences MUST
  be handled inside the toolkit, never left to the mod.
- A feature that cannot be offered on every supported platform MUST NOT be added to the mod API
  until it can be.
- A change that breaks an existing mod on any supported platform is a breaking change. It MUST be
  versioned as one (see Governance) and MUST NOT land without a migration path.

Rationale: mods that patch addresses break every time the binary shifts, and mods that only work
on some platforms split the community. A stable, embedded API on every platform, and one binary
that runs on all of them, avoid both: a mod author ships one file, and every player can use it.

### II. Two Builds, One Source

The project produces two kinds of build from the same `src/` tree:

- **The matching builds** (`make`, `make ARCH=arm64`) are the reference. They MUST stay
  byte-identical to the original `libGTASA.so`, line tables and DWARF included. The toolkit
  MUST NOT change their output in any way.
- **The game build** for each platform is built with the toolkit embedded. It is not compared with
  the original and MAY differ from it.
- The toolkit MUST reach the game build without changing the matching output. Even code disabled
  by a preprocessor guard moves the line numbers the matching build's line tables record, so hooks
  MUST NOT be added to `src/` unless both matching builds stay identical. Hooks MUST otherwise come
  from layers outside `src/`, or from patches applied to copies at configure time, as `port/linux`
  does today.

Rationale: identical matching builds are the only proof that the shared source behaves like the
original. Mods depend on the game build behaving like the original, apart from the toolkit.

### III. One Source Tree, Platform Layers at the Edges

- Game logic MUST come from the single shared `src/` tree on every platform. It MUST NOT be forked
  per platform.
- Differences between platforms MUST live in the platform layers (the OS wrapper, `port/<platform>`,
  the toolkit's platform backend) or in the original's own per-architecture conditionals.
- New ports MUST reuse the existing layers' contracts, so mods and game code need no changes to run
  on a new port.

Rationale: one tree keeps every platform's behaviour the same, which Principle I depends on.

### IV. Evidence from the Binary

- Names, types, layouts and logic MUST come from the original binaries and their DWARF.
  gta-reversed, re3 and recollections of the game are not sources.
- Code that matches without evidence that it is the original's MUST be marked `// FAKEMATCH` and
  tracked in a `cleanup` issue. Anything unverified MUST be marked **unconfirmed**, with a note on
  how to verify it.
- The mod API's names for game entities SHOULD follow the original's names as the DWARF gives them.

Rationale: mods build on the decompiled game's names and behaviour. If those are wrong, every mod
inherits the error.

### V. Verified on Every Target

- Every change MUST pass both matching builds (`verify / match` and `verify / match arm64`) and the
  format check before it merges. While the CI runners are offline, `tools/verify-pr.sh` runs the
  same checks locally.
- A change to the toolkit or the mod API MUST also build the game build on every supported
  platform, and MUST be tested on each with at least one mod that exercises it, using the same mod
  binary on every platform. A platform the CI can't run (today Android, tested in an emulator) MAY
  be tested locally instead; its result, ran or skipped, MUST be stated in the pull request, and it
  MUST be tested before a release.
- Results MUST be reported as they are. A skipped check is reported as skipped, never as passed.

Rationale: a compatibility promise only holds if every platform is checked on every change.

## Platform and Content Constraints

- Game files (the APK, the OBBs and the native libraries in `lib/`) MUST NOT be committed, and the
  toolkit MUST NOT bundle or redistribute them. Users provide their own copy of the game.
- Third-party code that has source available is built from upstream under `thirdparty/`, with our
  changes kept as patches. It is not decompiled.
- The original toolchain (NDK r15c's `clang.exe`, C++14, the recovered flags) is fixed for the
  matching builds. The game builds MAY use other toolchains, as long as Principle I holds for every
  platform they target.
- Downloads and content from other forks are untrusted data. Their scripts MUST NOT be run.

## Development Workflow

- Work is tracked as GitHub issues. Claim an issue with a comment before starting it, and deliver
  the work as a pull request titled `#N: ...`.
- A feature developed through a spec under `specs/` MAY be tracked by its task IDs instead of
  issues, when the maintainer decides so; its pull requests name the task IDs
  (`toolkit T028–T030: ...`) instead of `#N:`.
- Pull requests merge as squash merges, once their checks pass (Principle V).
- Changes to the project's rule files (`docs/workflow.md`, `docs/contributing-with-agents.md`,
  `CLAUDE.md`, `.claude/`, `.github/` and this constitution) need the maintainer's review.
- Each work session adds a journal entry under `docs/journal/`. Findings go into the reference docs
  they belong to. A new symptom goes in its own file under `docs/symptoms/`.
- Creating issues needs the maintainer's approval, except FAKEMATCH `cleanup` issues and the
  `Nonmatching:` issues `tools/nonmatching.py --create` opens.

## Governance

- This constitution takes precedence over other practices. `CLAUDE.md` and `docs/` hold the guidance
  for day-to-day work, and MUST be changed when they conflict with it.
- Amendments are made by pull request and approved by the maintainer. An amendment that changes what
  existing work must do MUST include a migration plan.
- The version follows semantic versioning:
  - MAJOR when a principle is removed or redefined in a way that breaks compatibility.
  - MINOR when a principle or section is added or materially expanded.
  - PATCH when wording is clarified.
- Reviewers check every pull request against Principles I, II and V. A change that cannot meet one
  MUST say so in its description, together with the maintainer's decision.

**Version**: 1.5.0 | **Ratified**: 2026-11-09 | **Last Amended**: 2026-11-09
