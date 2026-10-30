# A switch's case blocks (and their literal pool) in reverse order

Family: 4.1

**Symptom:** a `switch` matches except for the literal pool: the GOT entries of the case bodies come in another
order (in ours the last case's first, in the original the first case's first); if/else chains and swapped labels
change nothing.

**Try:** empty cases that only `break`. ISel creates pool entries walking the blocks in reverse post-order, which
follows the switch's successor order, and three or four extra case labels going to the `break` (enum values the
switch otherwise ignores) changed it (`CRadar::Draw3dMarkers`: `case BLIPTYPE_UNUSED: case BLIPTYPE_COORDS: case
BLIPTYPE_SEARCHLIGHT: case BLIPTYPE_AIRSTRIP: break;` after the contact case; one or two labels weren't enough, and
neither was `default: break;`). Put them where the line table has a gap between two cases (eight lines there).
