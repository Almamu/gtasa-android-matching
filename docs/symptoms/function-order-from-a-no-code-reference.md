# Two callbacks emitted in another order than the code references them

Family: 4.10

**Symptom:** `make` differs only in where a few in-class static functions sit (`.symtab`/`.dynsym` addresses and the
literal pools that point at them): the original emits `LanguageScreen`'s callbacks as English, Japenese, French,
..., although its constructor's code (GOT and literal-pool order) references them as English, French, ...,
Japenese. Functions come out in the order of first reference at codegen, before optimisation, so the original
referenced `Japenese` early without leaving any code.

**Try:** a reference that generates no code at the right spot, `(void)Japenese;` after the English item, marked
FAKEMATCH (`MobileMenu.cpp`); search for the real shape later (a branch on a flag the optimiser folds, a member
never emitted). Moving the function's definition doesn't change anything: definition order doesn't matter, only
reference order does.
