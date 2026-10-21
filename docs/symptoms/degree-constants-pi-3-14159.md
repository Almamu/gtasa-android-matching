**Symptom:** a degree/radian conversion matches except for its literal-pool constants: `57.295826` and `0.01745328`
in the original, against `57.29578` and `0.017453292` from `PI` (`3.1415927f`).

**Try:** `180.0f / 3.14159f` and `3.14159f / 180.0f`. The original used a shorter pi there
(`FxManager_c::CalcFrustumInfo`; `CPlaceable::GetReverseHeading` adds `3.14159f` too).
