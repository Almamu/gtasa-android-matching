# A negated && chain gives an extra branch where its De Morgan form doesn't

Family: 4.2

**Symptom:** an if-converted pair of float tests (`vcmpe; ittt le; vcmpele; vmrsle; bgt`) gets an extra `bgt.w` in
front of the `it` block in ours: the same value is tested twice (`x <= 0` inside the negated chain, `x > 0` in the
following `if (b || x > 0.0f)`).

**Try:** the De Morgan form, `(A != 460 || !flag || y > 0.2f || x > 0.0f)` instead of
`!(A == 460 && flag && y <= 0.2f && x <= 0.0f)`. The columns fit it (the `||` operators at the model and flag tests).
The Skimmer's in-air test in `CVehicle::FlyingControl`.
