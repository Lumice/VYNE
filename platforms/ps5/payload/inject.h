#ifndef SHVI_PS5_INJECT_H
#define SHVI_PS5_INJECT_H

#include <sys/types.h>
#include <stdint.h>
#include <stddef.h>

int inject_write_line(pid_t pid, const char *path, const char *line,
                      int64_t *out_fd);

#endif
