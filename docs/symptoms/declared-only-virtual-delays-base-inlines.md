# A base class's inline virtuals emitted late: a declared-only virtual made it a key function

Family: 4.10

**Symptom:** every function matches, but `make` differs in `.text` because some COMDAT functions come out in
another order: a base class's in-class virtual (`SelectScreen::MenuSelection::Render`) is emitted after a
derived class's vtable members (after `ActionSelection::~ActionSelection`) where the original has it right after
the base's last inline virtual, before the functions the derived classes call.

**Try:** check the base class for a virtual that is only declared. A non-inline, non-pure virtual is the class's key
function, so the vtable (and the deferred emission of its inline virtuals) is left to another unit; the original
had a body for it in the class (defsites lists it as "undefined": a line in the `.cpp`, no code, because every
subclass overrides it). Defining it in the class (`virtual void HandleInput(SelectScreen *, float) {}`) makes clang
emit the vtable wherever the class is constructed, and its virtuals then come out in vtable order
(`MobileMenu.cpp`). The vtable itself is dropped later as unused, so the piece doesn't show it.
