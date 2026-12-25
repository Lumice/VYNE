#ifndef SHVI_PS5_RUNTIME_H
#define SHVI_PS5_RUNTIME_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct shvi_ps5_runtime_config {
    const char* log_path;
    const char* game_name;
    uint32_t game_build;
    int to_stdout;
} shvi_ps5_runtime_config;

int  shvi_ps5_runtime_start(const shvi_ps5_runtime_config* cfg);
void shvi_ps5_runtime_frame(void);
void shvi_ps5_runtime_pad(uint32_t buttons);
void shvi_ps5_runtime_block(const char* why);
void shvi_ps5_runtime_stop(void);
unsigned shvi_ps5_runtime_live(void);
unsigned shvi_ps5_runtime_crashed(void);

#ifdef __cplusplus
}
#endif
#endif
