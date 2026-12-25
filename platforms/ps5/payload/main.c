#include <dirent.h>
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#include <ps5/klog.h>

#include "proc.h"
#include "inject.h"

#define LOG_DIR  "/data/shvi"
#define LOG_PATH LOG_DIR "/hello.log"
#define MODS_DIR LOG_DIR "/mods"

typedef struct notify_request {
    char useless1[45];
    char message[3075];
} notify_request_t;
int sceKernelSendNotificationRequest(int, notify_request_t *, size_t, int);

static void
notify(const char *fmt, ...) {
    notify_request_t req;
    memset(&req, 0, sizeof(req));
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(req.message, sizeof(req.message), fmt, ap);
    va_end(ap);
    klog_puts(req.message);
    sceKernelSendNotificationRequest(0, &req, sizeof(req), 0);
}

static int
list_mods(char *out, size_t n) {
    int count = 0;
    size_t used = 0;
    DIR *d = opendir(MODS_DIR);
    if (n) out[0] = 0;
    if (!d) return 0;
    for (struct dirent *e; (e = readdir(d)) != NULL;) {
        size_t len = strlen(e->d_name);
        if (len < 5 || strcmp(e->d_name + len - 4, ".elf") != 0) continue;
        ++count;
        if (used + len + 2 < n) {
            if (used) out[used++] = ',';
            memcpy(out + used, e->d_name, len);
            used += len;
            out[used] = 0;
        }
    }
    closedir(d);
    return count;
}

int
main(int argc, char *argv[]) {
    const char *name = (argc >= 2 && argv[1] && argv[1][0]) ? argv[1]
                                                            : "eboot.bin";

    pid_t pid = find_game(name);
    if (pid < 0) {
        notify("shvi: game process not found");
        return 1;
    }

    mkdir("/data", 0777);
    if (mkdir(LOG_DIR, 0777) && errno != EEXIST) {
        notify("shvi: cannot create %s (errno %d)", LOG_DIR, errno);
        return 2;
    }

    char line[160];
    snprintf(line, sizeof(line), "hello from inside GTA VI pid=%d\n", pid);

    int64_t fd = -1;
    int rc = inject_write_line(pid, LOG_PATH, line, &fd);
    if (rc) {
        notify("shvi: injection failed (pid %d, rc %d)", pid, rc);
        return 3;
    }

    notify("shvi: injected into pid %d, wrote %s (fd %lld)", pid, LOG_PATH,
           (long long)fd);

    char mods[512];
    int nmods = list_mods(mods, sizeof(mods));
    if (nmods)
        notify("shvi: %d mod image(s) in %s: %s (mapping into the game: next milestone)",
               nmods, MODS_DIR, mods);
    else
        notify("shvi: no mod images in %s", MODS_DIR);
    return 0;
}
