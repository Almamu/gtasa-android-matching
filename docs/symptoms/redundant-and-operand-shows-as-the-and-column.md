# A guard's redundant second operand shows only as the `&&` column

Family: 4.2

**Symptom:** a chain of single-test guards (`if (X2 > CameraRangeMaxX) Split...; else if ...`) is laid out and
tail-merged differently from the original, and the line table puts each remaining compare at a column several
characters past where the single comparison would end.

**Try:** the column is the `&&` of a two-operand condition whose second operand is already known (an earlier early
return excluded it), so it folds away and leaves only the first compare at the operator's column: `if (X2 >
CameraRangeMaxX && X1 < CameraRangeMaxX) { Split...; return; }`, each guard its own `if` with a `return`, the last
call at depth 1 (`CWaterLevel::RenderWaterTriangle`, columns 27 and 29 on lines 3984-4005). Count the columns
against the operand names to find the operator.
