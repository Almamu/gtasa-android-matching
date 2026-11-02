# A `memset` the compiler made from a loop: write the loop

Family: 4.5

**Symptom:** a function that fills a local array (`__aeabi_memset8` with `0xff`) at the start of an `if` arm matches
only with an invented shape elsewhere (here a second `if (flag == false)` instead of `else`, because with `else` the
other arm's loop preheader lands right after the test and `cmp #1; bne` becomes `cbz`). The `memset` call's row has
the column of an `=` (`5107:22` with three tabs: `aNormalMembers[C] = `), not of `memset(`, and the line before it
is free (the `for`).

**Try:** the loop the line table shows, `for (C = 0; C < 23; C++) { aNormalMembers[C] = -1; }`: LoopIdiom turns it
into the same `memset`, but only after the first LoopSimplify, so the arm still starts with a loop and the `else`
keeps the original's layout. Check what else the lines leave room for: here `TotalFreq = 0` had no line in either arm
and went to its declaration. `CLoadedCarGroup::PickRandomCar` (#690).
