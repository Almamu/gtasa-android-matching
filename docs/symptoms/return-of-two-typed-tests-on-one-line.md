# Two type-dependent tests as one return expression

Family: 4.1

**Symptom:** a `switch (GetPedType())` with two cases (one `return a != b;`, one setting a flag returned at the
end) tests the cases in the other order (`cmp #0x14; beq` then `cmp #6`) and loads the compared fields in the other
order (`it eq` against `it ne`) than the original (`CEventVehicleToSteal::AffectsPed`).

**Try:** read the line table: when both tests sit on one long line (columns 51 to 143 on one line here), it is one
`return A && x != y || B && y == x;` expression, with each comparison's operands in the order of their columns. The
`||` of two type compares becomes the same two-way test as a switch, ordered by the backend.
