# fsm

A small simulator for deterministic finite state machines (FSMs), written in C.

You give it two files:

1. A **definition file** that lists the machine's transitions: "in state N, on input letter c, go to state M".
2. An **inputs file** with the sequence of letters to feed the machine.

The simulator starts in state 0, applies each input in turn, prints every
transition it takes, and reports the state it ends in. It stops with an error
if the definition is invalid or if an input has no transition from the current
state.

## Building

```sh
make
```

This produces the `fsm` executable. `make clean` removes the build outputs.

## Running

```sh
./fsm [-d] definition.fsm inputs.inputs
```

`-d` turns on the step-by-step debugger (see [Debugger](#debugger)).

The program exits with status 0 if the run finishes and 1 on any error.

## File formats

### Definition file

One transition per line, in the form `current:input>next`:

```
0:c>1
0:p>0
1:c>2
```

- `current` and `next` are non-negative state numbers.
- `input` is a single lowercase letter, `a` to `z`.
- The machine always starts in state 0.
- The machine must be deterministic: each state can have only one transition
  per letter. A repeated transition is reported as a *duplicate entry*, and two
  different transitions for the same state and letter as an *ambiguous entry*.
- A machine can have at most 100 transitions.
- An empty file is a valid machine with no transitions.

### Inputs file

One letter per line:

```
c
c
p
```

Blank lines and surrounding whitespace are ignored. An empty file is valid and
runs zero steps.

## Example

[tests/cases/turnstile.fsm](tests/cases/turnstile.fsm) models a turnstile that
unlocks after two coins (`c`) and locks again when someone pushes through (`p`):

| State | Meaning                  |
|-------|--------------------------|
| 0     | locked, no credit        |
| 1     | locked, one coin paid    |
| 2     | unlocked, no credit      |
| 3     | unlocked, one coin paid  |

Running it with the inputs `c`, `c`, `p`:

```
$ ./fsm tests/cases/turnstile.fsm tests/cases/turnstile.inputs
processing FSM definition file tests/cases/turnstile.fsm
FSM has 8 transitions
processing FSM inputs file tests/cases/turnstile.inputs
  at step 0, input c transitions FSM from state 0 to state 1
  at step 1, input c transitions FSM from state 1 to state 2
  at step 2, input p transitions FSM from state 2 to state 0
after 3 steps, state machine finished successfully at state 0
```

The machine has no accepting states or other output, so the final state number
is the result of the run.

## Debugger

With `-d`, the simulator pauses at an `FSM debugger>` prompt before each step.
It reads commands from standard input:

| Command | Action                                              |
|---------|-----------------------------------------------------|
| `n`     | take the next step                                  |
| `p`     | print the current state and the full transition table |

If standard input reaches end of file, the debugger turns off and the run
continues to the end.

## Tests

```sh
make test
```

This builds the simulator and runs [tests/run_tests.sh](tests/run_tests.sh),
which covers valid machines, every definition and input error, the
100-transition limit, the command line and the debugger. The test files are in
[tests/cases/](tests/cases/).

To test a different build of the simulator, pass its path:

```sh
tests/run_tests.sh path/to/fsm
```
