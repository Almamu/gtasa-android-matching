# The block after an `a == X || a == Y` test duplicated for its false edge

Family: 4.1

**Symptom:** after an `if (a == X || a == Y) ...` the next statement that tests `a` again (`if (a == Y) ...`) is
computed twice in ours, once on each path out of the first test, and the first test's two compares come out in the
other order; the original computes the next statement once after the join and compares in source order.

**Try:** this is the second jump threading (after GVN): SimplifyCFG turned the `||` into a `switch`, and LVI knows
the switch's default edge excludes `X` and `Y`, so the later `a == Y` folds on that edge and the block is threaded
(LVI learns nothing from the false edge of an `or` branch). Swap the `||` operands: `CWeather::Update`'s
`Foggyness += InterpolationValue` test matched with `NewWeatherType == WEATHER_FOGGY_SF || ... == WEATHER_SANDSTORM_DESERT`
(the original still compares 19 first, as the other order would suggest). `-mllvm -print-after-all` shows the
`.thread` block appear after `Jump Threading`; `-jump-threading-threshold` doesn't stop it.
