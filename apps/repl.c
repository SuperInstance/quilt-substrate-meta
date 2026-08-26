/*
 * repl.c — The Cowboy's Campfire.
 *
 * ============================================================================
 *   A tiny interactive shell on top of the quilt-substrate-meta runtime.
 * ============================================================================
 *
 *  Metaphor
 *  --------
 *  The substrate is the prairie. The cells are the riders and the
 *  cattle scattered across it. The 5 opcodes (BIND, LINK, EFFECT,
 *  VIEW, TICK) are the only verbs a cell understands. This program
 *  is the cowboy's campfire: a small, portable, glowing spot where
 *  the cowboy sits, speaks the 5 verbs aloud, and watches the
 *  substrate respond.
 *
 *  Every command the cowboy types at the prompt is one of those 5
 *  verbs, prefixed by a name. The campfire translates the cowboy's
 *  English into substrate messages. The substrate does the work.
 *  The cowboy sees the result.
 *
 *  Goals of this file
 *  ------------------
 *  1. Demonstrate the substrate's runtime API end-to-end.
 *  2. Be readable top-to-bottom by a coding agent in one sitting.
 *  3. Stay under ~300 lines. Every function commented.
 *
 *  Build
 *  -----
 *      make repl
 *
 *  The make rule compiles repl.c against libquilt.a (the substrate's
 *  static library) and links them into a single binary called `repl`.
 *  See ../Makefile for the exact incantation.
 *
 *  Commands
 *  --------
 *      bind  <cell> <text>     -> BIND: set the value of <cell> to <text>.
 *      link  <a> <b> <rel>     -> LINK: record that <a> is related to <b> by <rel>.
 *      effe  <cell>            -> EFFECT: run the cell's forward function.
 *      view  <cell>            -> VIEW: print the cell's current value.
 *      tick  <cell> <delta>    -> TICK: advance the cell's clock by <delta> (0..1).
 *      evol  <name> <spec>     -> EVOLVE: register a derived message.
 *                                <spec> is a comma-separated list of single
 *                                letters drawn from {B,E,L,T,V}:
 *                                  B = BIND, E = EFFECT, L = LINK, T = TICK, V = VIEW.
 *                                Example: "evol my_op B,E,T" registers a
 *                                derived opcode named "my_op" that is the
 *                                composition (BIND; EFFECT; TICK).
 *      list                    -> LIST: print every registered cell.
 *      maxim                   -> MAXIM: print the cowboy's maxim.
 *      help                    -> HELP: print this command summary.
 *      quit                    -> QUIT: tear down the substrate and exit.
 *
 *  Note on the 5-letter commands
 *  -----------------------------
 *  The substrate has exactly 5 opcodes, and each command above
 *  is exactly 5 characters long (with the leading tab stripped).
 *  This is a stylistic choice: the cowboy speaks the substrate's
 *  alphabet, one 5-letter word at a time.
 * ============================================================================
 */

#include "substrate.h"
#include "cell.h"
#include "opcodes.h"
#include "derive.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdbool.h>

/* ---------------------------------------------------------------------- */
/* Configuration                                                          */
/* ---------------------------------------------------------------------- */

/* How many cells the substrate will hold. 16 is plenty for a campfire
 * demo: 3 pre-registered cells (alpha, beta, gamma) + a handful the
 * user creates at the prompt. The substrate's default is 4096; we use
 * a smaller number so the LIST command output is short and readable. */
#define REPL_CELL_CAPACITY 16

/* How many characters of user input we read per line. 512 is enough
 * for a comfortable REPL session without overflowing the stack. */
#define REPL_LINE_MAX 512

/* Maximum length of a "pretty-printed" cell value. The substrate
 * allows up to QUILT_VALUE_MAX (64 KiB) per cell. The campfire only
 * shows the first REPL_VALUE_PRINT_MAX bytes so a noisy cell doesn't
 * scroll the screen off. */
#define REPL_VALUE_PRINT_MAX 80

/* ---------------------------------------------------------------------- */
/* Pretty-printing helpers                                               */
/* ---------------------------------------------------------------------- */

/*
 * pp_value — print a quilt_value_t as a quoted, truncated string.
 *
 * The cell value is a raw byte buffer of length `len`. The campfire
 * shows it like a debugger would: with a length, a hex-escape for
 * non-printable bytes, and an ellipsis if we truncated.
 *
 * The buffer is owned by the substrate; we read it but never free it.
 */
