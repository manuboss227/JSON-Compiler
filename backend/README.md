# Back end

Generates a C program from the **optimized** TAC, plus the runtime that
program links against.

| File | Role |
|------|------|
| `codegen.c/.h` | `generate_c_code(program, filename)` writes one C statement per TAC instruction, declares one `Value` per temporary, prints the root value and frees every temporary. |
| `runtime.c/.h` | The `Value` type and its operations. |

## Runtime API

    make_object, make_array, make_string, make_number, make_boolean, make_null
    object_add(obj, key, value)         array_add(arr, value)          (take ownership)
    object_add_copy(obj, key, &value)   array_add_copy(arr, &value)    (deep copy)
    print_value(&value, indent)         free_value(&value)

The generated code uses the `*_copy` functions because the optimizer lets
several places share one constant temporary. Copying on attach, and freeing
each temporary exactly once at the end, avoids double frees and leaks.

## Building the generated program

    ./jsonc_compiler input.json -o generated.c
    gcc -Ibackend -o generated generated.c backend/runtime.c
    ./generated

`make run FILE=input.json` does all three steps.
