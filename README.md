# quilt-substrate-meta — The Self-Evolving Substrate

> *The unit of foundation is not the opcode. The unit of foundation is the cell.*
> *The 5 opcodes are the 5 messages a cell can receive. The cell is the only*
> *primitive. Everything else is composition. Composition is closed. Closure*
> *is evolution. Evolution is the cowboy.*

This is the meta-version of the polyformalism substrate. It takes the 5
opcodes to their mathematical root and proves why 5 is *both necessary and
sufficient* — then builds a runtime that hosts applications which can
**modify their own opcodes** without leaving the substrate.

The thesis: applications should not just use the substrate. They should be
able to **add new opcodes** by composing the existing 5, and the substrate
should help them do it. This is "self-evolving" — not in the runaway-AI
sense, but in the sense that the system discovers new primitives the way
Lisp macros discover new syntax.

## Contents

- **[docs/MATHEMATICS.md](docs/MATHEMATICS.md)** — The formal math. Why 5.
  What "cell" means as a monad. Why the 5 opcodes are the Kleene
  closure of one primitive. Why the substrate is Turing-complete. Why
  the 5 opcodes can be composed into N opcodes without leaving the
  substrate.
- **[docs/GLOSSARY.md](docs/GLOSSARY.md)** — Every term a coding agent
  needs to know to read this repo. Cross-references to where each term
  is used in code.
- **[docs/CODING-AGENT-GUIDE.md](docs/CODING-AGENT-GUIDE.md)** — How a
  coding agent can pick up *any* file in this repo and understand its
  relationship to the rest. The map of the codebase as a graph.
- **[include/substrate.h](include/substrate.h)** — The C99 public API.
  Every function has a comment that references the math.
- **[include/opcodes.h](include/opcodes.h)** — The 5 opcodes as
  first-class values. *You can pass them around. You can compose them.
  You can ask the substrate to derive a 6th one for you.*
- **[include/cell.h](include/cell.h)** — The cell primitive. The only
  state in the system. Everything else is a function on cells.
- **[include/evolution.h](include/evolution.h)** — The "self-evolving"
  API. Applications can register an opcode synthesizer; the substrate
  calls it at tick time and accepts any new opcodes that satisfy the
  law (idempotence, well-founded ordering, and the trifecta).
- **[src/substrate.c](src/substrate.c)** — The runtime. ~600 lines of
  pedagogical C. Every line commented.
- **[src/opcodes.c](src/opcodes.c)** — The 5 opcodes. Each is ~30
  lines. The comments explain the algebraic law each opcode enforces.
- **[src/cell.c](src/cell.c)** — The cell primitive. ~200 lines.
- **[src/evolution.c](src/evolution.c)** — The self-evolving machinery.
  ~400 lines. Includes a worked example: an application that asks
  for a 6th opcode (CALL = invoke another cell with arguments) and
  the substrate that synthesizes it from the 5 primitives.
- **[src/derive.c](src/derive.c)** — The opcode synthesizer. Given a
  desired behavior, derive the composition of the 5 primitives that
  implements it. Proof in comments.
- **[tests/](tests/)** — 50+ tests. Each test references the math
  it tests. Each test failure includes a 200-word explanation of
  what the failure means in substrate-theoretic terms.

## The cowboy's maxim (extended)

> The unit of architectural foundation is the cell, not the opcode.
> The 5 opcodes are the 5 messages a cell can receive.
> The messages are closed under composition.
> Composition is evolution.
> The cowboy is the composer.
> The composer writes the opcodes.
> The opcodes write the cells.
> The cells write the cowboy.
> The cowboy is the closure of the loop.

## Reading order for a new coding agent

1. Read [docs/GLOSSARY.md](docs/GLOSSARY.md) — 5 minutes
2. Read [docs/MATHEMATICS.md](docs/MATHEMATICS.md) — 20 minutes
3. Read [include/cell.h](include/cell.h) — 5 minutes
4. Read [src/cell.c](src/cell.c) — 10 minutes
5. Read [include/opcodes.h](include/opcodes.h) — 5 minutes
6. Read [src/opcodes.c](src/opcodes.c) — 15 minutes
7. Read [docs/CODING-AGENT-GUIDE.md](docs/CODING-AGENT-GUIDE.md) — 10 minutes
8. Read [include/evolution.h](include/evolution.h) + [src/evolution.c](src/evolution.c) — 30 minutes
9. Now you can read any file in the repo and understand its role in
   the larger system. The graph is small enough (5 opcodes × 1
   cell × 1 evolution loop) to hold in your head.

## Tests

```bash
make test    # runs all 50+ tests
make prove   # runs the algebraic-law prover (10+ tests that
             # verify the substrate obeys its own laws)
```

## License

Public domain. The substrate wants to be free.
