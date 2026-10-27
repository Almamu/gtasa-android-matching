# New symptoms

Findings for the symptom table in [decompiling.md §4](../decompiling.md#4-when-a-function-wont-match) that haven't
been folded into it yet: one file per finding, so pull requests don't all append to the same table.

- Name the file after the symptom (`swapped-float-operands.md`) and write it as a `Family:` line and two short
  paragraphs:

  ```markdown
  # Swapped float operands

  Family: 4.6

  **Symptom:** what the difference looks like.

  **Try:** what fixed it, with the function where it did.
  ```

  `Family` is required: the number of the section of [decompiling.md §4](../decompiling.md#4-when-a-function-wont-match)
  the finding belongs to (4.1 switches and case order, 4.2 conditions and branch layout, 4.3 statement and store
  order, 4.4 calls and inlining, 4.5 loops, 4.6 floats, 4.7 signedness and narrow loads, 4.8 bools and bitfields,
  4.9 registers, locals and copies, 4.10 data, sections and link order, 4.11 reading the DWARF).
- Check the table and this folder first: if a finding is already there, extend it instead.
- A maintainer runs `tools/foldsymptoms.py` now and then (past ~20 staged files, say) as one pull request: it appends
  each file as a row at the end of its family's table, lists it below and deletes it (`--dry-run` shows what it
  would do). Reordering rows by likelihood within a family stays a hand edit.

Search both: `grep -ri <word> docs/decompiling.md docs/symptoms`.

## Folded files

Older journal entries name files that were folded into §4 on 2026-11-15. Each one's text is a row of the family
below (search the table for the function it names):

| File | Section |
|---|---|
| `address-kept-in-register-after-sunk-store.md` | [4.3 Statement and store order](../decompiling.md#43-statement-and-store-order) |
| `adjacent-stores-merged-by-statement-order.md` | [4.3 Statement and store order](../decompiling.md#43-statement-and-store-order) |
| `and-condition-nested-if-test-order.md` | [4.2 Conditions, branch layout and early returns](../decompiling.md#42-conditions-branch-layout-and-early-returns) |
| `and-condition-order-decides-outer-select.md` | [4.2 Conditions, branch layout and early returns](../decompiling.md#42-conditions-branch-layout-and-early-returns) |
| `and-operand-order-sets-block-layout.md` | [4.2 Conditions, branch layout and early returns](../decompiling.md#42-conditions-branch-layout-and-early-returns) |
| `and-terms-order-in-early-return.md` | [4.2 Conditions, branch layout and early returns](../decompiling.md#42-conditions-branch-layout-and-early-returns) |
| `argument-call-picks-callee-argument.md` | [4.4 Calls, inlining and what's inline in headers](../decompiling.md#44-calls-inlining-and-whats-inline-in-headers) |
| `array-init-with-computed-element.md` | [4.3 Statement and store order](../decompiling.md#43-statement-and-store-order) |
| `bitfield-assignments-merge-order.md` | [4.8 Bools, flags and bitfields](../decompiling.md#48-bools-flags-and-bitfields) |
| `bitfield-set-before-neighbour-store-hoists-load.md` | [4.8 Bools, flags and bitfields](../decompiling.md#48-bools-flags-and-bitfields) |
| `bitfield-set-from-condition-select.md` | [4.8 Bools, flags and bitfields](../decompiling.md#48-bools-flags-and-bitfields) |
| `bitwise-and-of-conditions.md` | [4.2 Conditions, branch layout and early returns](../decompiling.md#42-conditions-branch-layout-and-early-returns) |
| `bool-call-result-cmp-one.md` | [4.8 Bools, flags and bitfields](../decompiling.md#48-bools-flags-and-bitfields) |
| `bool-helper-condition-written-out.md` | [4.4 Calls, inlining and what's inline in headers](../decompiling.md#44-calls-inlining-and-whats-inline-in-headers) |
| `bool-returns-merged-into-register.md` | [4.2 Conditions, branch layout and early returns](../decompiling.md#42-conditions-branch-layout-and-early-returns) |
| `branch-store-pair-order-merges-strd.md` | [4.3 Statement and store order](../decompiling.md#43-statement-and-store-order) |
| `byte-index-without-mask.md` | [4.7 Signedness, narrow loads and integer shapes](../decompiling.md#47-signedness-narrow-loads-and-integer-shapes) |
| `call-term-first-loads-after-call.md` | [4.4 Calls, inlining and what's inline in headers](../decompiling.md#44-calls-inlining-and-whats-inline-in-headers) |
| `calls-hoisted-above-null-test.md` | [4.4 Calls, inlining and what's inline in headers](../decompiling.md#44-calls-inlining-and-whats-inline-in-headers) |
| `check-read-before-duplicated-inline.md` | [4.4 Calls, inlining and what's inline in headers](../decompiling.md#44-calls-inlining-and-whats-inline-in-headers) |
| `clamp-select-into-constant.md` | [4.6 Floats: operand order, constants, conversions, clamps](../decompiling.md#46-floats-operand-order-constants-conversions-clamps) |
| `clamp-tests-high-then-low-then-reselects.md` | [4.6 Floats: operand order, constants, conversions, clamps](../decompiling.md#46-floats-operand-order-constants-conversions-clamps) |
| `clamp-three-conditional-moves.md` | [4.6 Floats: operand order, constants, conversions, clamps](../decompiling.md#46-floats-operand-order-constants-conversions-clamps) |
| `clamp-to-byte-minus-one.md` | [4.7 Signedness, narrow loads and integer shapes](../decompiling.md#47-signedness-narrow-loads-and-integer-shapes) |
| `clamp-two-ifs-vmax-vmin.md` | [4.6 Floats: operand order, constants, conversions, clamps](../decompiling.md#46-floats-operand-order-constants-conversions-clamps) |
| `clamped-table-index-literal-pool.md` | [4.6 Floats: operand order, constants, conversions, clamps](../decompiling.md#46-floats-operand-order-constants-conversions-clamps) |
| `cleanup-per-failure-tail-merged.md` | [4.2 Conditions, branch layout and early returns](../decompiling.md#42-conditions-branch-layout-and-early-returns) |
| `common-call-args-hoisted.md` | [4.4 Calls, inlining and what's inline in headers](../decompiling.md#44-calls-inlining-and-whats-inline-in-headers) |
| `common-prefix-hoisted-above-if.md` | [4.9 Registers, locals, stack slots and copies](../decompiling.md#49-registers-locals-stack-slots-and-copies) |
| `compare-against-negated-value.md` | [4.2 Conditions, branch layout and early returns](../decompiling.md#42-conditions-branch-layout-and-early-returns) |
| `compare-against-variable-keeps-floats.md` | [4.6 Floats: operand order, constants, conversions, clamps](../decompiling.md#46-floats-operand-order-constants-conversions-clamps) |
| `compare-on-constant-table-folded.md` | [4.5 Loops](../decompiling.md#45-loops) |
| `compare-shifted-zero-vs-immediate.md` | [4.2 Conditions, branch layout and early returns](../decompiling.md#42-conditions-branch-layout-and-early-returns) |
| `compound-assignment-in-call-argument.md` | [4.3 Statement and store order](../decompiling.md#43-statement-and-store-order) |
| `compound-assignment-loads-rhs-first.md` | [4.6 Floats: operand order, constants, conversions, clamps](../decompiling.md#46-floats-operand-order-constants-conversions-clamps) |
| `condition-chain-sinking.md` | [4.2 Conditions, branch layout and early returns](../decompiling.md#42-conditions-branch-layout-and-early-returns) |
| `condition-order-reads-past-array.md` | [4.5 Loops](../decompiling.md#45-loops) |
| `condition-retested-after-known-path.md` | [4.2 Conditions, branch layout and early returns](../decompiling.md#42-conditions-branch-layout-and-early-returns) |
| `conditional-argument-call-per-arm.md` | [4.4 Calls, inlining and what's inline in headers](../decompiling.md#44-calls-inlining-and-whats-inline-in-headers) |
| `const-local-not-copied.md` | [4.9 Registers, locals, stack slots and copies](../decompiling.md#49-registers-locals-stack-slots-and-copies) |
| `constant-times-select-folded.md` | [4.6 Floats: operand order, constants, conversions, clamps](../decompiling.md#46-floats-operand-order-constants-conversions-clamps) |
| `constructor-lines-before-brace.md` | [4.3 Statement and store order](../decompiling.md#43-statement-and-store-order) |
| `copy-pair-sunk-into-one.md` | [4.9 Registers, locals, stack slots and copies](../decompiling.md#49-registers-locals-stack-slots-and-copies) |
| `count-before-branch-select.md` | [4.2 Conditions, branch layout and early returns](../decompiling.md#42-conditions-branch-layout-and-early-returns) |
| `countdown-loop-while-decrement.md` | [4.5 Loops](../decompiling.md#45-loops) |
| `counter-post-increment-in-compare.md` | [4.5 Loops](../decompiling.md#45-loops) |
| `counters-incremented-in-loop.md` | [4.5 Loops](../decompiling.md#45-loops) |
| `debug-value-blocks-cbz.md` | [4.2 Conditions, branch layout and early returns](../decompiling.md#42-conditions-branch-layout-and-early-returns) |
| `declaration-order-registers.md` | [4.9 Registers, locals, stack slots and copies](../decompiling.md#49-registers-locals-stack-slots-and-copies) |
| `degree-constants-pi-3-14159.md` | [4.6 Floats: operand order, constants, conversions, clamps](../decompiling.md#46-floats-operand-order-constants-conversions-clamps) |
| `destructor-d1-instead-of-d2.md` | [4.10 Data, sections, symbols and link order](../decompiling.md#410-data-sections-symbols-and-link-order) |
| `divide-by-clamped-value-reciprocal-select.md` | [4.6 Floats: operand order, constants, conversions, clamps](../decompiling.md#46-floats-operand-order-constants-conversions-clamps) |
| `dwarf-locals-not-in-declaration-order.md` | [4.11 Reading the DWARF and the line table](../decompiling.md#411-reading-the-dwarf-and-the-line-table) |
| `else-case-lines-first.md` | [4.2 Conditions, branch layout and early returns](../decompiling.md#42-conditions-branch-layout-and-early-returns) |
| `else-if-chain-tests-in-reverse.md` | [4.1 Switches, case order and literal pools](../decompiling.md#41-switches-case-order-and-literal-pools) |
| `else-if-equality-chain-reversed.md` | [4.1 Switches, case order and literal pools](../decompiling.md#41-switches-case-order-and-literal-pools) |
| `equality-chain-unsigned-range-check.md` | [4.7 Signedness, narrow loads and integer shapes](../decompiling.md#47-signedness-narrow-loads-and-integer-shapes) |
| `escaped-local-keeps-dead-stores.md` | [4.9 Registers, locals, stack slots and copies](../decompiling.md#49-registers-locals-stack-slots-and-copies) |
| `escaped-local-reloaded-vs-forwarded-member.md` | [4.9 Registers, locals, stack slots and copies](../decompiling.md#49-registers-locals-stack-slots-and-copies) |
| `explicit-null-in-else-materialises-zero.md` | [4.2 Conditions, branch layout and early returns](../decompiling.md#42-conditions-branch-layout-and-early-returns) |
| `explicit-zero-case-first-in-switch.md` | [4.1 Switches, case order and literal pools](../decompiling.md#41-switches-case-order-and-literal-pools) |
| `extab-order-from-global-definition-position.md` | [4.10 Data, sections, symbols and link order](../decompiling.md#410-data-sections-symbols-and-link-order) |
| `failure-checks-merged-via-status.md` | [4.2 Conditions, branch layout and early returns](../decompiling.md#42-conditions-branch-layout-and-early-returns) |
| `fcmp-form-changes-if-conversion.md` | [4.2 Conditions, branch layout and early returns](../decompiling.md#42-conditions-branch-layout-and-early-returns) |
| `file-line-macro-arguments.md` | [4.10 Data, sections, symbols and link order](../decompiling.md#410-data-sections-symbols-and-link-order) |
| `file-static-stores-dropped-without-reader.md` | [4.10 Data, sections, symbols and link order](../decompiling.md#410-data-sections-symbols-and-link-order) |
| `file-static-vs-function-static.md` | [4.10 Data, sections, symbols and link order](../decompiling.md#410-data-sections-symbols-and-link-order) |
| `flag-compared-to-false-block-order.md` | [4.2 Conditions, branch layout and early returns](../decompiling.md#42-conditions-branch-layout-and-early-returns) |
| `flag-or-loop-variable-declaration-order.md` | [4.9 Registers, locals, stack slots and copies](../decompiling.md#49-registers-locals-stack-slots-and-copies) |
| `flag-select-constant-polarity.md` | [4.2 Conditions, branch layout and early returns](../decompiling.md#42-conditions-branch-layout-and-early-returns) |
| `flag-test-before-pointer-test.md` | [4.2 Conditions, branch layout and early returns](../decompiling.md#42-conditions-branch-layout-and-early-returns) |
| `float-constant-off-by-one-ulp.md` | [4.6 Floats: operand order, constants, conversions, clamps](../decompiling.md#46-floats-operand-order-constants-conversions-clamps) |
| `float-constant-pair-table-load.md` | [4.6 Floats: operand order, constants, conversions, clamps](../decompiling.md#46-floats-operand-order-constants-conversions-clamps) |
| `float-copied-in-one-arm-integer-store.md` | [4.3 Statement and store order](../decompiling.md#43-statement-and-store-order) |
| `float-literal-in-double-compare.md` | [4.6 Floats: operand order, constants, conversions, clamps](../decompiling.md#46-floats-operand-order-constants-conversions-clamps) |
| `float-pair-assigned-through-core-registers.md` | [4.6 Floats: operand order, constants, conversions, clamps](../decompiling.md#46-floats-operand-order-constants-conversions-clamps) |
| `float-popped-through-core-register.md` | [4.6 Floats: operand order, constants, conversions, clamps](../decompiling.md#46-floats-operand-order-constants-conversions-clamps) |
| `float-return-integer-load-separate-returns.md` | [4.6 Floats: operand order, constants, conversions, clamps](../decompiling.md#46-floats-operand-order-constants-conversions-clamps) |
| `float-select-vmin-declaration-order.md` | [4.5 Loops](../decompiling.md#45-loops) |
| `float-test-first-keeps-repeated-int-tests.md` | [4.2 Conditions, branch layout and early returns](../decompiling.md#42-conditions-branch-layout-and-early-returns) |
| `float-to-byte-signed-convert.md` | [4.6 Floats: operand order, constants, conversions, clamps](../decompiling.md#46-floats-operand-order-constants-conversions-clamps) |
| `frame-larger-function-scope-local.md` | [4.9 Registers, locals, stack slots and copies](../decompiling.md#49-registers-locals-stack-slots-and-copies) |
| `function-placed-by-removed-call.md` | [4.10 Data, sections, symbols and link order](../decompiling.md#410-data-sections-symbols-and-link-order) |
| `global-counter-increments-per-element.md` | [4.3 Statement and store order](../decompiling.md#43-statement-and-store-order) |
| `helper-inlined-twice-instead-of-tail-called.md` | [4.1 Switches, case order and literal pools](../decompiling.md#41-switches-case-order-and-literal-pools) |
| `hoisted-case-products.md` | [4.1 Switches, case order and literal pools](../decompiling.md#41-switches-case-order-and-literal-pools) |
| `if-chain-stores-sunk-with-switch-tail.md` | [4.1 Switches, case order and literal pools](../decompiling.md#41-switches-case-order-and-literal-pools) |
| `if-else-order-changes-if-conversion.md` | [4.2 Conditions, branch layout and early returns](../decompiling.md#42-conditions-branch-layout-and-early-returns) |
| `index-switch-explicit-default.md` | [4.1 Switches, case order and literal pools](../decompiling.md#41-switches-case-order-and-literal-pools) |
| `inline-bool-helper-if-return-true.md` | [4.4 Calls, inlining and what's inline in headers](../decompiling.md#44-calls-inlining-and-whats-inline-in-headers) |
| `inline-helper-also-out-of-line.md` | [4.4 Calls, inlining and what's inline in headers](../decompiling.md#44-calls-inlining-and-whats-inline-in-headers) |
| `inline-or-helper-teq.md` | [4.4 Calls, inlining and what's inline in headers](../decompiling.md#44-calls-inlining-and-whats-inline-in-headers) |
| `inlined-bool-helper-speculated-in-one-caller.md` | [4.4 Calls, inlining and what's inline in headers](../decompiling.md#44-calls-inlining-and-whats-inline-in-headers) |
| `integer-clamp-ternary-before-convert.md` | [4.6 Floats: operand order, constants, conversions, clamps](../decompiling.md#46-floats-operand-order-constants-conversions-clamps) |
| `list-walk-load-at-loop-top.md` | [4.5 Loops](../decompiling.md#45-loops) |
| `literal-vector-argument-keeps-constants.md` | [4.9 Registers, locals, stack slots and copies](../decompiling.md#49-registers-locals-stack-slots-and-copies) |
| `load-before-null-check.md` | [4.2 Conditions, branch layout and early returns](../decompiling.md#42-conditions-branch-layout-and-early-returns) |
| `load-before-store-blocks-phi-of-loads.md` | [4.5 Loops](../decompiling.md#45-loops) |
| `loads-hoisted-above-branch-by-earlier-statement.md` | [4.9 Registers, locals, stack slots and copies](../decompiling.md#49-registers-locals-stack-slots-and-copies) |
| `local-array-gets-a-symbol.md` | [4.10 Data, sections, symbols and link order](../decompiling.md#410-data-sections-symbols-and-link-order) |
| `local-bool-hoists-test.md` | [4.2 Conditions, branch layout and early returns](../decompiling.md#42-conditions-branch-layout-and-early-returns) |
| `long-function-follow-dwarf-locals.md` | [4.11 Reading the DWARF and the line table](../decompiling.md#411-reading-the-dwarf-and-the-line-table) |
| `loop-bound-test-first-keeps-load-at-top.md` | [4.5 Loops](../decompiling.md#45-loops) |
| `loop-carried-load-same-address-expression.md` | [4.5 Loops](../decompiling.md#45-loops) |
| `loop-compare-follows-inlined-subtraction.md` | [4.5 Loops](../decompiling.md#45-loops) |
| `loop-constants-register-order.md` | [4.5 Loops](../decompiling.md#45-loops) |
| `loop-counter-unsigned-bls.md` | [4.5 Loops](../decompiling.md#45-loops) |
| `loop-ended-by-counter-assignment.md` | [4.5 Loops](../decompiling.md#45-loops) |
| `loop-exit-by-counter.md` | [4.5 Loops](../decompiling.md#45-loops) |
| `loop-invariant-added-at-use.md` | [4.5 Loops](../decompiling.md#45-loops) |
| `loop-invariant-attributed-to-earlier-line.md` | [4.11 Reading the DWARF and the line table](../decompiling.md#411-reading-the-dwarf-and-the-line-table) |
| `loop-invariant-size-reloaded-after-guard.md` | [4.5 Loops](../decompiling.md#45-loops) |
| `loop-pointers-not-shared-index.md` | [4.5 Loops](../decompiling.md#45-loops) |
| `loop-pop-rotated-do-while.md` | [4.5 Loops](../decompiling.md#45-loops) |
| `loop-reloads-pool-pointer.md` | [4.5 Loops](../decompiling.md#45-loops) |
| `macro-operand-order-literal-pool.md` | [4.10 Data, sections, symbols and link order](../decompiling.md#410-data-sections-symbols-and-link-order) |
| `member-read-first-then-conditional-overwrite.md` | [4.9 Registers, locals, stack slots and copies](../decompiling.md#49-registers-locals-stack-slots-and-copies) |
| `member-vector-copy-before-switch.md` | [4.9 Registers, locals, stack slots and copies](../decompiling.md#49-registers-locals-stack-slots-and-copies) |
| `memcpy-alignment-from-pointer-type.md` | [4.10 Data, sections, symbols and link order](../decompiling.md#410-data-sections-symbols-and-link-order) |
| `memset-struct-local-phi-order.md` | [4.3 Statement and store order](../decompiling.md#43-statement-and-store-order) |
| `merged-constant-table-alignment.md` | [4.10 Data, sections, symbols and link order](../decompiling.md#410-data-sections-symbols-and-link-order) |
| `merged-stores-out-of-source-order.md` | [4.3 Statement and store order](../decompiling.md#43-statement-and-store-order) |
| `min-max-of-loads-selects-index.md` | [4.6 Floats: operand order, constants, conversions, clamps](../decompiling.md#46-floats-operand-order-constants-conversions-clamps) |
| `min-max-select-operand-order.md` | [4.6 Floats: operand order, constants, conversions, clamps](../decompiling.md#46-floats-operand-order-constants-conversions-clamps) |
| `min-of-three-pointer-select.md` | [4.6 Floats: operand order, constants, conversions, clamps](../decompiling.md#46-floats-operand-order-constants-conversions-clamps) |
| `missing-static-initializer.md` | [4.10 Data, sections, symbols and link order](../decompiling.md#410-data-sections-symbols-and-link-order) |
| `mode-test-before-null-test.md` | [4.2 Conditions, branch layout and early returns](../decompiling.md#42-conditions-branch-layout-and-early-returns) |
| `model-index-load-width.md` | [4.7 Signedness, narrow loads and integer shapes](../decompiling.md#47-signedness-narrow-loads-and-integer-shapes) |
| `multiply-by-constant-reciprocal.md` | [4.6 Floats: operand order, constants, conversions, clamps](../decompiling.md#46-floats-operand-order-constants-conversions-clamps) |
| `named-local-for-call-result.md` | [4.9 Registers, locals, stack slots and copies](../decompiling.md#49-registers-locals-stack-slots-and-copies) |
| `nearest-search-tracking-pointer-blocks-vmin.md` | [4.5 Loops](../decompiling.md#45-loops) |
| `negative-case-first-compares-minus-one.md` | [4.2 Conditions, branch layout and early returns](../decompiling.md#42-conditions-branch-layout-and-early-returns) |
| `negative-literal-keeps-division.md` | [4.6 Floats: operand order, constants, conversions, clamps](../decompiling.md#46-floats-operand-order-constants-conversions-clamps) |
| `next-index-bound-layout.md` | [4.2 Conditions, branch layout and early returns](../decompiling.md#42-conditions-branch-layout-and-early-returns) |
| `null-store-after-delete-skipped.md` | [4.2 Conditions, branch layout and early returns](../decompiling.md#42-conditions-branch-layout-and-early-returns) |
| `null-test-first-for-fallthrough.md` | [4.2 Conditions, branch layout and early returns](../decompiling.md#42-conditions-branch-layout-and-early-returns) |
| `one-loop-two-dwarf-scopes.md` | [4.11 Reading the DWARF and the line table](../decompiling.md#411-reading-the-dwarf-and-the-line-table) |
| `or-of-equalities-operand-order-threads-branch.md` | [4.2 Conditions, branch layout and early returns](../decompiling.md#42-conditions-branch-layout-and-early-returns) |
| `or-of-equalities-select-use-switch.md` | [4.1 Switches, case order and literal pools](../decompiling.md#41-switches-case-order-and-literal-pools) |
| `or-operand-order-load-width.md` | [4.7 Signedness, narrow loads and integer shapes](../decompiling.md#47-signedness-narrow-loads-and-integer-shapes) |
| `packed-colour-or-order-reversed.md` | [4.3 Statement and store order](../decompiling.md#43-statement-and-store-order) |
| `parameter-stored-not-local.md` | [4.9 Registers, locals, stack slots and copies](../decompiling.md#49-registers-locals-stack-slots-and-copies) |
| `per-arm-call-not-sunk.md` | [4.4 Calls, inlining and what's inline in headers](../decompiling.md#44-calls-inlining-and-whats-inline-in-headers) |
| `piece-weak-copies-of-header-virtuals.md` | [4.4 Calls, inlining and what's inline in headers](../decompiling.md#44-calls-inlining-and-whats-inline-in-headers) |
| `pointer-fields-reloaded-after-store.md` | [4.9 Registers, locals, stack slots and copies](../decompiling.md#49-registers-locals-stack-slots-and-copies) |
| `pointer-reloaded-from-member-before-call.md` | [4.9 Registers, locals, stack slots and copies](../decompiling.md#49-registers-locals-stack-slots-and-copies) |
| `pool-loop-while-decrement.md` | [4.5 Loops](../decompiling.md#45-loops) |
| `pool-pointer-reloaded-each-iteration.md` | [4.5 Loops](../decompiling.md#45-loops) |
| `range-tests-or-without-branches.md` | [4.2 Conditions, branch layout and early returns](../decompiling.md#42-conditions-branch-layout-and-early-returns) |
| `repeated-block-merged-when-identical.md` | [4.2 Conditions, branch layout and early returns](../decompiling.md#42-conditions-branch-layout-and-early-returns) |
| `repeated-expression-not-local.md` | [4.9 Registers, locals, stack slots and copies](../decompiling.md#49-registers-locals-stack-slots-and-copies) |
| `return-in-inner-loop-ends-outer-loop.md` | [4.5 Loops](../decompiling.md#45-loops) |
| `return-local-reloaded-on-some-paths.md` | [4.9 Registers, locals, stack slots and copies](../decompiling.md#49-registers-locals-stack-slots-and-copies) |
| `row-pointer-blocks-address-pre.md` | [4.9 Registers, locals, stack slots and copies](../decompiling.md#49-registers-locals-stack-slots-and-copies) |
| `same-call-in-both-arms-keeps-two-inlined-copies.md` | [4.4 Calls, inlining and what's inline in headers](../decompiling.md#44-calls-inlining-and-whats-inline-in-headers) |
| `same-compare-hoisted-from-both-arms.md` | [4.9 Registers, locals, stack slots and copies](../decompiling.md#49-registers-locals-stack-slots-and-copies) |
| `same-stores-both-arms-sunk-into-phi.md` | [4.3 Statement and store order](../decompiling.md#43-statement-and-store-order) |
| `search-loop-bound-tested-second.md` | [4.5 Loops](../decompiling.md#45-loops) |
| `search-loop-returns-constant-after.md` | [4.5 Loops](../decompiling.md#45-loops) |
| `search-loop-then-test-index.md` | [4.5 Loops](../decompiling.md#45-loops) |
| `search-loop-unrolled-test-element-first.md` | [4.5 Loops](../decompiling.md#45-loops) |
| `select-from-if-else-pair.md` | [4.2 Conditions, branch layout and early returns](../decompiling.md#42-conditions-branch-layout-and-early-returns) |
| `separate-ifs-keep-load.md` | [4.9 Registers, locals, stack slots and copies](../decompiling.md#49-registers-locals-stack-slots-and-copies) |
| `shared-return-blocks-from-break.md` | [4.2 Conditions, branch layout and early returns](../decompiling.md#42-conditions-branch-layout-and-early-returns) |
| `shared-return-true-block.md` | [4.2 Conditions, branch layout and early returns](../decompiling.md#42-conditions-branch-layout-and-early-returns) |
| `shared-tail-sunk-same-loop-variable.md` | [4.5 Loops](../decompiling.md#45-loops) |
| `signed-byte-switch-ldrsb.md` | [4.7 Signedness, narrow loads and integer shapes](../decompiling.md#47-signedness-narrow-loads-and-integer-shapes) |
| `signed-index-test-early-return.md` | [4.2 Conditions, branch layout and early returns](../decompiling.md#42-conditions-branch-layout-and-early-returns) |
| `skip-loop-equality-counter.md` | [4.5 Loops](../decompiling.md#45-loops) |
| `sprintf-selected-literal.md` | [4.4 Calls, inlining and what's inline in headers](../decompiling.md#44-calls-inlining-and-whats-inline-in-headers) |
| `stack-local-offset-aggregate-init.md` | [4.9 Registers, locals, stack slots and copies](../decompiling.md#49-registers-locals-stack-slots-and-copies) |
| `statement-after-shared-tail-blocks-merge.md` | [4.2 Conditions, branch layout and early returns](../decompiling.md#42-conditions-branch-layout-and-early-returns) |
| `stored-argument-instead-of-constant.md` | [4.3 Statement and store order](../decompiling.md#43-statement-and-store-order) |
| `string-address-adr-vs-rodata.md` | [4.10 Data, sections, symbols and link order](../decompiling.md#410-data-sections-symbols-and-link-order) |
| `strlen-memcpy-for-string-copy.md` | [4.4 Calls, inlining and what's inline in headers](../decompiling.md#44-calls-inlining-and-whats-inline-in-headers) |
| `struct-read-ldrd-vs-two-loads.md` | [4.9 Registers, locals, stack slots and copies](../decompiling.md#49-registers-locals-stack-slots-and-copies) |
| `sum-operand-order-call-order.md` | [4.6 Floats: operand order, constants, conversions, clamps](../decompiling.md#46-floats-operand-order-constants-conversions-clamps) |
| `switch-case-leaves-result-unset.md` | [4.1 Switches, case order and literal pools](../decompiling.md#41-switches-case-order-and-literal-pools) |
| `switch-case-order-block-layout.md` | [4.1 Switches, case order and literal pools](../decompiling.md#41-switches-case-order-and-literal-pools) |
| `switch-case-order-sets-literal-pool.md` | [4.1 Switches, case order and literal pools](../decompiling.md#41-switches-case-order-and-literal-pools) |
| `switch-case-peeled-after-switch.md` | [4.1 Switches, case order and literal pools](../decompiling.md#41-switches-case-order-and-literal-pools) |
| `switch-case-zero-break-pool-order.md` | [4.1 Switches, case order and literal pools](../decompiling.md#41-switches-case-order-and-literal-pools) |
| `switch-cases-one-bit-apart-orr.md` | [4.1 Switches, case order and literal pools](../decompiling.md#41-switches-case-order-and-literal-pools) |
| `switch-dead-compare-before-branch.md` | [4.1 Switches, case order and literal pools](../decompiling.md#41-switches-case-order-and-literal-pools) |
| `switch-returning-strings-case-order.md` | [4.1 Switches, case order and literal pools](../decompiling.md#41-switches-case-order-and-literal-pools) |
| `switch-shared-tail-except-some-cases.md` | [4.1 Switches, case order and literal pools](../decompiling.md#41-switches-case-order-and-literal-pools) |
| `switch-table-in-constant-island.md` | [4.10 Data, sections, symbols and link order](../decompiling.md#410-data-sections-symbols-and-link-order) |
| `table-index-mask-then-shift.md` | [4.7 Signedness, narrow loads and integer shapes](../decompiling.md#47-signedness-narrow-loads-and-integer-shapes) |
| `tail-recursion-loop-reloads-counter.md` | [4.4 Calls, inlining and what's inline in headers](../decompiling.md#44-calls-inlining-and-whats-inline-in-headers) |
| `temporaries-stack-order-named-locals.md` | [4.9 Registers, locals, stack slots and copies](../decompiling.md#49-registers-locals-stack-slots-and-copies) |
| `tree-walk-do-while.md` | [4.5 Loops](../decompiling.md#45-loops) |
| `two-compares-folded-into-range.md` | [4.1 Switches, case order and literal pools](../decompiling.md#41-switches-case-order-and-literal-pools) |
| `two-compares-merged-it-ne.md` | [4.1 Switches, case order and literal pools](../decompiling.md#41-switches-case-order-and-literal-pools) |
| `unpaired-stores-packed-struct.md` | [4.9 Registers, locals, stack slots and copies](../decompiling.md#49-registers-locals-stack-slots-and-copies) |
| `unsigned-test-greater-than-zero.md` | [4.7 Signedness, narrow loads and integer shapes](../decompiling.md#47-signedness-narrow-loads-and-integer-shapes) |
| `unused-this-passed-as-undef.md` | [4.4 Calls, inlining and what's inline in headers](../decompiling.md#44-calls-inlining-and-whats-inline-in-headers) |
| `vanished-call-still-places-function.md` | [4.10 Data, sections, symbols and link order](../decompiling.md#410-data-sections-symbols-and-link-order) |
| `vector-copied-in-integer-registers.md` | [4.9 Registers, locals, stack slots and copies](../decompiling.md#49-registers-locals-stack-slots-and-copies) |
| `vector-copy-three-word-ldm.md` | [4.9 Registers, locals, stack slots and copies](../decompiling.md#49-registers-locals-stack-slots-and-copies) |
| `vector-difference-local-loads-before-call.md` | [4.9 Registers, locals, stack slots and copies](../decompiling.md#49-registers-locals-stack-slots-and-copies) |
| `vector-local-filled-member-by-member.md` | [4.9 Registers, locals, stack slots and copies](../decompiling.md#49-registers-locals-stack-slots-and-copies) |
| `vector-loop-read-scalar-remainder.md` | [4.5 Loops](../decompiling.md#45-loops) |
| `vector-stores-neighbour-statement.md` | [4.3 Statement and store order](../decompiling.md#43-statement-and-store-order) |
| `weak-copies-out-of-order.md` | [4.10 Data, sections, symbols and link order](../decompiling.md#410-data-sections-symbols-and-link-order) |
| `while-loadline-loop-block-placement.md` | [4.5 Loops](../decompiling.md#45-loops) |
| `wrong-callee-masked.md` | [4.10 Data, sections, symbols and link order](../decompiling.md#410-data-sections-symbols-and-link-order) |
| `zero-on-one-path-initialise-at-declaration.md` | [4.9 Registers, locals, stack slots and copies](../decompiling.md#49-registers-locals-stack-slots-and-copies) |
| `zero-stores-merged-where-original-interleaves.md` | [4.3 Statement and store order](../decompiling.md#43-statement-and-store-order) |
