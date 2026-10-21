**Symptom:** a short search loop over a fixed-size array (4 entries) is fully unrolled in ours (48 bytes against 26)
or returns from two places, while the original keeps one loop that tests the bound at the top and returns
`(count + 1) - 1` from a single exit block.

**Try:** test the element before the bound: `while (m_remaps[count] != NULL && count < 4) count++;`
(`CVehicleModelInfo::GetNumRemaps`, and `AddRemap`, which inlines it). The compiled code still tests the bound first;
`count < 4 && m_remaps[count]`, `for`/`break`, post-increment and counter-type variants all unrolled or split the exit.
