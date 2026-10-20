**Symptom:** the original stores a short string directly (`movs r2, #0x2d; it ne; movne r2, #0x2b; strh r2, [buf]`),
ours calls `strcpy`/`sprintf`.

**Try:** `sprintf(buf, cond ? "+" : "-")` becomes a `strcpy` of the selected string; one `sprintf` of a literal
per `if` folds into the store. The select's sense needed two separate `if`s (`if (b) ...; if (!b) ...`), not
`if`/`else` (`CHud::SetHelpMessageStatUpdate`).
