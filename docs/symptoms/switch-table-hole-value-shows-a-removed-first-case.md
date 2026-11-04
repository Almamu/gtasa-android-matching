# A lookup table's hole value shows a removed first case

Family: 4.1

**Symptom:** every function matches but `.rodata` differs: a switch turned into a lookup table with a bitmask
guard has holes (case values the switch doesn't list), and the original fills them with one case's value, ours
with another's (`CFileLoader::LoadPickup`: original 371, the last case's; ours 331, the first case's).

**Try:** SimplifyCFG fills a masked table's holes with the result of the switch's *first* case in the IR case list.
When that is the last case's value, the original had a case first that goes to the default (an empty `case V:
break;` or one setting the default's value): it is removed early and `SwitchInst::removeCase` moves the last case
into its slot (the empty-label mechanism of §4.1). `case 0: break;` before `case 4:` fixed `LoadPickup` on arm64
(the value is a guess); armv7, which uses a jump table there, doesn't change. Check `tools/arm64link.py`'s `.rodata`
differences against the original's bytes to find such tables.
