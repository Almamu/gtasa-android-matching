# 2026-11-04: `verify / match` links armv7 and arm64 at once

**Done:** the two link and compare steps are one step now, running `make report` and `make ARCH=arm64` together, with
arm64's log printed after armv7's. Either one failing fails the job.

**Why only linking:** in a real run, compile took 137 s for both architectures, armv7's link 143 s and arm64's 61 s.
Compile already uses every core, so running the two at once wouldn't save much, and it would add load on the runners,
which have been dropping jobs. Linking should save about a minute of 6.

**Checked:** both at once in `nix-shell nix/ci-shell.nix`, from no `build/.cache` and no split pieces, as on a new
runner: both identical, in 82 s on a 24-core machine. **Unconfirmed:** the step itself, until it runs on `main`.
