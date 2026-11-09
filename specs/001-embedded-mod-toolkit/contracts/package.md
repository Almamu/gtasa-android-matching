# Contract: mod packages, folders and settings files

## Package

- `<anything>.gtamod`: a zip with stored (uncompressed) entries: `mod.wasm` at the root, data under `data/`.
  Entry names follow the path rules below. No other root entries.
- `<anything>.wasm`: a mod without data files.

## Mods folder (per game installation, in the game's user area)

```text
mods/
├── *.gtamod, *.wasm      installed mods
├── order.cfg             optional: one mod id per line, load order and conflict winners
├── permissions.cfg       one line per grant: "<mod id> network"
└── <mod id>/             each mod's data area (data:), created on first write
```

Load order: `order.cfg` first, then the remaining mods by file name, bytewise ascending.

## Path rules (all areas)

ASCII letters, digits, `_ - . /`; `/` separators; relative; no empty, `.` or `..` components; no component ending
in `.`; at most 128 bytes. Compared case-insensitively, stored lowercase. Anything else is refused (`-2`).
