**Symptom:** several assignments to bitfields of one byte merge into one read-modify-write; the original combines
the variable bits first (`and r3, r3, rA, lsl #1; bfi r3, rB, #4, #1; orrs r1, r3`), ours ORs each into the byte
separately (and computes one of them earlier).

**Try:** put the assignments of the variable bits next to each other, before the constant ones on other lines:
`bHighPriority = high_priority; bWaitUntilFarFromPlayer = false; bIgnorePopulationLimit = ignore_population_limit;`
(`CCarGenerator::Setup`, where `bIgnorePopulationLimit` had been further down).
