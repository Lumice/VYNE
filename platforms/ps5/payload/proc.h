#ifndef SHVI_PS5_PROC_H
#define SHVI_PS5_PROC_H

#include <sys/types.h>
#include <stddef.h>

typedef struct {
    pid_t pid;
    char  comm[32];
    char  tdname[32];
} shvi_proc_ent;

pid_t shvi_select_game_pid(const shvi_proc_ent *ents, size_t n,
                           const char *name, pid_t self_pid,
                           int *ambiguous);

pid_t find_game(const char *name);

#endif
