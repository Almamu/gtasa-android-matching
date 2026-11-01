# One product's operands swapped in a function built from a local array: the array's element order

Family: 4.6

**Symptom:** a float function matches but for one `vmul` with its operands the other way round (`r * rd.z` against
the original's `rd.z * r`); the line table's columns already give the source order. Reassociate puts the
higher-ranked operand second, and a load ranks by its position in the entry block, so the operands' ranks come from
the order the source first reads the members they are computed from.

**Try:** the order of a local array's initialisers. The DWARF's inlined calls say which element is on which line
(`llvm-dwarfdump --name=MANGLED --show-children` lists each inlined `operator-` with its `DW_AT_call_line`; its
ranges, with `tools/locals.py`, show which subtraction it is). An array filled through a `uint32 *` alias is fully
promoted, so any permutation of its elements (with the indices that read it renamed to match) gives the same code but
other load ranks. `CCollision::TestLineBox_DW` had `d[4] = {max - start, end - min, start - min, max - end}`; the
call lines 2208-2211 gave `{max - start, start - min, max - end, end - min}`, one per line, which ranks `line.m_vecEnd`'s
loads together and fixed the product. The `s`/`e` sign masks' columns then put their terms in index order
(`p[0]`, `p[1]`, ... `p[5]`), which gave the or-chains' order.
