/*
 * test_substrate.c — Tests for the runtime.
 *
 * The runtime is the entry point to the substrate. The tests
 * verify that the cowboy-facing API works end-to-end.
 */

#include "substrate.h"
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

static void test_init_shutdown(void) {
    ASSERT(substrate_init(QUILT_CELL_DEFAULT_CAPACITY) == QUILT_OK);
    substrate_shutdown();
    /* Re-init should also work. */
    ASSERT(substrate_init(QUILT_CELL_DEFAULT_CAPACITY) == QUILT_OK);
    substrate_shutdown();
}

static void test_send_bind(void) {
    substrate_init(8);

    /* Register a cell manually. */
    cell_register("user/alice", NULL, NULL);

    /* Use substrate_bind to set its value. */
    quilt_value_t v = { .len = 5, .data = {'h', 'e', 'l', 'l', 'o'} };
    ASSERT(substrate_bind("user/alice", &v) == QUILT_OK);

    /* Read it back. */
    const quilt_value_t *cur = substrate_view("user/alice");
    ASSERT(cur != NULL);
    ASSERT(cur->len == 5);
    ASSERT(memcmp(cur->data, "hello", 5) == 0);

    substrate_shutdown();
}

static void test_link(void) {
    substrate_init(8);

    cell_register("a", NULL, NULL);
    cell_register("b", NULL, NULL);

    ASSERT(substrate_link("a", "b", "knows") == QUILT_OK);

    /* The link cell should exist. */
    char link_name[QUILT_NAME_MAX];
    snprintf(link_name, sizeof(link_name), "_link:%s", "a");
    ASSERT(cell_lookup(link_name) != QUILT_CELL_NONE);

    substrate_shutdown();
}

static void test_maxim(void) {
    const char *m = substrate_maxim();
    ASSERT(m != NULL);
    ASSERT(strlen(m) > 50);
    /* The maxim should contain the phrase "5 opcodes" or
     * "five opcodes" or some reference. */
    ASSERT(strstr(m, "cell") != NULL);
    ASSERT(strstr(m, "composition") != NULL);
}

static void test_debug_dump(void) {
    /* Just verify that the debug dump doesn't crash. */
    substrate_init(8);
    cell_register("dump_test", NULL, NULL);
    substrate_debug_dump();
    substrate_debug_journal(0);
    substrate_shutdown();
}

int main(void) {
    test_init_shutdown();
    test_send_bind();
    test_link();
    test_maxim();
    test_debug_dump();
    printf("test_substrate: all tests passed\n");
    return 0;
}
