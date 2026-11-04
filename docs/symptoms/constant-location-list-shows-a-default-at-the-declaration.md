# Two float constants in a table: a default at the declaration, and the multiply folded in

Family: 4.11

**Symptom:** ours has `if`/`else` setting a value in both arms and already picks the same constants, but the original
loads them in another order, or the two `fcsel`s swap. The local's location list starts with a constant at the top of
the function, before the first test (`=1f`, then `=1.8f`), and that constant isn't one of the values the code uses.

**Try:** the local is initialised at its declaration, only one path overwrites it, and the use multiplies it:
`fRolloffFactor = 1.0f` and `0.66f * fRolloffFactor` at the call, which folds into the 0.66/1.188 pair
(`CAEWeaponAudioEntity::PlayMiniGunStopSound`, `PlayGunSounds`). A location list that keeps a value no instruction
holds is a better guide than the instructions. When the two selects then come out the wrong way round, run
`tools/m2rorder.py`: there the declaration order (`fRolloffFactor` before `fFrequencyScalingFactor`) sets mem2reg's phi
order, and with it the selects', on both builds.
