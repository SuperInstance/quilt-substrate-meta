/*
 * test_evolution.c — Tests for the evolution layer.
 *
 * The evolution layer lets the substrate add new messages at
 * runtime by composing the 5 primitives. The tests verify
 * that:
 *   - The built-in derivations (CALL, GROUP, TICK_ALL) work.
 *   - User evolution functions are called.
 *   - The prover rejects invalid compositions.
 *   - The derived messages are accessible after registration.
 */

#include "evolution.h"
#include "derive.h"
#include "substrate.h"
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
/* Built-in derivation tests                                           */
/* ------------------------------------------------------------------ */

static void test_builtin_call(void) {
    cell_init(8);
    cell_register("arg", NULL, NULL);
    cell_register("target", NULL, NULL);

    quilt_message_t m = derive_call(cell_lookup("arg"), cell_lookup("target"));
    /* The CALL derivation is a 2-message composition. */
    ASSERT(m.arg.len == 2);
    ASSERT(m.arg.data[0] == QUILT_MSG_VIEW);
    ASSERT(m.arg.data[1] == QUILT_MSG_EFFECT);
    cell_shutdown();
}

static void test_builtin_group(void) {
    cell_init(8);
    cell_register("a", NULL, NULL);
    cell_register("b", NULL, NULL);

    quilt_message_t m = derive_group(cell_lookup("a"), cell_lookup("b"));
    ASSERT(m.arg.len == 3);
    cell_shutdown();
}

static void test_builtin_tick_all(void) {
    /* TICK_ALL ticks all cells. We set up 3 cells and verify
     * each has a clock > 0 after the call. */
    cell_init(8);
    cell_register("x", NULL, NULL);
    cell_register("y", NULL, NULL);
    cell_register("z", NULL, NULL);

    ASSERT(derive_tick_all() == QUILT_OK);

    char cn[QUILT_NAME_MAX];
    for (int i = 0; i < 3; i++) {
        const char *names[3] = {"x", "y", "z"};
        snprintf(cn, sizeof(cn), "_clock:%s", names[i]);
        quilt_cell_ref_t clock_ref = cell_lookup(cn);
        ASSERT(clock_ref != QUILT_CELL_NONE);
        const quilt_value_t *cv = cell_value(clock_ref);
        double t;
        memcpy(&t, cv->data, sizeof(double));
        ASSERT(t == 1.0);
    }
    cell_shutdown();
}

/* ------------------------------------------------------------------ */
/* User evolution function tests                                       */
/* ------------------------------------------------------------------ */

static uint32_t my_evolution(void *user, quilt_message_t *out,
                              uint32_t out_max) {
    (void)user; (void)out_max;
    /* Return one candidate: a TICK on cell "test_cell".
     * TICK is always valid (prover checks dt in [0,1]). */
    out[0] = msg_tick(cell_lookup("test_cell"), 0.5);
    return 1;
}

static void test_user_evolution(void) {
    /* Use substrate_init so evolution_init also runs. */
    substrate_init(8);
    cell_register("test_cell", NULL, NULL);

    ASSERT(evolution_register(my_evolution, NULL) == QUILT_OK);
    /* evolution_count is 3 (built-in) + 1 (user) = 4. */
    ASSERT(evolution_count() == 4);
    ASSERT(evolution_derived_count() >= 1);

    substrate_shutdown();
}

/* ------------------------------------------------------------------ */
/* Prover rejection tests                                              */
/* ------------------------------------------------------------------ */

static void test_prover_rejects_invalid(void) {
    cell_init(8);
    cell_register("c", NULL, NULL);

    /* Two consecutive EFFECTs on the same cell: should be
     * rejected by the prover (associativity law). */
    quilt_message_t msgs[2];
    msgs[0] = msg_effect(cell_lookup("c"));
    msgs[1] = msg_effect(cell_lookup("c"));
    ASSERT(prove_composition(msgs, 2) == QUILT_ERR_LAW_VIOLATION);

    /* TICK with dt > 1: should be rejected. */
    msgs[0] = msg_tick(cell_lookup("c"), 1.5);
    ASSERT(prove_composition(msgs, 1) == QUILT_ERR_LAW_VIOLATION);

    /* TICK with negative dt: should be rejected. */
    msgs[0] = msg_tick(cell_lookup("c"), -0.1);
    ASSERT(prove_composition(msgs, 1) == QUILT_ERR_LAW_VIOLATION);

    cell_shutdown();
}

static void test_prover_accepts_valid(void) {
    cell_init(8);
    cell_register("c", NULL, NULL);

    /* A simple valid composition: BIND then TICK. */
    quilt_value_t v = { .len = 1, .data = {0} };
    quilt_message_t msgs[2];
    msgs[0] = msg_bind(cell_lookup("c"), &v);
    msgs[1] = msg_tick(cell_lookup("c"), 0.1);
    ASSERT(prove_composition(msgs, 2) == QUILT_OK);

    cell_shutdown();
}

/* ------------------------------------------------------------------ */
/* main                                                                */
/* ------------------------------------------------------------------ */

int main(void) {
    test_builtin_call();
    test_builtin_group();
    test_builtin_tick_all();
    test_user_evolution();
    test_prover_rejects_invalid();
    test_prover_accepts_valid();
    printf("test_evolution: all tests passed\n");
    return 0;
}
