# A case that empties only after SROA moves another case to the front

Family: 4.1

**Symptom:** With the switch's case bodies in the line table's order, every placement of empty `case V: break;`
labels (`tools/emptycases.py`) misses: the case list the original needs starts with a case that isn't last in the
source (`CPhoneInfo::Update`: 8 first, but 9's body follows 8's). One SimplifyCFG pass removes empty labels front to
back, each moving the *current last* case into its slot, so a case followed by another real case can never reach
slot 0 that way. Rewriting the case list in unoptimised IR (`-Xclang -disable-llvm-passes -S -emit-llvm`, permute the
`switch`'s cases, compile the `.ll`) shows which lists match.

**Try:** Two rounds of removal. A first case whose body is a store to a dead local (`case SCRIPT_DISABLED:
bIsRinging = false; break;`) survives the first SimplifyCFG (it runs before SROA, so the block still holds a store)
and is removed by a later one, after an empty label further down (`case VACANT: break;`, between 4-6 and 8) has
already moved the last case (9) up: [X, 4, 5, 6, E, 8, 9] gives [X, 4, 5, 6, 9, 8], then [8, 4, 5, 6, 9]. The values
and the dead body can't be read from the binary (any such pair matches); the DWARF's locals with no location are a
hint that the original had dead code of this kind (#233, still a FAKEMATCH).
