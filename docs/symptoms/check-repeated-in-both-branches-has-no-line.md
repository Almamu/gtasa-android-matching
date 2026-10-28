# Instructions with no source line after the two branches of an if

Family: 4.11

**Symptom:** the tail of a function (a test and the return) has no line in the line table (`tools/lines.py` shows it
under the previous line, `tools/anno.py -l` prints no marker), and both branches of an `if`/`else` jump into it.
Writing the statement once after the `if` gives different register use, or puts it in the wrong place.

**Try:** the same statements at the end of each branch: codegen merges identical tails and drops their line. In
`CWaterLevel::TestTriangleToGetWaterLevel` the depth test and `return *pWaterZ + 20.0f >= z;` are repeated after
each branch's `if (pBigWaves) { ... }`; written once after the `if`/`else`, the function was 12 bytes shorter.
