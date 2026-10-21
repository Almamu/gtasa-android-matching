**Symptom:** loop-invariant values (a rectangle's centre, say) are computed before a loop under the line of an
earlier statement, and a local computing them before the loop allocates other registers.

**Try:** this clang drops the line of what it hoists out of a loop, so the hoisted code shows the line before it.
Write the expression inside the loop where it's used: `CHoldEffect::Draw`'s centre (`(left + right) * 0.5f`) is
written at the loop's stores, though the line table puts it on line 80 with the radius.
