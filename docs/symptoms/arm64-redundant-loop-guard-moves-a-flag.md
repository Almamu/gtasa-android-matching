# An explicit test that a loop's own guard already makes

Family: 4.5

**Symptom:** `if (Count++ < N && N >= 3) { for (i = 0; i < MIN(20, N - 2); i++) ... }`: on arm64 ours sets the
loop's result flag (`mov w11, #1`) before the `if`'s compares and again after the loop, the original shares one block
(`orr w11, wzr, #1`) for the `if`'s exit and the loop's normal exit. The original's `cmp w9, #3` sits on the `for`
line, not on the `if`'s. armv7 matches either way.

**Try:** drop the explicit test: for `i = 0` the loop's guard `0 < MIN(20, N - 2)` is `N >= 3`, which is the compare
the original has. `CAERadioTrackManager::ChooseMusicTrackIndex`.
