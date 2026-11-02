# A case that returns the default's value reorders the case list like an empty label

Family: 4.1

**Symptom:** a helper made of `case ...: return X;` groups is a lookup table out of line (no case rows), and where
it's inlined into another switch only some group orders give that function's literal pool (`GetActionType` inlined
into `DeleteMatchingActionInitiators`: COMMON_CONTROLS had to come first, which no natural order gives).

**Try:** the groups in the order of the switch they feed (its line table has them), after one label that returns
what the default returns (`case NUM_OF_1STPERSON_ACTIONS: return NO_ACTION_TYPE;` before the groups, `default: return
NO_ACTION_TYPE;` at the end). SimplifyCFG drops that case like an empty `case V: break;` (`removeCase` moves the last
case, the last group's, into its slot), so the last group's case comes first in the case list. Its value can't be
told from the binary: any value the switch doesn't otherwise handle gives the same code. `tools/emptycases.py`'s
relocation check helps here too (pass the file from a scratch copy of `src/`). `CControllerConfigManager::
GetActionType` (#678).
