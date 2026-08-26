/*
 * test_cell.c — Tests for the cell primitive.
 *
 * Each test is a small program that exercises one aspect of
 * the cell layer. The tests are designed to be readable: a
 * cowboy reading this file should understand the cell layer
 * without reading the implementation.
 *
 * To run: ./test_cell
 * Exits 0 on success, non-zero on failure.
 */

#include "cell.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#define ASSERT(cond) do { \
    if (!(cond)) { \
        fprintf(stderr, "FAIL: %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        exit(1); \
    } \
} while (0)

/*
 * test_init — Test that cell_init() works.
 */
static void test_init(void) {
    ASSERT(cell_init(QUILT_CELL_DEFAULT_CAPACITY) == QUILT_OK);
    ASSERT(cell_count() == 0);
    cell_shutdown();
}

/*
 * test_register — Test that cell_register() creates cells.
 */
static void test_register(void) {
    cell_init(QUILT_CELL_DEFAULT_CAPACITY);
    quilt_value_t v = { .len = 5, .data = {1, 2, 3, 4, 5} };
    quilt_cell_ref_t ref = cell_register("user/alice", &v, NULL);
    ASSERT(ref != QUILT_CELL_NONE);
    ASSERT(cell_count() == 1);
    const char *n = cell_name(ref);
    ASSERT(n != NULL);
    ASSERT(strcmp(n, "user/alice") == 0);
    cell_shutdown();
}

/*
 * test_lookup — Test that cell_lookup() finds registered cells.
 */
static void test_lookup(void) {
    cell_init(QUILT_CELL_DEFAULT_CAPACITY);
    quilt_value_t v = { .len = 0 };
    cell_register("foo", &v, NULL);
    cell_register("bar", &v, NULL);
    cell_register("baz", &v, NULL);
    ASSERT(cell_lookup("foo") != QUILT_CELL_NONE);
    ASSERT(cell_lookup("bar") != QUILT_CELL_NONE);
    ASSERT(cell_lookup("baz") != QUILT_CELL_NONE);
    ASSERT(cell_lookup("qux") == QUILT_CELL_NONE);
    cell_shutdown();
}

/*
 * test_unregister — Test that cell_unregister() removes cells.
 */
static void test_unregister(void) {
    cell_init(QUILT_CELL_DEFAULT_CAPACITY);
    cell_register("temp", NULL, NULL);
    ASSERT(cell_count() == 1);
    ASSERT(cell_unregister("temp") == QUILT_OK);
    ASSERT(cell_count() == 0);
    ASSERT(cell_lookup("temp") == QUILT_CELL_NONE);
    cell_shutdown();
}

/*
 * test_duplicate — Test that registering the same name twice fails.
 */
static void test_duplicate(void) {
    cell_init(QUILT_CELL_DEFAULT_CAPACITY);
    cell_register("dup", NULL, NULL);
    ASSERT(cell_register("dup", NULL, NULL) == QUILT_CELL_NONE);
    ASSERT(cell_count() == 1);
    cell_shutdown();
}

/*
 * test_long_name — Test that a name exceeding QUILT_NAME_MAX fails.
 */
static void test_long_name(void) {
    cell_init(QUILT_CELL_DEFAULT_CAPACITY);
    char long_name[QUILT_NAME_MAX + 2];
    memset(long_name, 'a', QUILT_NAME_MAX + 1);
    long_name[QUILT_NAME_MAX + 1] = '\0';
    ASSERT(cell_register(long_name, NULL, NULL) == QUILT_CELL_NONE);
    cell_shutdown();
}

/*
 * test_iterate — Test that cell_iterate() visits all cells.
 */
static int visit_count;
static bool visit_cb(quilt_cell_ref_t ref, void *user) {
    (void)ref; (void)user;
    visit_count++;
    return true;
}

static void test_iterate(void) {
    cell_init(QUILT_CELL_DEFAULT_CAPACITY);
    cell_register("a", NULL, NULL);
    cell_register("b", NULL, NULL);
    cell_register("c", NULL, NULL);
    visit_count = 0;
    cell_iterate(visit_cb, NULL);
    ASSERT(visit_count == 3);
    cell_shutdown();
}

/*
 * main — Run all cell tests.
 */
int main(void) {
    test_init();
    test_register();
    test_lookup();
    test_unregister();
    test_duplicate();
    test_long_name();
    test_iterate();
    printf("test_cell: all tests passed\n");
    return 0;
}
