# A member assigned in every branch: the merged store has no line row

Family: 4.3

**Symptom:** an if/else-if chain picks a value and a member store follows; ours computes the value in a local
(branchy: each `||` test its own block) and stores it on its own line; the original's store has no row of its own
(it sits inside the next statement's row) and the `||` of two flag loads became one `orrs` + `lsls #24`.

**Try:** assign the member in each branch (`if (...) obj->member = A; else if (x || y) obj->member = B; else
obj->member = C;`, plus `else obj->member = param;`). SimplifyCFG sinks the stores into one with no debug location
and turns the `||` into a select. `TextureDatabaseRuntime::Load` (`loadedDB->loadedFormat`), whose line table has
no row for a `loadedFormat = forcedFormat` statement.
