# A chained assignment shows as `=` columns one member name apart

Family: 4.3

**Symptom:** on arm64, a run of zero or constant stores to one object comes out merged differently (`stur xzr,
[x, #4]; str wzr, [x]` against ours `str xzr, [x]; str wzr, [x, #8]`, or a `q` register store whose address is
computed later), and the original's line table has several stores on one line whose columns are spaced exactly by
`member = ` (`Floater.cpp:478` at columns 24, 46, 68: `waterValues[i][j].x = ` is 22 characters).

**Try:** a chained assignment, `a.x = a.y = a.z = 0.0f;`, instead of a constructor call or separate statements.
`cBuoyancy::SimpleCalcBuoyancy` matched with `waterValues[i][j].x = waterValues[i][j].y = waterValues[i][j].z =
0.0f;` (was `= CVector(0.0f, 0.0f, 0.0f)`), `CHeli::CHeli` with `m_LowestFlightHeight = m_DesiredHeight =
m_MinHeightAboveTerrain = 10.0f;` (line 87, column 23 for the first `=`). armv7 compiles all these forms the same.
