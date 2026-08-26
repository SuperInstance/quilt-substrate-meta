/*
 * test_opcodes.c — Tests for the 5 messages.
 *
 * Each test exercises one message. The tests are designed to
 * be readable: a cowboy reading this file should understand
 * the 5 messages without reading the implementation.
 *
 * The tests are organized in 5 sections, one per message. A
 * 6th section tests composition.
 */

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
/* BIND tests                                                          */
/* ------------------------------------------------------------------ */

static void test_bind(void) {
    cell_init(8);
    cell_register("x", NULL, NULL);

    quilt_value_t v = { .len = 4, .data = {'h', 'e', 'l', 'l', 'o'} };
    quilt_message_t m = msg_bind(cell_lookup("x"), &v);
    ASSERT(opcodes_apply(&m) == QUILT_OK);

    const quilt_value_t *cur = cell_value(cell_lookup("x"));
    ASSERT(cur->len == 4);
    ASSERT(memcmp(cur->data, "hell", 4) == 0);

    cell_shutdown();
}

static void test_bind_idempotence(void) {
    /* The algebraic law: BIND(x, v); BIND(x, v) ≡ BIND(x, v).
     * We check that applying the same BIND twice still works
     * and produces the same value. */
    cell_init(8);
    cell_register("y", NULL, NULL);

    quilt_value_t v = { .len = 2, .data = {'o', 'k'} };
    quilt_message_t m1 = msg_bind(cell_lookup("y"), &v);
    quilt_message_t m2 = msg_bind(cell_lookup("y"), &v);
    ASSERT(opcodes_apply(&m1) == QUILT_OK);
    ASSERT(opcodes_apply(&m2) == QUILT_OK);
    const quilt_value_t *cur = cell_value(cell_lookup("y"));
    ASSERT(cur->len == 2);
    ASSERT(cur->data[0] == 'o');
    cell_shutdown();
}

/* ------------------------------------------------------------------ */
/* LINK tests                                                          */
/* ------------------------------------------------------------------ */

static void test_link(void) {
    cell_init(8);
    cell_register("a", NULL, NULL);
    cell_register("b", NULL, NULL);

    quilt_message_t m = msg_link(cell_lookup("a"), cell_lookup("b"), "friend");
    ASSERT(opcodes_apply(&m) == QUILT_OK);

    /* The link cell should now contain "friend\0b\0".
     * Format: relation (6) + null (1) + target name (1) + null (1) = 9. */
    char link_name[QUILT_NAME_MAX];
    snprintf(link_name, sizeof(link_name), "_link:%s", "a");
    quilt_cell_ref_t link_ref = cell_lookup(link_name);
    ASSERT(link_ref != QUILT_CELL_NONE);
    const quilt_value_t *links = cell_value(link_ref);
    ASSERT(links->len == 9);
    ASSERT(memcmp(links->data, "friend", 6) == 0);
    ASSERT(links->data[6] == '\0');
    ASSERT(memcmp(links->data + 7, "b", 1) == 0);
    ASSERT(links->data[8] == '\0');

    cell_shutdown();
}

/* ------------------------------------------------------------------ */
/* EFFECT tests                                                        */
/* ------------------------------------------------------------------ */

/* A test effect: forward_fn = "increment the first byte". */
static bool inc_forward(const quilt_value_t *in, quilt_value_t *out) {
    if (in->len < 1) return false;
    *out = *in;
    out->data[0] += 1;
    return true;
}
static bool inc_inverse(const quilt_value_t *in, quilt_value_t *out) {
    if (in->len < 1) return false;
    *out = *in;
    out->data[0] -= 1;
    return true;
}

static void test_effect(void) {
    cell_init(8);
    quilt_value_t v = { .len = 1, .data = {0} };
    quilt_identity_t id = { .forward_fn = inc_forward, .inverse_fn = inc_inverse };
    cell_register("counter", &v, &id);

    quilt_message_t m = msg_effect(cell_lookup("counter"));
    ASSERT(opcodes_apply(&m) == QUILT_OK);

    const quilt_value_t *cur = cell_value(cell_lookup("counter"));
    ASSERT(cur->len == 1);
    ASSERT(cur->data[0] == 1);

    /* Apply again; should be 2. */
    ASSERT(opcodes_apply(&m) == QUILT_OK);
    cur = cell_value(cell_lookup("counter"));
    ASSERT(cur->data[0] == 2);

    cell_shutdown();
}