static void pp_value(const quilt_value_t *v) {
    if (!v) { printf("(no value)"); return; }
    printf("[len=%u] \"", (unsigned)v->len);
    uint32_t n = v->len;
    if (n > REPL_VALUE_PRINT_MAX) n = REPL_VALUE_PRINT_MAX;
    for (uint32_t i = 0; i < n; i++) {
        unsigned char c = v->data[i];
        if (c == '"' || c == '\\') { putchar('\\'); putchar(c); }
        else if (isprint(c)) putchar(c);
        else printf("\\x%02x", c);
    }
    if (v->len > REPL_VALUE_PRINT_MAX) printf("...");
    printf("\"");
}

/*
 * pp_err — translate a substrate error code into a one-line message.
 *
 * The substrate returns small negative integers. The campfire's
 * policy is: any error gets a one-line complaint, not a stack trace.
 * The cowboy wants to know what went wrong, not where in the C
 * runtime it happened.
 */
static void pp_err(quilt_err_t e) {
    switch (e) {
        case QUILT_OK:                  printf("ok"); break;
        case QUILT_ERR_NAME_TOO_LONG:   printf("name too long"); break;
        case QUILT_ERR_VALUE_TOO_LARGE: printf("value too large"); break;
        case QUILT_ERR_NOT_FOUND:       printf("cell not found"); break;
        case QUILT_ERR_ALREADY_EXISTS:  printf("cell already exists"); break;
        case QUILT_ERR_FULL:            printf("substrate is full"); break;
        case QUILT_ERR_INVALID_ARG:     printf("invalid argument"); break;
        case QUILT_ERR_LAW_VIOLATION:   printf("algebraic law violated"); break;
        case QUILT_ERR_IO:              printf("I/O error"); break;
        case QUILT_ERR_INTERNAL:        printf("internal error"); break;
        default:                        printf("unknown error (%d)", (int)e); break;
    }
}

/* ---------------------------------------------------------------------- */
/* Pre-registration                                                      */
/* ---------------------------------------------------------------------- */

/*
 * pre_register_three — create alpha, beta, gamma with values 0, 100, 200.
 *
 * The prompt asks for 3 cells. Each gets a small integer-encoded value
 * (the bytes "0", "100", "200") so that a `view` command shows something
 * meaningful right out of the gate. The cell identity is NULL — these
 * are pure-value cells, with no forward/inverse function — so EFFECT
 * on them is a no-op (the substrate treats NULL identity as the
 * identity function).
 *
 * If registration fails (e.g. capacity exhausted) we report it but keep
 * going; the campfire is forgiving.
 */
static void pre_register_three(void) {
    static const struct { const char *name; const char *val; } seed[] = {
        { "alpha", "0"   },
        { "beta",  "100" },
        { "gamma", "200" }
    };
    for (size_t i = 0; i < sizeof(seed)/sizeof(seed[0]); i++) {
        quilt_value_t v;
        size_t n = strlen(seed[i].val);
        if (n > QUILT_VALUE_MAX) n = QUILT_VALUE_MAX;
        memcpy(v.data, seed[i].val, n);
        v.len = (uint32_t)n;
        quilt_cell_ref_t ref = cell_register(seed[i].name, &v, NULL);
        if (ref == QUILT_CELL_NONE) {
            printf("pre-register: failed to create \"%s\"\n", seed[i].name);
        } else {
            printf("pre-register: %s = ", seed[i].name);
            pp_value(&v);
            printf("\n");
        }
    }
}

/* ---------------------------------------------------------------------- */
/* String parsing helpers                                                */
/* ---------------------------------------------------------------------- */

/*
 * next_token — split a line on whitespace, in place.
 *
 * The REPL reads a line with fgets() and then walks it with this
 * helper. Each call returns the next whitespace-delimited token and
 * advances the pointer. The returned token is the substring *within
 * the original line*; we never copy, so the lifetime is tied to the
 * caller's buffer.
 *
 * @param pp  Pointer to a char*; advanced past the token on return.
 * @return    Pointer to the token, or NULL when the line is exhausted.
 */
static char *next_token(char **pp) {
    if (!pp || !*pp) return NULL;
    char *p = *pp;
    /* Skip leading whitespace. */
    while (*p && isspace((unsigned char)*p)) p++;
    if (!*p) { *pp = p; return NULL; }
    char *start = p;
    /* Walk to the next whitespace or end. */
    while (*p && !isspace((unsigned char)*p)) p++;
    if (*p) { *p = '\0'; p++; }
    *pp = p;
    return start;
}

