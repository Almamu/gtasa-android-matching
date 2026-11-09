# Test mods

Mods that check the toolkit, working and deliberately broken. `toolkit/sdk/build-mods.sh` builds each directory here
like any mod; the host test program (`mods_host run DIR`) and the game's test mode (`GTASA_MODS_TEST=newgame`) load
them, run the frames and check each one's `expect` file.

## A test mod's directory

- `mod.toml` and sources, as for any mod (`toolkit/sdk/build-mods.sh`);
- `expect`: what must happen, copied next to the built mod as `<name>.expect`; `expect2`, `expect3`... for a set
  run several times with the same user area (the test mode's `GTASA_MODS_TEST_RUN`), checked on that run instead;
- optionally `cflags` (extra compiler flags, e.g. a disallowed feature) and `raw/` (files copied as they are, e.g. a
  file that isn't a module; a directory with only `raw/` and `expect` needs no `mod.toml`: the expect file then
  names the raw file by its stem).

Sets, `sets/<set>/`, are groups of mods that only make sense together (two mods with one id, mods that replace the
same hook), each with its own `order.cfg`; every set is run on its own, so no set changes another's load order.

## The `expect` format

One result line, then any number of `log:` lines; blank lines and `#` comments are ignored.

```text
loaded                       the mod is running at the end of the run
refused: <reason prefix>     refused at load, before any of its code ran, for a reason starting with the prefix
disabled: <reason prefix>    disabled while running (or by on_init), for a reason starting with the prefix
log: <text>                  the run logged a line starting "<id>: <text>" (the mod's own) or "mods: <id>: <text>"
                             (the toolkit's about it)
toolkit: <text>              the run logged a line of the toolkit's own starting "mods: <text>" (a conflict)
```

The prefixes are the start of the reasons the toolkit logs, e.g. `refused: imports gta.no_such_function`,
`disabled: on_frame: unreachable`. Each run logs `mods: verdict: <name>: ok` or `mods: verdict: <name>: FAILED: <why>` per
expectation and exits non-zero if any failed.
