# A jump table the original has comes out as a compare chain

Family: 4.1

**Symptom:** the original dispatches a `switch` through a `tbb` jump table; ours compares the cases one by one, though
the case values and targets are the same. Several cases share one body.

**Try:** give each case its own (identical) body instead of stacking the labels. Switch lowering counts case
clusters before identical blocks are tail-merged, and clang only builds a jump table from about five clusters: four
shared-label clusters gave a compare chain. `CTaskComplexShuffleSeats::CreateNextSubTask` (TaskCar.cpp) matched with
five `case X: pNextSubTask = CreateSubTask(...); break;` bodies in each of its two switches; the line table's span
for the first switch (lines 8506-8530) has room for five bodies, not three.
