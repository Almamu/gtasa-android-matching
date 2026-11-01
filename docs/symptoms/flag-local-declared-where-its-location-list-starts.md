# A flag local whose DWARF location starts mid-function

Family: 4.11

**Symptom:** a `bool` local's location list starts at a block in the middle of the function (const 0 there, const 1
after the flag tests), not at the function's entry; ours, initialised at its declaration, starts at the entry. The
code around it matches or nearly (the original materialises `m_bFlag != 0` as `cmp`/`movne #1` before an `orr`
where ours `orr`s the raw byte).

**Try:** declare it without an initialiser and assign it in the block where its range starts, and write each test as
`if (a && b) flag = true;` (the 0/1 comes from the `&&`'s phi) rather than `flag = b` or `flag |= b`.
`CPedAcquaintanceScanner::IsScanPermitted` (`bool bIsPermitted;`, `= false` inside the mission/`!m_bActivatedEverywhere`
block) became byte-identical apart from its tail call's offset.