/*
 * str_to_double — atof wrapper that reports parse failure.
 *
 * Used by the "tick" command. The substrate expects a delta in [0,1],
 * but we don't validate the range here; the substrate's TICK
 * implementation does that. We just need a number.
 */
static bool str_to_double(const char *s, double *out) {
    if (!s || !*s) return false;
    char *end = NULL;
    double d = strtod(s, &end);
    if (end == s) return false;        /* no digits consumed */
    *out = d;
    return true;
}

/* ---------------------------------------------------------------------- */
/* Per-command handlers                                                  */
/* ---------------------------------------------------------------------- */

/*
 * cmd_bind — handle "bind <cell> <text>".
 *
 * The remainder of the line (after the cell name) is the value.
 * We allow values with spaces by rejoining the leftover tokens.
 */
static void cmd_bind(char *rest) {
    char *line = rest;
    char *name = next_token(&line);
    if (!name) { printf("bind: missing <cell>\n"); return; }
    /* Everything left in `line` is the value, including spaces. */
    /* Skip any leading whitespace next_token would, then take it raw. */
    while (*line && isspace((unsigned char)*line)) line++;
    if (!*line) { printf("bind: missing <text>\n"); return; }

    quilt_value_t v;
    size_t n = strlen(line);
    if (n > QUILT_VALUE_MAX) {
        printf("bind: value too large (%zu bytes, max %d)\n", n, QUILT_VALUE_MAX);
        return;
    }
    memcpy(v.data, line, n);
    v.len = (uint32_t)n;

    quilt_err_t e = substrate_bind(name, &v);
    printf("bind %s -> ", name);
    if (e == QUILT_OK) pp_value(&v);
    else               pp_err(e);
    printf("\n");
}

/*
 * cmd_link — handle "link <a> <b> <relation>".
 *
 * LINK records a relation between two cells. We require both cell
 * names and a relation label. The relation can contain no spaces
 * (next_token splits on whitespace).
 */
static void cmd_link(char *rest) {
    char *line = rest;
    char *a = next_token(&line);
    char *b = next_token(&line);
    char *rel = next_token(&line);
    if (!a || !b || !rel) {
        printf("link: usage: link <a> <b> <relation>\n");
        return;
    }
    quilt_err_t e = substrate_link(a, b, rel);
    printf("link %s --%s--> %s : ", a, rel, b);
    pp_err(e); printf("\n");
}

/*
 * cmd_effect — handle "effe <cell>".
 *
 * EFFECT runs the cell's forward function. The cell's identity is
 * set at registration time; for the three pre-registered cells it's
 * NULL, so EFFECT is a no-op. The substrate's view of NULL identity
 * is "the identity function" — the value is unchanged. We still send
 * the message so the journal records the attempt.
 */
static void cmd_effect(char *rest) {
    char *line = rest;
    char *name = next_token(&line);
    if (!name) { printf("effe: missing <cell>\n"); return; }

    quilt_cell_ref_t ref = cell_lookup(name);
    if (ref == QUILT_CELL_NONE) { printf("effe: cell \"%s\" not found\n", name); return; }
    quilt_message_t m = msg_effect(ref);
    quilt_err_t e = substrate_send(name, &m);
    printf("effe %s : ", name);
    pp_err(e); printf("\n");
}

/*
 * cmd_view — handle "view <cell>".
 *
 * VIEW reads the cell's value and prints it. The substrate's view()
 * returns a borrowed pointer; we read it via pp_value and never free.
 */
static void cmd_view(char *rest) {
    char *line = rest;
    char *name = next_token(&line);
    if (!name) { printf("view: missing <cell>\n"); return; }

    const quilt_value_t *v = substrate_view(name);
    if (!v) { printf("view: cell \"%s\" not found\n", name); return; }
    printf("%s = ", name);
    pp_value(v);
    printf("\n");
}

/*
 * cmd_tick — handle "tick <cell> <delta>".
 *
 * TICK advances a cell's clock by `delta` seconds (interpreted as a
 * double in [0,1] by the substrate). We construct a TICK message and
 * dispatch via substrate_send.
 */
