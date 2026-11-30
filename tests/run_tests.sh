#!/bin/bash
# Test suite for the fsm simulator.
# Usage: tests/run_tests.sh [path-to-fsm-binary]   (run from anywhere)

cd "$(dirname "$0")" || exit 1
FSM="${1:-../fsm}"
C=cases
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

pass=0
fail=0

# expect NAME EXIT_CODE PATTERN -- fsm-args...
# Runs fsm with the given arguments (stdin from $STDIN if set) and checks
# the exit code and that PATTERN (grep -E) appears in stdout+stderr.
expect() {
  local name="$1" want_code="$2" pattern="$3"
  shift 4
  local out code
  out="$("$FSM" "$@" < "${STDIN:-/dev/null}" 2>&1)"
  code=$?
  if [ "$code" -eq "$want_code" ] && grep -Eq -- "$pattern" <<<"$out"; then
    pass=$((pass + 1))
    echo "PASS  $name"
  else
    fail=$((fail + 1))
    echo "FAIL  $name (exit $code, wanted $want_code; pattern: $pattern)"
    sed 's/^/        | /' <<<"$out"
  fi
}

# ---------- valid programs ----------
expect "sample: 8 steps, ends in state 2" 0 "after 8 steps, .* at state 2$" \
  -- $C/sample.fsm $C/sample.inputs
expect "turnstile: coin, coin, push re-locks (state 0)" 0 "after 3 steps, .* at state 0$" \
  -- $C/turnstile.fsm $C/turnstile.inputs
expect "turnstile: two coins unlock (state 2)" 0 "after 2 steps, .* at state 2$" \
  -- $C/turnstile.fsm $C/turnstile_unlocked.inputs
expect "empty inputs file runs zero steps" 0 "after 0 steps, .* at state 0$" \
  -- $C/turnstile.fsm $C/empty.inputs
expect "blank lines, indentation, no trailing newline" 0 "after 3 steps, .* at state 0$" \
  -- $C/turnstile.fsm $C/whitespace.inputs
expect "empty fsm with empty inputs" 0 "FSM has 0 transitions" \
  -- $C/empty.fsm $C/empty.inputs
expect "self loop" 0 "after 1 steps, .* at state 0$" \
  -- $C/selfloop.fsm $C/a.inputs

# exactly 100 transitions (the limit) is accepted
for i in $(seq 0 99); do echo "$i:a>$((i + 1))"; done > "$TMP/max.fsm"
for i in $(seq 1 100); do echo a; done > "$TMP/max.inputs"
expect "exactly 100 transitions accepted" 0 "after 100 steps, .* at state 100$" \
  -- "$TMP/max.fsm" "$TMP/max.inputs"

# ---------- errors in the FSM definition ----------
echo "100:a>0" >> "$TMP/max.fsm"
expect "101 transitions rejected" 1 "too many transitions .* line 101" \
  -- "$TMP/max.fsm" $C/a.inputs
expect "duplicate transition" 1 "duplicate entry error at line 2" \
  -- $C/duplicate.fsm $C/a.inputs
expect "ambiguous transition" 1 "ambiguous entry error at line 2" \
  -- $C/ambiguous.fsm $C/a.inputs
expect "uppercase input letter" 1 "invalid input A at line number 1" \
  -- $C/uppercase.fsm $C/a.inputs
expect "malformed line" 1 "invalid content at line number 2" \
  -- $C/malformed.fsm $C/a.inputs
expect "negative state number" 1 "negative state number at line number 1" \
  -- $C/negative.fsm $C/a.inputs
expect "old space-separated format rejected" 1 "invalid content at line number 1" \
  -- $C/old_format.fsm $C/a.inputs
expect "missing fsm file" 1 "No such file" \
  -- $C/does_not_exist.fsm $C/a.inputs

# ---------- errors while running ----------
expect "input with no transition" 1 "invalid input x at line number 2, no next state found" \
  -- $C/turnstile.fsm $C/missing_transition.inputs
expect "missing inputs file" 1 "No such file" \
  -- $C/turnstile.fsm $C/does_not_exist.inputs

# ---------- command line and debugger ----------
expect "no arguments prints usage" 1 "\[-d\] fsm_states_filename" --
expect "unknown flag prints usage" 1 "\[-d\] fsm_states_filename" \
  -- -x $C/turnstile.fsm $C/turnstile.inputs

printf 'p\nn\nn\nn\n' > "$TMP/dbg"
STDIN="$TMP/dbg" expect "debugger: p prints the table" 0 "transition 7: state 3 with input p goes to state 1" \
  -- -d $C/turnstile.fsm $C/turnstile.inputs
printf 'z\nn\nn\nn\n' > "$TMP/dbg"
STDIN="$TMP/dbg" expect "debugger: unknown command reported" 0 "invalid debugger command z" \
  -- -d $C/turnstile.fsm $C/turnstile.inputs
expect "debugger: EOF on stdin finishes the run" 0 "after 3 steps, .* at state 0$" \
  -- -d $C/turnstile.fsm $C/turnstile.inputs

echo
echo "$pass passed, $fail failed"
[ "$fail" -eq 0 ]
