# Tests

Run everything with `make test` from the project root.

| File | Expectation |
|------|-------------|
| `valid1.json` | Nested objects, arrays, numbers, booleans, null |
| `valid2_escapes.json` | Escaped quotes, backslashes, newlines and tabs |
| `valid3_scalar.json` | Top-level array of scalars |
| `valid4_duplicates.json` | Repeated constants, so the optimizer must shrink the TAC |
| `invalid_syntax.json` | Rejected (double comma) |
| `invalid_duplicate.json` | Rejected (duplicate key `a`) |
| `invalid_char.json` | Rejected (illegal character `@`) |

## What `run_tests.sh` checks

For each valid file:

1. The compiler finishes and reports successful code generation.
2. The report contains `Semantics preserved: yes` and the CFG reachability line.
3. The generated C compiles and runs.
4. Feeding the generated program's output back through the compiler gives
   identical output (round trip).

For each invalid file the compiler must report an error and must not generate code.

Finally, the optimizer must reduce the instruction count for
`valid4_duplicates.json`.

To add a test, drop a `validN_name.json` or `invalidN_name.json` into this
folder. The script picks it up automatically.
