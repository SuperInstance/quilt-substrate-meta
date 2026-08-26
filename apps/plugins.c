/*
 * apps/plugins.c — A self-evolving plugin registry.
 *
 * Demonstrates: applications can register evolution functions that the
 * substrate calls at boot. Each function returns a list of candidate
 * compositions; the substrate accepts the ones that pass the prover.
 *
 * Build: make apps/plugins
 * Run:   ./apps/plugins
 */

#include "substrate.h"
#include "opcodes.h"
#include "evolution.h"
#include "cell.h"
#include <stdio.h>

/* Plugin 1: a "log" plugin. */
static uint32_t plugin_log(void *user, quilt_message_t *out, uint32_t out_max) {
    (void)user;
    if (out_max < 1) return 0;
    out[0] = msg_bind(0, NULL);
    return 1;
}

/* Plugin 2: a "transform" plugin. */
static uint32_t plugin_transform(void *user, quilt_message_t *out, uint32_t out_max) {
    (void)user;
    if (out_max < 2) return 0;
    out[0] = msg_bind(0, NULL);
    out[1] = msg_effect(0);
    return 2;
}

/* Plugin 3: a "tick_all" plugin. */
static uint32_t plugin_tick_all(void *user, quilt_message_t *out, uint32_t out_max) {
    (void)user;
    if (out_max < 1) return 0;
    out[0] = msg_tick(0, 0.1);
    return 1;
}

int main(void) {
    substrate_init(1024);

    cell_register("log_target", NULL, NULL);
    cell_register("transform_target", NULL, NULL);
    cell_register("tick_target", NULL, NULL);

    printf("before plugins: 3 built-in derivation functions registered\n");
    printf("  - derive_call: VIEW + EFFECT (2 messages)\n");
    printf("  - derive_group: BIND + LINK + EFFECT (3 messages)\n");
    printf("  - derive_tick_all: TICK (1 message)\n");

    /* Register the user plugins. */
    evolution_register(plugin_log, NULL);
    evolution_register(plugin_transform, NULL);
    evolution_register(plugin_tick_all, NULL);

    printf("\nafter plugins: %u evolution functions total\n", evolution_count());
    printf("derived opcodes: %u\n", evolution_derived_count());

    /* Reset the evolution layer. */
    printf("\ncalling evolution_reset()...\n");
    evolution_reset();
    printf("derived opcodes after reset: %u\n", evolution_derived_count());

    /* Re-run evolution. */
    printf("\ncalling evolution_tick() to re-run...\n");
    evolution_tick();
    printf("derived opcodes after tick: %u\n", evolution_derived_count());

    substrate_shutdown();
    return 0;
}
