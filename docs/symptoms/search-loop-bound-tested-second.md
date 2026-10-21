**Symptom:** a loop that looks for a free slot in a static array. The original keeps the loop unrotated, tests the
bound first (`cmp i, #N-1; bgt`) even on the first pass, and compares an incremented copy with `N+1` after the loop
(`adds r2, r1, #1` ... `cmp r2, #N+1`); ours is rotated (element test first, bound test at the bottom) and is longer.

**Try:** test the element before the bound, as the original's source did: `while (a[i].m_bActive && i < N) i++;`
then `if (i == N)` (`CShotInfo::AddShot`, `CBulletInfo::AddBullet`). The array is a file-static, so clang may
reorder the two tests. `for (i = 0; i < N && a[i].m_bActive; i++)`, `break`/`continue` forms, `do`/`while`,
`>= N` and pointer walks all differ.
