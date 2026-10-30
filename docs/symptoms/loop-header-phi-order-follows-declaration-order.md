# Two constants materialised in the other order in a loop's preheader

Family: 4.9

**Symptom:** everything matches but two instructions in front of a loop, the initial values of two locals the loop
updates (`mov.w r11, #6; movs r5, #0` in the original, the other way round in ours, where r5 is a hoisted
argument constant and r11 the first local's initial value).

**Try:** the order the locals are declared in. mem2reg creates the loop header's phis in the order of the
allocas, and the scheduler follows the phis' order. In `script4.cpp`'s case 886 only declaring `Tries` before
`NewPedType` matched, against the DWARF's declaration lines, so it's a FAKEMATCH there. Rule out a loop shape the
line table contradicts first (that case's condition is the `while`'s, with the `Tries < 5` compare on the
`Tries++` line); the loop shape alone changes the code a lot more than the phi order.