static void test_effect_no_identity(void) {
    /* A cell with no identity: EFFECT is a no-op. */
    cell_init(8);
    quilt_value_t v = { .len = 1, .data = {42} };
    cell_register("pure", &v, NULL);

    quilt_message_t m = msg_effect(cell_lookup("pure"));
    ASSERT(opcodes_apply(&m) == QUILT_OK);
    const quilt_value_t *cur = cell_value(cell_lookup("pure"));
    ASSERT(cur->data[0] == 42);
    cell_shutdown();
}

/* ------------------------------------------------------------------ */
/* VIEW tests                                                          */
/* ------------------------------------------------------------------ */

static void test_view(void) {
    cell_init(8);
    quilt_value_t v = { .len = 3, .data = {'c', 'o', 'w'} };
    cell_register("c", &v, NULL);

    quilt_message_t m = msg_view(cell_lookup("c"), NULL);
    /* VIEW is applied via opcodes_apply; it does not modify
     * the cell. We just check that apply returns OK. */
    ASSERT(opcodes_apply(&m) == QUILT_OK);
    const quilt_value_t *cur = cell_value(cell_lookup("c"));
    ASSERT(cur->len == 3);
    ASSERT(memcmp(cur->data, "cow", 3) == 0);
    cell_shutdown();
}

/* ------------------------------------------------------------------ */
/* TICK tests                                                          */
/* ------------------------------------------------------------------ */

static void test_tick(void) {
    cell_init(8);
    cell_register("t", NULL, NULL);

    quilt_message_t m = msg_tick(cell_lookup("t"), 0.25);
    ASSERT(opcodes_apply(&m) == QUILT_OK);

    /* The clock is stored in a hidden cell. */
    char clock_name[QUILT_NAME_MAX];
    snprintf(clock_name, sizeof(clock_name), "_clock:%s", "t");
    quilt_cell_ref_t clock_ref = cell_lookup(clock_name);
    ASSERT(clock_ref != QUILT_CELL_NONE);
    const quilt_value_t *cv = cell_value(clock_ref);
    ASSERT(cv->len == sizeof(double));
    double t;
    memcpy(&t, cv->data, sizeof(double));
    ASSERT(t == 0.25);

    cell_shutdown();
}

static void test_tick_monotonicity(void) {
    /* The algebraic law: TICK dt values are in [0, 1] and
     * sum to <= 1. We test the rejection of out-of-range dt. */
    cell_init(8);
    cell_register("t", NULL, NULL);

    /* dt = 1.5 should be rejected. */
    quilt_message_t m = msg_tick(cell_lookup("t"), 1.5);
    ASSERT(opcodes_apply(&m) != QUILT_OK);

    /* dt = -0.1 should be rejected. */
    m = msg_tick(cell_lookup("t"), -0.1);
    ASSERT(opcodes_apply(&m) != QUILT_OK);

    cell_shutdown();
}

/* ------------------------------------------------------------------ */
/* Composition tests                                                   */
/* ------------------------------------------------------------------ */

static void test_composition(void) {
    /* A 3-message composition: BIND, EFFECT, TICK. */
    cell_init(8);
    quilt_value_t v = { .len = 1, .data = {0} };
    quilt_identity_t id = { .forward_fn = inc_forward, .inverse_fn = inc_inverse };
    cell_register("comp", &v, &id);

    quilt_value_t new_val = { .len = 1, .data = {10} };
    quilt_message_t msgs[3];
    msgs[0] = msg_bind(cell_lookup("comp"), &new_val);
    msgs[1] = msg_effect(cell_lookup("comp"));
    msgs[2] = msg_tick(cell_lookup("comp"), 0.1);

    ASSERT(opcodes_apply_composition(msgs, 3) == QUILT_OK);
    const quilt_value_t *cur = cell_value(cell_lookup("comp"));
    ASSERT(cur->data[0] == 11);  /* 10 + 1 from inc. */
    cell_shutdown();
}

/* ------------------------------------------------------------------ */
/* main                                                                */
/* ------------------------------------------------------------------ */

int main(void) {
    test_bind();
    test_bind_idempotence();
    test_link();
    test_effect();
    test_effect_no_identity();
    test_view();
    test_tick();
    test_tick_monotonicity();
    test_composition();
    printf("test_opcodes: all tests passed\n");
    return 0;
}
