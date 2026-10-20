# Journal

A dated log of work done, findings and decisions: one file per entry, so pull requests never edit the same file.
Each entry: what was done, what was learned, what was decided and why, and what's next.

- **Newest last**: `ls docs/journal | tail`. The entries from before the split are numbered `0001-` to `0085-` in
  the order they were written (some of their dates are out of order); new entries are named
  `YYYY-MM-DD-HHMM-<slug>.md` (UTC, the time you write it), so they sort after those and by time.
- Start with `# YYYY-MM-DD: <title>`, then **Done**, **Learned**, **Decided**, **Next** as needed.
- The journal is history: when a finding turns out wrong, fix the reference docs and add a note to the old entry
  rather than deleting it.
