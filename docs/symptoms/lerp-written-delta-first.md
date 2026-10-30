# Two address computations in the other order in a lerp

Family: 4.3

**Symptom:** same size, one `add.w rX, rN, #off` scheduled one instruction later: ours computes `&line.m_vecEnd.y`
before `&line.m_vecStart.y` (both kept in registers for a later block), the original the other way round.

**Try:** the order the lerp is written in. `CCollision::ProcessLineBox` wrote `y = line.m_vecStart.y + fRatio *
(line.m_vecEnd.y - line.m_vecStart.y)`; the original is `(line.m_vecEnd.y - line.m_vecStart.y) * fRatio +
line.m_vecStart.y`. The columns in the line table gave it away: the loads at 28 and 48, `-` at 30, `*` at 51, `+`
at 60 only fit the second form.
