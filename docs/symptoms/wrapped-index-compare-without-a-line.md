# A loop index's wrap-around compare and select have no line

Family: 4.5

**Symptom:** inside a loop, `cmp`/`it`/`mov #0` for a `j == N ? 0 : j` sits at line 0 in the original's line table,
where a ternary in the draft gives it the statement's line.

**Try:** write it as `(i + 1) % N`: indvars rewrites the remainder into that compare and select without a location.
Same code either way, but the line table then agrees. `CTaskComplexFollowPointRoute::CreateFirstSubTask`.
