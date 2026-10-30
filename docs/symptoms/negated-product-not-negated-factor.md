# An inlined global load isn't hoisted above an if/else whose arms negate an argument

Family: 4.6

**Symptom:** both arms of an `if`/`else` call the same inline function (here `StoreShadowToBeRendered`, whose body
loads and increments a global counter), the else arm with negated arguments. The original loads the counter once
before the branch (one GOT literal fewer); ours loads it in each arm, so the function is a few instructions longer and
the hoisted GOT loads come in another order.

**Try:** negate the product, `-(Width * Right.x)`, not a factor, `-Width * Right.x`. A negated factor is one `fneg`
with two uses that stays at the top of the else arm, so SimplifyCFG's hoisting of the arms' identical leading
instructions stops at once; a negated product is sunk next to its use and both arms then start with the same load.
Matched `CShadows::RenderExtraPlayerShadows` (with its locals' names and scopes taken from the DWARF).
