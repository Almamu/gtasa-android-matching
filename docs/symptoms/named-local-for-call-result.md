**Symptom:** a test on a call's result (`if (LIB_GamepadState(...) == ...)`) keeps and compares the result differently,
though the logic is the same.

**Try:** the local the DWARF lists for it (`tools/locals.py`): `CHIDJoystick::IsJustPressed` only matched with the
call's result in a named `OSPointerState state` before the test, as its DWARF has it.
