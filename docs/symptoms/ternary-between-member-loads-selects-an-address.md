# A ternary between two member loads selects an address

Family: 4.6

**Symptom:** the original loads one of two float members with `ite ne; vldrne; vldreq`, where ours selects the
address (`it ne; addne`) and loads once.

**Try:** an if/else assigning the local instead of a ternary: `if (bRearWheel) fScale = mi->m_wheelScaleRear; else
fScale = mi->m_wheelScale;` (`CAutomobile::UpdateWheelMatrix`, idiff ratio 0.71 to 0.89). The ternary of two lvalues
becomes a select of their addresses.
