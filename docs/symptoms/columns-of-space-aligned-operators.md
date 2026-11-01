# Columns of space-aligned operators

Family: 4.11

**Symptom:** a run of similar statements whose instructions all carry the same column although the left-hand sides
differ in length (Render's `col.red`, `col.green`, `col.blue` scaled by `gfLaRiotsLightMult`: load, multiply,
conversion and store all at column 12 on lines 2664-2666 (MobileRender 3188-3190), the global's load at 15), so no
plain `x = y * z` spelling fits.

**Try:** the original aligned the operators with spaces: a compound assignment takes the operator's column for all
its instructions, so `\tcol.red   *= gfLaRiotsLightMult;`, `\tcol.green *= ...`, `\tcol.blue  *= ...` put `*=` at
12 and the right operand at 15 on every line. Count the spaces before assuming a different statement; the same
alignment shows in Render's `m_fSpeedFXManualSpeedCurrentFrame = 0.0f;` / `m_bSpeedFXUserFlagCurrentFrame    = true;`
(both `=` at 36, lines 2834-2835). `tools/format.sh` collapses the spaces, so the drafts write `col.red *= ...`; the code
is the same.
