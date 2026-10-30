# Range tests come out as cmp #C-1/bls instead of cmp #C/blo

Family: 4.2

**Symptom:** an `if/else if` chain of range tests matches except that the first test is `cmp r1, #0x7f; bls` where the
original has `cmp r1, #0x80; blo`, and a lookup-table switch at its end tests `cmp #2; ls` instead of `cmp #3; lo`
(same size, same blocks).

**Try:** the branch polarity follows which successor is the next block. `GxtCharToAscii` matched with the chain nested
in `if (pU[I] >= 0x80) { if (pU[I] <= 0x83) ... else switch ... } else aStr[I] = pU[I];` instead of starting with
`if (pU[I] < 0x80)`: the line table's columns show the `<= 0x83` test one tab deeper than the first test.
