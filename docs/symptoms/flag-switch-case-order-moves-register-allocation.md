# The source order of a switch that only sets flags moves register allocation

Family: 4.1

**Symptom:** a switch whose cases only set local flags (`case 4: bPickUpCars = true; bPickUpObjects1 = true;
break;`) feeds later `if (flag)` blocks; register-blind the function agrees, but the registers (and the size) after
the switch don't, whatever the code after it says. The case lines leave no code, so the DWARF doesn't record the order.

**Try:** sweep the case order (`itertools.permutations` of the case texts, compiled in parallel; an empty `case N:
break;` folds into the default and doesn't count). The case blocks' order in the IR sets the phi operand order and
the block order the later passes start from: in `CRope::Update` the 720 orders of six cases gave seven objects
(5444-5492 bytes with a dead statement that keeps a merge unthreaded, 5464-5488 without), and only orders with case 3
before the other cases that set the same flag gave the original's 5468 bytes (`config/nonmatching.csv`). Related: a
dead computation keeps its loads past EarlyCSE (it visits each load while the dead user still uses it; InstCombine
deletes them after the first JumpThreading), so it counts towards JumpThreading's 6-instruction duplication limit.
