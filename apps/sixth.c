/*
 * apps/sixth.c — Derive a 6th opcode as a composition of the 5 primitives.
 *
 * Demonstrates: the substrate can synthesize new opcodes. You give it a
 * spec (a sequence of message-type bytes) and a name, and it produces a
 * composition that the prover verifies. The composition is then a new
 * message in the substrate.
 *
 * Build: make apps/sixth
 * Run:   ./apps/sixth
 */

#include "substrate.h"
#include "opcodes.h"
#include "derive.h"
#include "cell.h"
#include <stdio.h>
#include <string.h>

int main(void) {
    substrate_init(1024);

    cell_register("do_it", NULL, NULL);

    /* The spec "B,E,T" means: BIND, then EFFECT, then TICK.
     * When this is sent to cell "do_it", the substrate will:
     *   1. BIND a value (here, 42)
     *   2. EFFECT the cell (no identity, so it's a no-op)
     *   3. TICK the cell (dt = 0.5)
     * All in one "do_it" message. */
    uint8_t spec[] = { QUILT_MSG_BIND, QUILT_MSG_EFFECT, QUILT_MSG_TICK };
    quilt_err_t err = derive_register("do_it", spec, 3);

    if (err == QUILT_OK) {
        printf("derived opcode 'do_it' = BIND + EFFECT + TICK\n");
    } else {
        printf("derive failed: %d\n", err);
        return 1;
    }

    /* Now "do_it" is in the message set. Show the prover accepts it. */
    quilt_value_t v = { .len = 1, .data = {42} };
    quilt_message_t msgs[3];
    msgs[0] = msg_bind(cell_lookup("do_it"), &v);
    msgs[1] = msg_effect(cell_lookup("do_it"));
    msgs[2] = msg_tick(cell_lookup("do_it"), 0.5);

    err = prove_composition(msgs, 3);
    printf("prover: %s\n", err == QUILT_OK ? "ACCEPTED" : "REJECTED");

    /* Apply the composition. */
    err = opcodes_apply_composition(msgs, 3);
    printf("apply: %s\n", err == QUILT_OK ? "OK" : "FAILED");

    /* Try a bad spec: two consecutive EFFECTs (violates associativity). */
    printf("\nattempting to derive a BAD opcode (E,E) — should be rejected:\n");
    uint8_t bad_spec[] = { QUILT_MSG_EFFECT, QUILT_MSG_EFFECT };
    err = derive_register("bad_op", bad_spec, 2);
    printf("derive result: %s\n",
        err == QUILT_OK ? "ACCEPTED (BUG!)" :
        err == QUILT_ERR_LAW_VIOLATION ? "REJECTED by prover" :
        "error");

    /* Try a TICK with dt > 1 (violates monotonicity). */
    printf("\nattempting to derive a BAD opcode (T with dt=1.5):\n");
    quilt_message_t bad_msgs[1];
    bad_msgs[0] = msg_tick(cell_lookup("do_it"), 1.5);
    err = prove_composition(bad_msgs, 1);
    printf("prover: %s\n",
        err == QUILT_OK ? "ACCEPTED (BUG!)" :
        err == QUILT_ERR_LAW_VIOLATION ? "REJECTED" : "error");

    substrate_shutdown();
    return 0;
}
