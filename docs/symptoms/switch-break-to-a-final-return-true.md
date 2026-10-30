# A switch of tail calls whose `return true` has its own block

Family: 4.1

**Symptom:** a function returns a different `IsXPointerValid` tail call per case (`b.w`), `true` for one case and
`false` for a NULL pointer and the default. The original gives `true` and `false` each their own `movs r0, #c; bx lr`
block; ours, with `case 6: return true;` and a final `return false;` (or `default: return false;` in the switch, or
`if (pEntity) { switch ... } return false;`), preloads `movs r1, #1` before the `tbb` and returns through one shared
block.

**Try:** make the `true` case `break` out of the switch to a final `return true;`, with `default: return false;`:
`case ENTITY_TYPE_NOTINPOOLS: break; default: return false; } return true;` (`IsEntityPointerValid`, `Entity.cpp`). A
`bool` result variable also matched, but the DWARF has no local, so it would be a FAKEMATCH.
