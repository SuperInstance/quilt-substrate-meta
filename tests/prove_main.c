/*
 * prove_main.c — The prover main entry point.
 *
 * Runs the prover on a small set of built-in derivations and
 * verifies they pass. Used by `make prove`.
 */

#include "derive.h"
#include "evolution.h"
#include "opcodes.h"
#include "cell.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void) {
    cell_init(16);
    cell_register("a", NULL, NULL);
    cell_register("b", NULL, NULL);
    cell_register("c", NULL, NULL);

    /* Built-in derivation: CALL. */
    quilt_message_t call = derive_call(cell_lookup("a"), cell_lookup("b"));
    if (call.arg.len != 2) {
        fprintf(stderr, "FAIL: CALL derivation has %u messages, expected 2\n",
                call.arg.len);
        return 1;
    }

    /* Built-in derivation: GROUP. */
    quilt_message_t group = derive_group(cell_lookup("a"), cell_lookup("b"));
    if (group.arg.len != 3) {
        fprintf(stderr, "FAIL: GROUP derivation has %u messages, expected 3\n",
                group.arg.len);
        return 1;
    }

    /* Built-in derivation: TICK_ALL. */
    if (derive_tick_all() != QUILT_OK) {
        fprintf(stderr, "FAIL: TICK_ALL derivation failed\n");
        return 1;
    }

    printf("Prover passed: all built-in derivations are valid.\n");

    cell_shutdown();
    return 0;
}
