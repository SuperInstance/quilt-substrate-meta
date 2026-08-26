/*
 * apps/config.c — A versioned config system with rollback.
 *
 * Demonstrates: every BIND is journaled; opcodes_rollback(n) undoes
 * the last n messages. This gives you time-travel for free.
 *
 * Build: make apps/config
 * Run:   ./apps/config
 */

#include "substrate.h"
#include "opcodes.h"
#include <stdio.h>
#include <string.h>

/* Helper: BIND a string to a cell. */
static void bind_str(const char *name, const char *value) {
    quilt_value_t v = { .len = (uint32_t)strlen(value) };
    memcpy(v.data, value, v.len);
    substrate_bind(name, &v);
}

/* Helper: print a config triple. */
static void print_config(void) {
    const quilt_value_t *p = substrate_view("config:port");
    const quilt_value_t *h = substrate_view("config:host");
    const quilt_value_t *d = substrate_view("config:debug");
    printf("  port=");
    if (p && p->len > 0) printf("%.*s", (int)p->len, p->data);
    else                  printf("(nil)");
    printf("  host=");
    if (h && h->len > 0) printf("%.*s", (int)h->len, h->data);
    else                  printf("(nil)");
    printf("  debug=");
    if (d && d->len > 0) printf("%.*s", (int)d->len, d->data);
    else                  printf("(nil)");
    printf("\n");
}

int main(void) {
    substrate_init(1024);

    /* Register three config cells. */
    cell_register("config:port", NULL, NULL);
    cell_register("config:host", NULL, NULL);
    cell_register("config:debug", NULL, NULL);

    /* Simulate a sequence of config writes. */
    printf("applying 3 config writes...\n");
    bind_str("config:port", "8080");
    bind_str("config:host", "localhost");
    bind_str("config:debug", "true");
    printf("after apply:\n");
    print_config();

    /* Roll back all 3. */
    printf("\nrolling back 3 messages...\n");
    opcodes_rollback(3);
    printf("after rollback:\n");
    print_config();

    /* Apply 2 new values and a tick. */
    printf("\napplying 2 new writes + 1 tick...\n");
    bind_str("config:port", "9090");
    bind_str("config:host", "0.0.0.0");
    /* One TICK on config:port. */
    quilt_message_t t = msg_tick(cell_lookup("config:port"), 0.1);
    opcodes_apply(&t);
    printf("after 2 writes + 1 tick:\n");
    print_config();

    /* Roll back just the last 3 (1 tick + 2 BINDs). */
    printf("\nrolling back 3 more (1 tick + 2 BINDs)...\n");
    opcodes_rollback(3);
    printf("after rollback:\n");
    print_config();

    substrate_shutdown();
    return 0;
}
