/*
 * apps/kv.c — A 30-line key-value store on top of quilt-substrate-meta.
 *
 * Build: make apps/kv (or: gcc -std=c99 -Wall -Iinclude -o kv apps/kv.c libquilt.a)
 * Run:   ./apps/kv
 *        set foo bar
 *        get foo
 *        quit
 *
 * The substrate handles the hash table, name uniqueness, and storage.
 * The application just translates between human commands and the
 * 5 opcodes. Each "set" is a BIND. Each "get" is a VIEW.
 */

#include "substrate.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

int main(int argc, char **argv) {
    (void)argc; (void)argv;
    substrate_init(1024);
    printf("substrate-kv: type 'set KEY VALUE' or 'get KEY' or 'quit'\n");

    char line[1024];
    char key[512], value[512];
    while (fgets(line, sizeof line, stdin)) {
        /* Strip the trailing newline. */
        size_t len = strlen(line);
        if (len > 0 && line[len-1] == '\n') line[--len] = '\0';

        if (strncmp(line, "set ", 4) == 0) {
            /* Find the key (between "set " and the first space after). */
            const char *p = line + 4;
            const char *space = strchr(p, ' ');
            if (!space) {
                printf("? (set requires a value: set <key> <value>)\n");
                continue;
            }
            size_t keylen = (size_t)(space - p);
            if (keylen >= sizeof(key)) keylen = sizeof(key) - 1;
            memcpy(key, p, keylen);
            key[keylen] = '\0';
            /* The value is everything after the first space. */
            const char *vp = space + 1;
            size_t vlen = strlen(vp);
            if (vlen >= sizeof(value)) vlen = sizeof(value) - 1;
            memcpy(value, vp, vlen);
            value[vlen] = '\0';

            quilt_value_t v = { .len = (uint32_t)vlen };
            memcpy(v.data, value, v.len);
            substrate_bind(key, &v);
            printf("ok\n");
        } else if (strncmp(line, "get ", 4) == 0) {
            const char *p = line + 4;
            const char *eol = strchr(p, ' ');
            size_t keylen = eol ? (size_t)(eol - p) : strlen(p);
            if (keylen >= sizeof(key)) keylen = sizeof(key) - 1;
            memcpy(key, p, keylen);
            key[keylen] = '\0';

            const quilt_value_t *v = substrate_view(key);
            if (v && v->len > 0) {
                printf("%.*s\n", (int)v->len, v->data);
            } else {
                printf("(nil)\n");
            }
        } else if (strcmp(line, "quit") == 0) {
            break;
        } else if (line[0] != '\0') {
            printf("? (try: set <key> <value>, get <key>, quit)\n");
        }
    }

    substrate_shutdown();
    return 0;
}
