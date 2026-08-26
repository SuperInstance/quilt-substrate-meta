/*
 * test_prove.c — Tests for the algebraic-law prover.
 *
 * The prover is the substrate's safety net. Every composition
 * that the substrate applies must pass the prover. The tests
 * verify that the prover correctly accepts valid compositions
 * and rejects invalid ones.
 */

#include "prove.h"
#include "opcodes.h"
#include "cell.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ASSERT(cond) do { \
    if (!(cond)) { \
        fprintf(stderr, "FAIL: %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        exit(1); \
    } \
} while (0)

/* ------------------------------------------------------------------ */
/* BIND idempotence (Law 1)                                            */
/* ------------------------------------------------------------------ */

static void test_bind_idempotence(void) {
    cell_init(8);
    cell_register("a", NULL, NULL);

    /* Two BINDs of the same value: should pass. */
    quilt_value_t v = { .len = 1, .data = {5} };
    quilt_message_t msgs[2];
    msgs[0] = msg_bind(cell_lookup("a"), &v);
    msgs[1] = msg_bind(cell_lookup("a"), &v);
    ASSERT(prove_composition(msgs, 2) == QUILT_OK);

    cell_shutdown();
}

/* ------------------------------------------------------------------ */
/* EFFECT associativity (Law 3)                                        */
/* ------------------------------------------------------------------ */

static void test_effect_associativity_rejected(void) {
    cell_init(8);
    cell_register("e", NULL, NULL);

    /* Two consecutive EFFECTs: should fail. */
    quilt_message_t msgs[2];
    msgs[0] = msg_effect(cell_lookup("e"));
    msgs[1] = msg_effect(cell_lookup("e"));
    ASSERT(prove_composition(msgs, 2) == QUILT_ERR_LAW_VIOLATION);

    cell_shutdown();
}

/* ------------------------------------------------------------------ */
/* VIEW purity (Law 4)                                                 */
/* ------------------------------------------------------------------ */

static void test_view_purity(void) {
    cell_init(8);
    cell_register("p", NULL, NULL);

    /* VIEW is always pure. Any number of VIEWs should pass. */
    quilt_message_t msgs[10];
    for (int i = 0; i < 10; i++) {
        msgs[i] = msg_view(cell_lookup("p"), NULL);
    }
    ASSERT(prove_composition(msgs, 10) == QUILT_OK);

    cell_shutdown();
}

/* ------------------------------------------------------------------ */
/* TICK monotonicity (Law 5)                                           */
/* ------------------------------------------------------------------ */

static void test_tick_monotonicity(void) {
    cell_init(8);
    cell_register("t", NULL, NULL);

    /* Multiple TICKs summing to <= 1.0: should pass. */
    quilt_message_t msgs[4];
    msgs[0] = msg_tick(cell_lookup("t"), 0.2);
    msgs[1] = msg_tick(cell_lookup("t"), 0.3);
    msgs[2] = msg_tick(cell_lookup("t"), 0.4);
    msgs[3] = msg_tick(cell_lookup("t"), 0.1);
    ASSERT(prove_composition(msgs, 4) == QUILT_OK);

    /* Multiple TICKs summing to > 1.0: should fail. */
    msgs[0] = msg_tick(cell_lookup("t"), 0.6);
    msgs[1] = msg_tick(cell_lookup("t"), 0.6);
    ASSERT(prove_composition(msgs, 2) == QUILT_ERR_LAW_VIOLATION);

    cell_shutdown();
}

/* ------------------------------------------------------------------ */
/* Mixed composition                                                   */
/* ------------------------------------------------------------------ */

static void test_mixed(void) {
    cell_init(8);
    cell_register("m", NULL, NULL);
    cell_register("n", NULL, NULL);

    /* A complex composition: BIND, LINK, VIEW, EFFECT, TICK. */
    quilt_value_t v = { .len = 1, .data = {0} };
    quilt_message_t msgs[5];
    msgs[0] = msg_bind(cell_lookup("m"), &v);
    msgs[1] = msg_link(cell_lookup("m"), cell_lookup("n"), "x");
    msgs[2] = msg_view(cell_lookup("m"), NULL);
    msgs[3] = msg_effect(cell_lookup("m"));
    msgs[4] = msg_tick(cell_lookup("m"), 0.5);
    ASSERT(prove_composition(msgs, 5) == QUILT_OK);

    cell_shutdown();
}

/* ------------------------------------------------------------------ */
/* main                                                                */
/* ------------------------------------------------------------------ */

int main(void) {
    test_bind_idempotence();
    test_effect_associativity_rejected();
    test_view_purity();
    test_tick_monotonicity();
    test_mixed();
    printf("test_prove: all tests passed\n");
    return 0;
}
