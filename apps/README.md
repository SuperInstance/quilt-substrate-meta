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

---

## The five engineer-guide applications

These five applications walk through the substrate's capabilities, from
trivial to advanced. They correspond to the five "App N" sections in the
top-level [README.md](../README.md). Each one is short, self-contained,
and exercises a different feature of the substrate.

| App | Lines | What it shows |
|---|---|---|
| [`kv.c`](#kv--the-substrate-as-storage) | ~30 | The substrate as a key-value store. `BIND` = set, `VIEW` = get. |
| [`bus.c`](#bus--the-substrate-as-messaging) | ~50 | A pub/sub message bus. `LINK` = subscribe, `BIND` + `EFFECT` = publish. |
| [`config.c`](#config--the-substrate-as-time-travel) | ~70 | Versioned config with `opcodes_rollback()`. Time-travel for free. |
| [`sixth.c`](#sixth--the-substrate-as-a-language) | ~50 | Synthesizing a 6th opcode from the 5 primitives. The prover accepts or rejects. |
| [`plugins.c`](#plugins--the-substrate-as-a-host) | ~50 | A self-evolving plugin registry. Evolution functions at boot. |

### Building all five

```bash
make apps      # builds all 5 apps
make apps-test # runs all 5 to verify they work
```

### `kv` — the substrate as storage

The minimum useful app: a REPL that reads `set KEY VALUE` and `get KEY`
from stdin and uses the substrate as the backing store.

```bash
$ ./apps/kv
substrate-kv: type 'set KEY VALUE' or 'get KEY' or 'quit'
> set foo bar
ok
> get foo
bar
> set greeting hello, world
ok
> get greeting
hello, world
> quit
```

The substrate handles the hash table, name uniqueness, and storage. The
application just translates commands. 30 lines, no framework.

### `bus` — the substrate as messaging

A topic is a cell. A subscriber is a cell with an identity whose forward
function prints. `LINK` records the subscription. Publishing is a `BIND`
on the topic followed by an `EFFECT` on each subscriber.

```bash
$ ./apps/bus
subscribed: subscriber1, subscriber2 -> topic:news
published: breaking: market opens
[sub] breaking: market opens
[sub] breaking: market opens
published: alert: storm warning
[sub] alert: storm warning
[sub] alert: storm warning
published: info: all clear
[sub] info: all clear
[sub] info: all clear
```

The pattern generalizes: a cell-graph of topics and subscribers; the
substrate's `LINK` records the topology; messages propagate via `EFFECT`.

### `config` — the substrate as time-travel

Every `BIND` is journaled. `opcodes_rollback(n)` undoes the last `n`
messages. The application uses this to implement config versioning:
apply some writes, see the state, roll back, see the previous state.

```bash
$ ./apps/config
applying 3 config writes...
after apply:
  port=8080  host=localhost  debug=true

rolling back 3 messages...
after rollback:
  port=nil  host=nil  debug=nil

applying 2 new writes + 1 tick...
after 2 writes + 1 tick:
  port=9090  host=0.0.0.0  debug=nil

rolling back 3 more (1 tick + 2 BINDs)...
after rollback:
  port=nil  host=nil  debug=nil
```

This is the *inverse* half of the inversive monoid. The substrate gives
you transactions for free: a transaction is "save the journal size, do
work, roll back on abort."

### `sixth` — the substrate as a language

The substrate has 5 opcodes. The substrate can also derive a 6th. You
give it a spec (a sequence of message-type bytes) and a name, and it
produces a composition that the prover verifies. The composition is now
a new message in the message set.

```bash
$ ./apps/sixth
derived opcode 'do_it' = BIND + EFFECT + TICK
prover: ACCEPTED
apply: OK

attempting to derive a BAD opcode (E,E) — should be rejected:
derive result: REJECTED by prover

attempting to derive a BAD opcode (T with dt=1.5):
prover: REJECTED
```

This is **self-evolution**: the substrate can grow without leaving its
algebraic foundations. The cowboy writes the spec; the substrate checks
the spec; if the spec is valid, the spec becomes a new opcode.

### `plugins` — the substrate as a host

The substrate's evolution API lets you register *evolution functions*.
Each function returns a list of candidate compositions; the substrate
accepts the ones that pass the prover.

```bash
$ ./apps/plugins
before plugins: 3 built-in derivation functions registered
  - derive_call: VIEW + EFFECT (2 messages)
  - derive_group: BIND + LINK + EFFECT (3 messages)
  - derive_tick_all: TICK (1 message)

after plugins: 6 evolution functions total
derived opcodes: 6

calling evolution_reset()...
derived opcodes after reset: 0

calling evolution_tick() to re-run...
derived opcodes after tick: 6
```

This is the "plugin" pattern in its purest form: plugins are C functions
that register at boot, the substrate validates them, and the rest of the
system uses them. In a real deployment, plugins would be `.so` files
loaded at runtime.

---

## Where to go from here

- The substrate is a **library**. To use it in your own project, link
  against `libquilt.a` and `#include "substrate.h"`.
- The substrate is **embeddable**. Run multiple substrate instances in
  one process (one per thread) and link them at the application level.
- The substrate is **portable**. C99, no dependencies, runs on anything
  with a C compiler — from a $2 ESP32 chip to a Cloudflare Worker.
- The substrate is **extensible**. Use `evolution_register` to add new
  opcodes at boot. Use `derive_register` to add new opcodes from specs
  at runtime. Use `opcodes_apply_composition` to apply sequences of
  messages as a single operation.

For a tour of the substrate's internals, see
[docs/CODING-AGENT-GUIDE.md](../docs/CODING-AGENT-GUIDE.md).
For the math, see [docs/MATHEMATICS.md](../docs/MATHEMATICS.md).
For the philosophy, see [docs/INTRO.md](../docs/INTRO.md).
