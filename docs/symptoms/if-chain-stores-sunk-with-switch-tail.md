**Symptom:** an `if`/`else if` chain that stores a different value to the same place in each branch is one store at
the end in the original (each branch computes the value into one register), with its last few equality cases as a
bit-packed lookup (`sub; cmp #3; lsr ip, idx*8`); ours stores in every branch and is far longer.

**Try:** write the trailing equality cases as a `switch` with a `default` inside the last `else`: the range tests
stay an `if` chain, and the switch lets SimplifyCFG sink the stores into one and build the lookup
(`GxtCharToAscii`'s 0xcd–0xcf cases).
