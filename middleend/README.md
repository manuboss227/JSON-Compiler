# Middle end

Checks the AST and lowers it to three-address code, then analyzes and
optimizes that code.

| File | Role |
|------|------|
| `semantic.c/.h` | Walks the AST and reports duplicate keys in any object. |
| `symbol_table.c/.h` | Records every key with its scope path and type, and prints the table. |
| `ir.c/.h` | Converts the AST into a typed IR and validates it. |
| `tac.c/.h` | Builds the three-address code as a list of `TACInstr`. Also prints it and can render it back to compact JSON (used to verify the optimizer). |
| `cfg.c/.h` | Splits TAC into basic blocks and connects them. |
| `optimizer.c/.h` | Runs the optimization passes and verifies the result. |

## TAC instructions

    tN = OBJECT            tN = ARRAY
    tN = STRING "text"     tN = NUMBER 3.5
    tN = BOOLEAN true      tN = NULL
    tN["key"] = tM         APPEND tN, tM

Each instruction records the container it belongs to (`owner`), which is how
the CFG finds block boundaries.

## CFG

A new basic block starts at instruction 0 and wherever the owning container
changes. Edges are labelled `enter` (into a nested container) or `return`
(back to the parent). The report also lists nesting depth and checks that
every block is reachable from the entry block.

## Optimizer passes

1. **Constant merging (common subexpression elimination).** A constant that is
   defined more than once is defined once and reused. Containers are never
   merged because each one is a distinct value.
2. **Dead code elimination.** Works backwards from the root value and removes
   instructions whose results are never used.
3. **Temporary renumbering.** Temporaries are renumbered densely in
   definition order.

After the passes, the optimizer rebuilds the JSON from the original and the
optimized TAC and prints `Semantics preserved: yes` only if they match.
