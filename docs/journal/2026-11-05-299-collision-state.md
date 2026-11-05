# Collision audio capacity and state names

Part of #299, clean main2b3864d6. Named collision audio's195-entry history,195 invalid-surface sentinel and300 sound slots in its owning class (ours/unconfirmed, explicitly marked). Array declarations and initializer bounds use these capacities. Used existing COLLISION_SOUND_INACTIVE for zero status. No type/layout/value changes. Separate clean-main branch from bank-name PR #2174; its lines are untouched.

Important: original NUM_SURFACE_TYPES is179, confirmed by DWARF, so it cannot name collision audio's195 values. A scratch candidate using it failed and was discarded before commit. The retained collision-specific identifiers preserve195 exactly.

Windows NDK r15c: initialization19/19 functions match (3574 ARMv7 bytes,3940 ARM64 bytes); allocated sections identical before/after (4/6). Including the collision implementation, combined38/38 functions match both ABIs (10204/11676 bytes). Formatting21/whitespace checks pass. Full-library/header CI pending.
