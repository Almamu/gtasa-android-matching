# Literal pool entries of two cases of a big switch in the wrong order

Family: 4.1

**Symptom:** a big function is the same size, and every instruction matches but a few `ldr rX, [pc, #N]` offsets:
in a shared literal pool the entries of two `switch` cases' blocks come in the other order. Constant pool entries
are numbered in instruction-selection order, which is a reverse post-order walk of the CFG, so it follows the
order of the switch's case list, not of the source.

**Try:** add the cases the original no longer handles, as empty `case X: ... break;` labels before the cases
whose order is wrong. Optimisation drops cases that go to the default block with `SwitchInst::removeCase`, which
moves the last case into the hole, so the switch's later cases move earlier. Big gaps in the line table between
two cases' code hint at removed (commented-out) cases there. `CGarage::Update` matched with the unhandled garage
types (collect-cars, 60 seconds, crusher) as empty cases; any two or more such labels before the hideout cases
gave the same result.
