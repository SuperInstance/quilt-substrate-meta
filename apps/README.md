# Apps — small programs built on the substrate

This directory hosts small, self-contained programs that use the
quilt-substrate-meta runtime. They are worked examples: each one
shows a different way a cowboy can ride the prairie.

## repl — the cowboy's campfire

`repl.c` is a tiny interactive shell that demonstrates the substrate's
runtime API end-to-end. It is the place to start if you are a coding
agent (or a person) who has just opened this repo and wants to *feel*
the substrate before reading the math.

### Metaphor

The substrate is the prairie. The cells are the riders and the cattle
on it. The 5 opcodes (BIND, LINK, EFFECT, VIEW, TICK) are the only
verbs a cell understands. `repl` is the cowboy's campfire: a small,
portable, glowing spot where the cowboy sits, speaks the 5 verbs
aloud, and watches the substrate respond.

### Building

From the repository root:

```
make repl
```

This compiles `apps/repl.c` against `libquilt.a` and links them into
the `apps/repl` binary. The full command (in case you want to run it
by hand) is:

```
gcc -std=c99 -Wall -Wextra -Iinclude -o apps/repl apps/repl.c libquilt.a
```

### Running

```
./apps/repl
```

On boot the campfire prints the cowboy's maxim, initializes a
substrate with 16 cells, pre-registers three cells (`alpha` with
value `"0"`, `beta` with `"100"`, `gamma` with `"200"`), and drops
you at a prompt:

```
campfire> _
```

### Commands

All commands are 5 characters or less, because the substrate has
exactly 5 opcodes and a cowboy who has read the docs recognizes the
alphabet.

| Command             | What it does                                                  |
| ------------------- | ------------------------------------------------------------- |
| `bind <c> <text>`   | BIND: set the value of cell `<c>` to `<text>`.                |
| `link <a> <b> <r>`  | LINK: record that `<a>` is related to `<b>` by relation `<r>`. |
| `effe <c>`          | EFFECT: run cell `<c>`'s forward function.                    |
| `view <c>`          | VIEW: print cell `<c>`'s current value.                       |
| `tick <c> <dt>`     | TICK: advance cell `<c>`'s clock by `<dt>` (0..1).            |
| `evol <n> <spec>`   | EVOLVE: register a derived opcode `<n>` from spec `<spec>`.   |
| `list`              | LIST: print every registered cell.                            |
| `maxim`             | MAXIM: print the cowboy's maxim.                              |
| `help`              | HELP: print the command summary.                              |
| `quit`              | QUIT: tear down the substrate and exit.                       |

The `evol` command is the self-evolving demo. Its `<spec>` is a
comma-separated list of single letters drawn from `{B, E, L, T, V}`,
short for the 5 opcodes:

```
campfire> evol my_op B,E,T
```

This asks the substrate to register a derived opcode named `my_op`
that is the composition `(BIND; EFFECT; TICK)`. The substrate runs
the spec through the algebraic-law prover, creates a new cell named
`my_op` if the spec passes, and rejects the spec if it violates a
law. After registration, you can `bind`, `view`, and otherwise treat
`my_op` like any other cell.

### A short session

```
campfire> view alpha
alpha = [len=1] "0"
campfire> bind alpha hello, world
bind alpha -> [len=12] "hello, world"
campfire> link alpha beta knows
link alpha --knows--> beta : ok
campfire> tick gamma 0.25
tick gamma += 0.250000 : ok
campfire> evol greet B,V
evol greet <- [BIND,VIEW] : ok
  (new opcode registered; try: bind greet hello ; view greet)
campfire> list
3 cell(s) registered (capacity 16):
  [0] alpha                = [len=12] "hello, world"
  [1] beta                 = [len=3] "100"
  [2] gamma                = [len=3] "200"
  [3] greet                = [len=0] ""
  ...
campfire> maxim
the cowboy's maxim:
  The unit of foundation is the cell, not the opcode. ...
campfire> quit
campfire out.
```

### What to read next

If `repl.c` makes you want to know more, the natural next stops are:

- `../docs/CODING-AGENT-GUIDE.md` — the 30-second map of the codebase.
- `../docs/MATHEMATICS.md` §1, §2 — the formal definitions of *cell*
  and *message*.
- `../include/substrate.h` — the runtime API the campfire uses.
- `../src/derive.c` — the synthesizer behind the `evol` command.
