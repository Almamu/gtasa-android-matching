# Packed colour ORs come out in reverse order

**Symptom:** a pixel packed from bytes (`(a << 24) | (r << 16) | (g << 8) | b`, or the 4444/1555/565 masks) has the
same instructions as the original but its first two `orr`/`and` terms swapped, and the byte stores of an unpacked pixel
come out in another order; the rest of the function matches.

**Try:** write the first two terms of the OR the other way round: clang emitted them reversed from the source in every
case here (`imrascnv.cpp`: all five `_rwMipmapRasterSetFromImage*` and the 8888/4444/565 `_rwRasterSetFromImage*`).
For unpacked stores, permute the four component assignments (`_rwImageSetFromRaster8888/888` needed alpha first,
1555 blue/red/alpha/green, 565 blue/red/green/alpha); a script trying all 24 orders finds it in a minute. Also try
swapping the two pointer advances at the end of the row loop: they too came out in the opposite order.