static void cmd_tick(char *rest) {
    char *line = rest;
    char *name = next_token(&line);
    char *ds   = next_token(&line);
    if (!name || !ds) { printf("tick: usage: tick <cell> <delta>\n"); return; }
    double dt;
    if (!str_to_double(ds, &dt)) {
        printf("tick: \"%s\" is not a number\n", ds);
        return;
    }
    quilt_cell_ref_t ref = cell_lookup(name);
    if (ref == QUILT_CELL_NONE) { printf("tick: cell \"%s\" not found\n", name); return; }
    quilt_message_t m = msg_tick(ref, dt);
    quilt_err_t e = substrate_send(name, &m);
    printf("tick %s += %g : ", name, dt);
    pp_err(e); printf("\n");
}

/*
 * spec_letter_to_opcode — translate a spec character to a message type.
 *
 * The campfire accepts single letters (B/E/L/T/V) as shorthand for
 * the 5 primitives. This is friendlier than typing the full enum
 * names; a cowboy who has read docs/MATHEMATICS.md will recognize
 * the letters.
 */
static bool spec_letter_to_opcode(char c, quilt_msg_type_t *out) {
    switch (c) {
        case 'B': case 'b': *out = QUILT_MSG_BIND;   return true;
        case 'L': case 'l': *out = QUILT_MSG_LINK;   return true;
        case 'E': case 'e': *out = QUILT_MSG_EFFECT; return true;
        case 'V': case 'v': *out = QUILT_MSG_VIEW;   return true;
        case 'T': case 't': *out = QUILT_MSG_TICK;   return true;
        default: return false;
    }
}

/*
 * cmd_evolve — handle "evol <name> <spec>".
 *
 * This is the self-evolving demo. The user supplies a spec like
 * "B,E,T" — a comma-separated list of single letters. We translate
 * the spec to a byte array of message-type enums and call
 * derive_register(). The substrate will:
 *   1. Run the spec through the algebraic-law prover.
 *   2. If the spec passes, create a cell named <name> that holds
 *      the synthesized composition.
 *   3. If the spec fails, return QUILT_ERR_LAW_VIOLATION.
 *
 * The new cell is now part of the substrate. The user can `view`
 * it to see what was synthesized, and `bind` to it to set its
 * value before invoking.
 */
static void cmd_evolve(char *rest) {
    char *line = rest;
    char *name = next_token(&line);
    char *spec = next_token(&line);
    if (!name || !spec) {
        printf("evol: usage: evol <name> <spec>   (spec e.g. B,E,T)\n");
        return;
    }

    /* Parse the comma-separated spec into a byte array. We cap at
     * QUILT_MSG_COUNT * 2 (worst case: "B,B,B,...") just to be safe;
     * in practice specs are 1-5 tokens long. */
    uint8_t bytes[QUILT_MSG_COUNT * 2];
    uint32_t blen = 0;
    char *cursor = spec;
    while (*cursor && blen < sizeof(bytes)) {
        /* Skip non-letters (commas, spaces). */
        while (*cursor && !isalpha((unsigned char)*cursor)) cursor++;
        if (!*cursor) break;
        quilt_msg_type_t op;
        if (!spec_letter_to_opcode(*cursor, &op)) {
            printf("evol: unknown spec letter '%c' (use B,E,L,T,V)\n", *cursor);
            return;
        }
        bytes[blen++] = (uint8_t)op;
        cursor++;
    }
    if (blen == 0) {
        printf("evol: empty spec\n");
        return;
    }

    quilt_err_t e = derive_register(name, bytes, blen);
    printf("evol %s <- [", name);
    for (uint32_t i = 0; i < blen; i++) {
        printf("%s%s", i ? "," : "", quilt_msg_type_name[bytes[i]]);
    }
    printf("] : ");
    pp_err(e); printf("\n");
    if (e == QUILT_OK) {
        printf("  (new opcode registered; try: bind %s hello ; view %s)\n",
               name, name);
    }
}

/*
 * cmd_list — print every registered cell.
 *
 * The substrate exposes cell_count() and the internal "by slot"
 * accessors. We walk slots 0..capacity-1 and print whichever are
 * occupied. This is more thorough than iterating via the public
 * cell_iterate() and is what the cowboy wants to see.
 */
static void cmd_list(void) {
    uint32_t cap = cell_capacity_internal();
    uint32_t n   = cell_count();
    printf("%u cell(s) registered (capacity %u):\n", n, cap);
    for (uint32_t i = 0; i < cap; i++) {
        const char *nm = cell_name_internal(i);
        if (!nm) continue;
        const quilt_value_t *v = cell_value_internal(i);
        printf("  [%u] %-20s = ", i, nm);
        pp_value(v);
        printf("\n");
    }
}

