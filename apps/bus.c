/*
 * apps/bus.c — A 50-line pub/sub message bus on top of quilt-substrate-meta.
 *
 * Demonstrates: a topic is a cell, subscribers are cells, the relation
 * is recorded via LINK, publishing is BIND + EFFECT.
 *
 * Build: make apps/bus
 * Run:   ./apps/bus
 */

#include "substrate.h"
#include "opcodes.h"
#include "cell.h"
#include <stdio.h>
#include <string.h>

/* A subscriber's forward function prints what it received. */
static bool print_forward(const quilt_value_t *in, quilt_value_t *out) {
    *out = *in;
    printf("[sub] %.*s\n", (int)in->len, in->data);
    return true;
}

int main(void) {
    substrate_init(1024);

    /* Create subscribers with a print identity. */
    quilt_identity_t id = { .forward_fn = print_forward, .inverse_fn = NULL };
    quilt_value_t empty = {0};
    cell_register("subscriber1", &empty, &id);
    cell_register("subscriber2", &empty, &id);

    /* Create the topic. */
    cell_register("topic:news", &empty, NULL);

    /* Subscribe: LINK subscriber → topic with the "subscribed" relation. */
    substrate_link("subscriber1", "topic:news", "subscribed");
    substrate_link("subscriber2", "topic:news", "subscribed");
    printf("subscribed: subscriber1, subscriber2 -> topic:news\n");

    /* Publish 3 messages. */
    const char *messages[] = {"breaking: market opens", "alert: storm warning", "info: all clear"};
    for (int i = 0; i < 3; i++) {
        /* BIND the message on the topic. */
        quilt_value_t m = { .len = (uint32_t)strlen(messages[i]) };
        memcpy(m.data, messages[i], m.len);
        substrate_bind("topic:news", &m);
        printf("published: %s\n", messages[i]);
        /* Fan out: BIND the same message on each subscriber, then EFFECT.
         * The subscriber's forward function (print_forward) prints the value. */
        for (int s = 1; s <= 2; s++) {
            char sub[64];
            snprintf(sub, sizeof sub, "subscriber%d", s);
            /* First, set the subscriber's value to the message. */
            substrate_bind(sub, &m);
            /* Then EFFECT — this triggers the subscriber's print_forward. */
            quilt_message_t e = msg_effect(cell_lookup(sub));
            opcodes_apply(&e);
        }
    }

    substrate_shutdown();
    return 0;
}
