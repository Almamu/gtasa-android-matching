# Data Model: Embedded Mod Toolkit

Phase 1 of [plan.md](plan.md). Entities from the spec's Key Entities, with fields, rules and states.

## Mod package

| Field | Type | Rule |
|---|---|---|
| file | `.gtamod` (stored zip) or `.wasm` | [contracts/package.md](contracts/package.md) |
| module | `mod.wasm` | valid WebAssembly, allowed features only (research R11) |
| data files | `data/**` | paths follow the path rules (R8) |

## Manifest (custom section `gta.manifest`)

| Field | Type | Rule |
|---|---|---|
| id | string, 1–32 chars `[a-z0-9_-]` | unique among loaded mods (FR: duplicate → second refused) |
| name | string ≤ 64 UTF-8 bytes | shown to the player |
| version | string ≤ 16 | informational |
| api_version | u32 | ≤ the game's interface version, else refused |
| permissions | set of `network` | network needs the player's grant |
| replaces | list of (hook id, policy) | hook must be listed as replaceable; policy `optional` or `required` (FR-035) |
| observes | list of hook ids | any listed hook |

Encoding: [contracts/manifest.md](contracts/manifest.md).

## Mod instance (runtime)

| Field | Meaning |
|---|---|
| load order | position by file name, sorted bytewise (same on every platform), or the player's order from `mods/order.cfg` |
| state | see below |
| granted permissions | from `mods/permissions.cfg` |
| won hooks | replaceable hooks this mod holds |
| budgets | instruction limits per callback (R6), open files, connections, data quota |
| log rate | messages per second allowed |

### States

```text
found ──validate──▶ refused (invalid file, features, api_version, missing import, duplicate id,
  │                          lost a required replacement)
  ▼
loaded ──on_init ok──▶ running ──trap / hard budget / OOB──▶ disabled (rest of session)
  │                       ▲
  └──on_init fails──▶ disabled
```

Refusal happens before any mod code runs (FR-008, FR-034). Every transition to `refused` or `disabled` is logged
with the mod id and the reason.

## Hook point

| Field | Type | Rule |
|---|---|---|
| id | string, e.g. `game.process` | stable; part of the interface version that added it |
| symbol | mangled game function | from `src/` names (Principle IV) |
| kind | `observe`, `replaceable`, `event` (calls a mod's event export) or `internal` (toolkit only) | contracts/hooks.md |
| mechanism | `wrap` or `patch` | per platform; R4 |
| platforms | set | MUST be every supported playable platform before it ships (FR-017) |

Call order: observers' `before` (load order) → the winner's replacement, or the original → observers' `after`
(load order).

## Conflict

Two or more mods' manifests replace the same hook. Resolved at load: the winner is the first in load order unless
`mods/order.cfg` names another; each loser with policy `optional` loads without that replacement, with `required`
is refused. Reported to the player with every mod involved and the hook id (FR-034, FR-035).

## Handle

32-bit value: the game's script pool reference (slot × 256 + reference byte). Validated on every call; type-specific
(a ped handle passed where a vehicle is expected is refused; a derived class's handle works with its base classes'
members). Gives access to its class's exposed members (`toolkit/api/classes.csv`, research R17). `-1` means none.

## File areas

| Area | Access | Backing |
|---|---|---|
| `pkg:` | read | the mod's own package |
| `game:` | read | the game's data through its file layer |
| `data:` | read/write, quota | `mods/<id>/` in the user area |

## Connection

| Field | Meaning |
|---|---|
| handle | toolkit-issued 32-bit id, per mod |
| kind | TCP stream, TCP listener, UDP socket |
| state | resolving → connecting → open → closed (or failed, with reason) |

Closed automatically when the mod is disabled or the game exits (FR-032).
