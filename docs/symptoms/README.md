# New symptoms

Findings for the symptom table in [decompiling.md §4](../decompiling.md#4-when-a-function-wont-match) that haven't
been folded into it yet: one file per finding, so pull requests don't all append to the same table.

- Name the file after the symptom (`swapped-float-operands.md`) and write the row as two short paragraphs:
  **Symptom:** what the difference looks like; **Try:** what fixed it, with the function where it did.
- Check the table and this folder first: if a finding is already there, extend it instead.
- A maintainer folds these into the table from time to time, in its order of likelihood, and removes the files.

Search both: `grep -ri <word> docs/decompiling.md docs/symptoms`.
