#include "proc.h"

#include <string.h>

pid_t shvi_select_game_pid(const shvi_proc_ent *ents, size_t n,
                           const char *name, pid_t self_pid,
                           int *ambiguous) {
    *ambiguous = 0;

    pid_t found = -1;
    for (size_t i = 0; i < n; i++) {
        const shvi_proc_ent *e = &ents[i];
        if (e->pid == self_pid) {
            continue;
        }
        if (strcmp(e->comm, name) != 0 && strcmp(e->tdname, name) != 0) {
            continue;
        }
        if (found == -1) {
            found = e->pid;
        } else if (e->pid != found) {
            *ambiguous = 1;
            return -1;
        }
    }
    return found;
}
