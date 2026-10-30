# Default-case test moved after the switch

Family: 4.1

**Symptom:** a switch whose cases each store a constant to one member is a lookup table in the original (`adr r1, ...;
ldr.w r0, [r1, r0, lsl #2]; str r0, [r5, #0x18]`), followed by a test of that member on the default path only; ours
keeps one `movs`/`str`/`b` block per case behind a `tbb`, with the test inside `default:`.

**Try:** move the test out of the `default:` to after the switch. With the test in the default, the join has a
predecessor that doesn't store, so SimplifyCFG can't sink the stores into a phi for the table; after the switch, the
cases' stores sink, the table is built, and jump threading routes the cases (whose stored values fail the test) past
it. `CTaskComplexFallToDeath::CreateFirstSubTask`'s knocked-back animation test.
