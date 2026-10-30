# A flag store without its read-modify-write

Family: 4.3

**Symptom:** the original stores a parameter straight into a member (`strb r4, [r8]`) where the inlined setter is
an or (`m_flags |= flag`), and the DWARF lists only the setter there; ours loads, ors and stores.

**Try:** a clear before the setter (`ClearFlags(); SetFlag(flags);`): the clear's store is dead once the or folds,
so it leaves no instructions and no inlined entry. In `CStreaming::RequestModel` this also needed the tail as a
`default:` the last case falls into (the original's last compare sends unknown statuses there):
`... ms_numPriorityRequests++; default: ClearFlags(); SetFlag(flags); SetStatus(STREAMING_INCHANNEL); break;`.
