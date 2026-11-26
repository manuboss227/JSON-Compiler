#!/bin/sh
# Valid files must compile, and the generated program must print JSON
# that, when compiled again, produces identical output (round trip).
# Invalid files must be rejected with a non-zero exit or an error message.
cd "$(dirname "$0")/.." || exit 1
pass=0; fail=0
tmp=$(mktemp -d)

for f in tests/valid*.json; do
    if ./jsonc_compiler "$f" -o "$tmp/g.c" >"$tmp/log" 2>&1 \
       && grep -q "Code generation successful" "$tmp/log" \
       && grep -q "Semantics preserved: yes" "$tmp/log" \
       && grep -q "reachable from B0" "$tmp/log" \
       && gcc -Ibackend -o "$tmp/g" "$tmp/g.c" backend/runtime.c 2>"$tmp/cc" \
       && "$tmp/g" >"$tmp/out1.json" \
       && ./jsonc_compiler "$tmp/out1.json" -o "$tmp/g2.c" >/dev/null 2>&1 \
       && gcc -Ibackend -o "$tmp/g2" "$tmp/g2.c" backend/runtime.c \
       && "$tmp/g2" >"$tmp/out2.json" \
       && cmp -s "$tmp/out1.json" "$tmp/out2.json"; then
        echo "PASS  $f"; pass=$((pass+1))
    else
        echo "FAIL  $f"; fail=$((fail+1))
    fi
done

for f in tests/invalid*.json; do
    ./jsonc_compiler "$f" -o "$tmp/g.c" >"$tmp/log" 2>&1
    rc=$?
    if [ $rc -ne 0 ] || grep -qi "error" "$tmp/log"; then
        if ! grep -q "Code generation successful" "$tmp/log"; then
            echo "PASS  $f (rejected)"; pass=$((pass+1)); continue
        fi
    fi
    echo "FAIL  $f (was accepted)"; fail=$((fail+1))
done

# The duplicate-heavy file must actually shrink
./jsonc_compiler tests/valid4_duplicates.json -o "$tmp/g.c" >"$tmp/log" 2>&1
if grep -Eq "Instructions: ([0-9]+) -> ([0-9]+)" "$tmp/log" && \
   [ "$(sed -n 's/^Instructions: \([0-9]*\) -> \([0-9]*\).*/\1 \2/p' "$tmp/log" | awk '{print ($2<$1)}')" = "1" ]; then
    echo "PASS  optimizer shrinks tests/valid4_duplicates.json"; pass=$((pass+1))
else
    echo "FAIL  optimizer did not shrink duplicates"; fail=$((fail+1))
fi

rm -rf "$tmp"
echo; echo "$pass passed, $fail failed"
[ $fail -eq 0 ]
