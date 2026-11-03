# Literal pool order: entries for one symbol look right by relocation order but aren't

Family: 4.1

**Symptom:** a big `switch` matches but for its literal pool. Empty `case V: break;` labels (`tools/emptycases.py`)
give the original's relocation order, yet `funcdiff` still differs: one `ldr rN, [pc, #imm]` is 4 bytes off. The
moved entry sits among adjacent entries for the same symbol (here three `AudioEngine` GOT entries in a row), and a
check by (type, symbol) can't tell which slot it took.

**Try:** move the labels further down the case list and check each placement with `funcdiff` on the function, not
only the relocation order. `CAEScriptAudioEntity::ProcessMissionAudioEvent` (8652 bytes) matched with
`case 1037: case 1038: break;` before `case 1159:`: the two labels move cases 1190 and 1150 into their slots, and
1150 shares the `ReportFrontendAudioEvent` block whose entry was misplaced. The relocation order already matched
with the labels from case 56 of the list on, the bytes only from case 63 (63-70, 72 and 73). Note that on a machine
whose `llvm-objdump` prints mapping symbols (`<$d.N>:`, LLVM 14), `emptycases.py`'s relocation reader stops at the
first one and sees no relocations at all.
