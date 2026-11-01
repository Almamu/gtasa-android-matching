# Loads with the columns of a struct local's later uses

Family: 4.11

**Symptom:** byte loads from memory whose rows are the columns where a local struct's fields are *used* (2623:23 is
`tattooColour.red` in `destColour.red += ((tattooColour.red - destColour.red) * alpha / 255.0f)`, 2623:60 the
`alpha` local), with no rows on the lines that fill the struct, and the struct local without a DWARF location.
A struct copy (`tattooColour = *(RwRGBA *)p;`) gives one `ldr` and `ubfx`s instead (the 7-argument
`CClothesBuilder::BlendTextures` was 488 bytes against 492).

**Try:** fill the struct field by field (`tattooColour.red = pTattooPixels2[0];` ... `tattooColour.alpha =
pTattooPixels2[3];`) on lines of their own and read it where the line table shows: the loads move to their uses
and take those rows, as in the original. `BlendTextures` (7 arguments) matched (`src/Code/Clothes/ClothesBuilder.cpp`).
