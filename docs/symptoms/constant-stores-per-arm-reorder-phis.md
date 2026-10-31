# Two phis after an if/else chain in the other order

Family: 4.9

**Symptom:** a function of the right size where two values merged after an `if`/`else if`/`else` chain sit in each
other's registers, and declaring one of the locals earlier (against the DWARF's lexical block) fixes it.

**Try:** SROA creates the merge block's phis in the order of the variables' allocas, and a store shared after the
chain changes which ones need a phi. Move constant assignments into each arm instead: `CVehicle::DoTailLightEffect`
matched with `colG = 0; colB = 0;` in each of the three arms (between `colR` and `isLightOn`) rather than once after
the chain, keeping `colR` in its block.