/*
 * cmd_maxim — print the cowboy's maxim.
 *
 * The substrate ships a one-sentence summary of itself. The cowboy
 * can print it at startup as a kind of "blessing" for the program.
 * Here we also print it on demand.
 */
static void cmd_maxim(void) {
    printf("the cowboy's maxim:\n  %s\n", substrate_maxim());
}

/*
 * cmd_help — print the command summary.
 */
static void cmd_help(void) {
    printf("campfire commands (5 letters each, where possible):\n"
           "  bind  <cell> <text>     BIND: set the value of <cell>\n"
           "  link  <a> <b> <rel>     LINK: record a relation a --rel--> b\n"
           "  effe  <cell>            EFFECT: run the cell's forward function\n"
           "  view  <cell>            VIEW: print the cell's current value\n"
           "  tick  <cell> <delta>    TICK: advance the cell's clock\n"
           "  evol  <name> <spec>     EVOLVE: register a derived opcode\n"
           "                           (spec is a comma list of B,E,L,T,V)\n"
           "  list                    LIST: print every registered cell\n"
           "  maxim                   MAXIM: print the cowboy's maxim\n"
           "  help                    HELP: print this message\n"
           "  quit                    QUIT: tear down and exit\n");
}

/* ---------------------------------------------------------------------- */
/* The main loop                                                         */
/* ---------------------------------------------------------------------- */

/*
 * repl_loop — read commands, dispatch them, repeat.
 *
 * The loop is intentionally a flat `if/else` chain rather than a
 * table of function pointers. The campfire is small; the readability
 * of a linear chain beats the cleverness of a jump table.
 *
 * The loop ends when:
 *   1. The user types "quit".
 *   2. fgets() returns NULL (EOF on stdin).
 *   3. An unrecoverable error occurs (we just keep going; the
 *      substrate is forgiving).
 */
static void repl_loop(void) {
    char line[REPL_LINE_MAX];
    for (;;) {
        printf("campfire> ");
        fflush(stdout);
        if (!fgets(line, sizeof(line), stdin)) {
            /* EOF: graceful exit, like quit. */
            printf("\n");
            return;
        }
        /* Strip trailing newline. fgets keeps it. */
        size_t L = strlen(line);
        if (L && line[L-1] == '\n') line[--L] = '\0';

        /* Tokenize: first token is the command, the rest is arguments. */
        char *cursor = line;
        char *cmd = next_token(&cursor);
        if (!cmd) continue;            /* blank line: print another prompt */

        if      (strcmp(cmd, "quit") == 0) return;
        else if (strcmp(cmd, "help") == 0) cmd_help();
        else if (strcmp(cmd, "list") == 0) cmd_list();
        else if (strcmp(cmd, "maxim")== 0) cmd_maxim();
        else if (strcmp(cmd, "bind") == 0) cmd_bind(cursor);
        else if (strcmp(cmd, "link") == 0) cmd_link(cursor);
        else if (strcmp(cmd, "effe") == 0) cmd_effect(cursor);
        else if (strcmp(cmd, "view") == 0) cmd_view(cursor);
        else if (strcmp(cmd, "tick") == 0) cmd_tick(cursor);
        else if (strcmp(cmd, "evol") == 0) cmd_evolve(cursor);
        else printf("unknown command: \"%s\"  (try: help)\n", cmd);
    }
}

/*
 * main — boot the substrate, light the campfire, loop, tear down.
 *
 * This is the entry point. It is intentionally short; the heavy
 * lifting is in the helpers above.
 */
int main(void) {
    /* Print the maxim once at boot. The cowboy likes a blessing. */
    printf("=== cowboy's campfire ===\n");
    cmd_maxim();
    printf("\n");

    /* Boot the substrate. 16 cells is plenty for a campfire demo. */
    if (substrate_init(REPL_CELL_CAPACITY) != QUILT_OK) {
        fprintf(stderr, "substrate_init failed\n");
        return 1;
    }

    /* Enable runtime warnings so we see things like "EFFECT on a
     * no-op cell" — useful when learning the substrate. */
    substrate_debug_warnings(1);

    /* Pre-register alpha, beta, gamma. */
    pre_register_three();
    printf("\n(type 'help' for commands, 'quit' to leave)\n\n");

    /* The main loop. Returns when the cowboy rides off. */
    repl_loop();

    /* Teardown. substrate_shutdown() frees all cells, clears the
     * journal, and unregisters all evolution functions. */
    substrate_shutdown();
    printf("campfire out.\n");
    return 0;
}
