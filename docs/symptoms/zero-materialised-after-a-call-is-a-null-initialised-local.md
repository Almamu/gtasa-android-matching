# A pointer set to 0 after a call: a NULL-initialised local the branch never assigns

Family: 4.9

**Symptom:** on one path the original loads a member pointer, tests it for NULL and, in the branch where it was
NULL, calls something (here `new CColModel` and `SetColModel`) and then sets the pointer's register to `#0`
(`mov.w r11, #0`) before the code both paths share uses it. Ours keeps the loaded register (it is 0 there anyway),
4 bytes shorter, with other registers around it. The DWARF lists the test's inline (`HasColModel`) but not the
getter whose result the local holds (`GetColModel`), and the inner block declares a second local of the same name.

**Try:** the local is initialised to NULL and only the *other* branch assigns it (`T *p = NULL; if (!Has()) { T *p =
new T; Set(p); } else p = &Get();`): the shadowing inner declaration leaves the outer one NULL, so the join is a phi of
null and the load, which is the constant the original materialises; the getter's load folds into the test's (only
the test's inline keeps instructions, as the DWARF says). Found in `CFileLoader::LoadCollisionFile`
(FileLoader_overlay.cpp), which then matched; the original passes `*NULL` to the loaders for a model that had no
collision model, a bug the PC port should keep in mind.
