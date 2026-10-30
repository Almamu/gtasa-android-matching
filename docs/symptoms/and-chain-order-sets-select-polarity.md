# Select chain with inverted tests and a separate return

Family: 4.2

**Symptom:** `if (A && B && C) return w * 1.5f; return w;` gives ours one chain of `it eq`/`it hi` selects into
another register (`vmoveq s2, s0`) and its own `vmov r0, s2; pop`. The original has `it ne`/`it lo` selects that end
in `s0` and fall into a return it shares with another path. Its blocks are also placed differently (here 4 bytes
longer).

**Try:** reorder the `&&` operands, using the line table's columns to find the order. With a compare against a
constant first (`Character < 128 && ...`), SimplifyCFG builds one select of the or'd inverted tests. With that
compare last, the IR is an `and` of the positive tests, which the DAG combiner splits into nested `ne` selects.
`GetJapaneseWidth` (font.cpp) matched with `CFont::UsingRussianLanguage && printingCredits && Character < 128`.
