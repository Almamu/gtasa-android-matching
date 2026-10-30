# A struct's padding bytes copied into an array

Family: 4.9

**Symptom:** adding a temporary struct to an array, the original stores each field and then also copies the
struct's tail padding from an otherwise unused stack slot (`ldrb`/`ldrh` from `[r7, #-0x1d..-0x1f]`, `strb`/`strh`
at `+0x11`/`+0x13` of a 20-byte element whose last field is a `bool`). Ours stores the fields only and is shorter;
the blocks around it come out differently too.

**Try:** copy-construct the element instead of assigning it. For a class with constructors (not POD for layout),
clang's trivial copy *assignment* copies only the data size (17 bytes, leaving the tail padding alone in case a
derived class reuses it), while a trivial copy *construction* copies the whole `sizeof` (20 bytes). SROA then
leaves the padding slice as a `[3 x i8]` alloca that is still memcpy'd, hence the stack loads.
`CPedAttractor::SetTaskForPed` (`m_pedTaskPairs.Add(pedTaskPair)`) matched once `SArray::Add`
(`Core/SArray.h`) used `new (dataPtr + numEntries) Type(Item);` instead of `dataPtr[numEntries] = Item;`. The
line table's columns agree: the original's Add line has a row at the statement (column 3, the `new`) and one at
the constructor expression (column 28), as the placement new gives with tab indentation.
