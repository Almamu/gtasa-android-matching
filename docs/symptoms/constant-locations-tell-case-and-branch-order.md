# A local's (or inlined parameter's) single constant DWARF value tells which case or branch came first

Family: 4.11

**Symptom:** a local set in every case of a switch, or an inlined setter called with literals in an if/else, has
`DW_AT_const_value` (or a `DW_OP_constu N, DW_OP_stack_value` location) in the original with a different constant
from ours, or ours has none. The code is the same.

**Try:** SimplifyCFG removes empty blocks (a case that only assigns a constant, which becomes a phi incoming value)
in block order, and a removed block's `dbg.value`s are dropped when its successor has other predecessors; the next
such block can't be removed (its predecessor already reaches the join with another value), so its constant
`dbg.value` survives as the variable's only location. Whichever case comes first in the source loses its value:
`DrawControllerBound`'s `NewLineSize` is const 13 in the original, ours 0 with `case 1` before `default`; `default`
before `case 1` gives 13. For an if/else of `SetX(false)` / `SetX(true)` whose stores SimplifyCFG merges into a
select, the first branch's inlined call stays in the DWARF with its parameter as `DW_OP_constu 0, DW_OP_stack_value,
DW_OP_bit_piece 0x1 0x0` (SROA's `dbg.value` of the zero-extended bool argument, a 1-bit fragment) and the other's
disappears (`LoadAnimFile`'s `SetCompressed` at line 1153). A single expression (`SetX(a != 1 && a != 2)`) leaves no
location for the parameter. Compare with `llvm-dwarfdump --name=MANGLED --show-children` on both objects.
