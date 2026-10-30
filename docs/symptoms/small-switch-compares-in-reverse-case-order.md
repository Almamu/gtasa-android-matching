# A small switch's compares come out in reverse case order

Family: 4.1

**Symptom:** a two- or three-case `switch` (no binary split, no jump table) compares its cases in an order that isn't
the value order, and the literal pool lists the case values in that order too; ours compares them in another order.

**Try:** order the cases by the line table, then reverse them if the compares still differ: clang emitted them in
reverse source order here. `CTaskComplexEnterBoatAsDriver::CreateSubTask` and `CreateNextSubTask` (TaskCar.cpp)
matched with the cases written at lines 812, 831, 830; the case orders of `CTaskComplexStealCar::CreateSubTask`,
`CTaskComplexEnterCarAsPassengerWait::CreateSubTask` and `CTaskComplexCarDrive::CreateNextSubTask` (701 before 700)
were read off the literal pool the same way. This is likely the "unconfirmed exception" of
`two-case-switch-compares-by-value.md`. `tools/permuter.py --cases` mis-groups cases written with `{}` blocks.
