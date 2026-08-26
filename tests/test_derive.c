/*
 * test_derive.c — Tests for the opcode synthesizer.
 *
 * The synthesizer takes a spec (a sequence of message-type
 * bytes) and produces a composition. The tests verify that
 * the synthesizer handles common specs correctly.
 */

#include "derive.h"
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

static void test_derive_simple_spec(void) {
    cell_init(8);
    cell_register("d", NULL, NULL);

    /* Spec: BIND, EFFECT, TICK. */
    uint8_t spec[3] = { QUILT_MSG_BIND, QUILT_MSG_EFFECT, QUILT_MSG_TICK };
    quilt_message_t out[3];
    uint32_t n = derive_from_spec(spec, 3, cell_lookup("d"), out, 3);
    ASSERT(n == 3);
    ASSERT(out[0].op == QUILT_MSG_BIND);
    ASSERT(out[1].op == QUILT_MSG_EFFECT);
    ASSERT(out[2].op == QUILT_MSG_TICK);

    cell_shutdown();
}

static void test_derive_register(void) {
    cell_init(8);
    cell_register("d", NULL, NULL);

    /* Register a derived message named "my_op". */
    uint8_t spec[2] = { QUILT_MSG_BIND, QUILT_MSG_EFFECT };
    ASSERT(derive_register("my_op", spec, 2) == QUILT_OK);
    ASSERT(cell_lookup("my_op") != QUILT_CELL_NONE);

    cell_shutdown();
}

static void test_derive_register_invalid(void) {
    cell_init(8);
    cell_register("d", NULL, NULL);

    /* An invalid spec: two consecutive EFFECTs. */
    uint8_t spec[2] = { QUILT_MSG_EFFECT, QUILT_MSG_EFFECT };
    ASSERT(derive_register("bad_op", spec, 2) == QUILT_ERR_LAW_VIOLATION);

    cell_shutdown();
}

static void test_derive_empty_spec(void) {
    cell_init(8);
    cell_register("d", NULL, NULL);

    /* Empty spec: 0 messages. */
    quilt_message_t out[1];
    uint32_t n = derive_from_spec(NULL, 0, cell_lookup("d"), out, 1);
    ASSERT(n == 0);

    cell_shutdown();
}

int main(void) {
    test_derive_simple_spec();
    test_derive_register();
    test_derive_register_invalid();
    test_derive_empty_spec();
    printf("test_derive: all tests passed\n");
    return 0;
}
