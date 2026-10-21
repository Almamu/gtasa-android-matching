**Symptom:** one path of a function returns whatever register happens to hold a value (the argument, a
previous call's result) instead of a computed one, and the stores of that result are missing on that path.

**Try:** the original leaves the variable uninitialised on that path: `CShopping::GetKey` has an empty
`case CarPaintJobPrices: break;` before returning `key`, and its five inlined copies all match only that way.
