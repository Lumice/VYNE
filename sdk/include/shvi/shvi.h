#ifndef SHVI_H
#define SHVI_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#if !defined(SHVI_PLATFORM_WIN64) && !defined(SHVI_PLATFORM_PS5) && !defined(SHVI_PLATFORM_SIM)
#  if defined(__PROSPERO__) || defined(__PS5__)
#    define SHVI_PLATFORM_PS5 1
#  elif defined(_WIN64)
#    define SHVI_PLATFORM_WIN64 1
#  else
#    define SHVI_PLATFORM_SIM 1
#  endif
#endif
#if defined(SHVI_PLATFORM_WIN64)
#  define SHVI_PLATFORM_NAME "win64"
#elif defined(SHVI_PLATFORM_PS5)
#  define SHVI_PLATFORM_NAME "ps5"
#else
#  define SHVI_PLATFORM_NAME "sim"
#endif

#if defined(_MSC_VER)
#  define SHVI_INLINE static __inline
#else
#  define SHVI_INLINE static inline
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define SHVI_ABI_MAJOR 1
#define SHVI_ABI_MINOR 8

#define SHVI_OK               0
#define SHVI_E_INVALID_ARG   -1
#define SHVI_E_NOT_READY     -2
#define SHVI_E_BLOCKED       -3
#define SHVI_E_UNSUPPORTED   -4
#define SHVI_E_ABI_MISMATCH  -5

typedef void (*shvi_script_fn)(void* user);
typedef void (*shvi_keyboard_fn)(uint32_t vk, int is_down, void* user);
typedef void (*shvi_tick_fn)(void* user);

typedef struct shvi_present_info {
    uint32_t struct_size;
    uint32_t width, height, format;
    void* swap_chain;
    void* device;
    void* queue;
    void* command_list;
    uint32_t back_buffer_index;
} shvi_present_info;
typedef void (*shvi_present_fn)(const shvi_present_info* info, void* user);

typedef struct shvi_entity_ref { uint64_t lo, hi; } shvi_entity_ref;
#define SHVI_ENTITY_PED     0
#define SHVI_ENTITY_VEHICLE 1
#define SHVI_ENTITY_OBJECT  2
#define SHVI_ENTITY_PICKUP  3

/* An entity as its pool has it. Looking at one takes nothing from the game; a shvi_entity_ref to one
   takes a slot of a pool of 1850, and the game stops itself when it needs a slot and there is none. */
typedef struct shvi_entity_info {
    void*    object;
    uint32_t id;         /* pool handle: another entity in the same place has another */
    float    distance2;  /* from `at`, squared */
} shvi_entity_info;

typedef struct shvi_api {
    uint32_t size;
    uint16_t abi_major;
    uint16_t abi_minor;

    void        (*log)(const char* message);
    const char* (*game_name)(void);
    uint32_t    (*game_build)(void);
    int         (*is_blocked)(void);

    int  (*script_register)(void* module, shvi_script_fn fn, void* user);
    void (*module_unregister)(void* module);
    void (*script_wait)(uint32_t ms);

    void      (*native_init)(uint64_t hash);
    void      (*native_push64)(uint64_t value);
    uint64_t* (*native_call)(void);

    uint64_t* (*global_ptr)(int32_t index);
    int       (*keyboard_register)(shvi_keyboard_fn fn, void* user);

    int       (*tick_register)(void* module, shvi_tick_fn fn, void* user);

    int       (*world_get_all)(uint32_t kind, shvi_entity_ref* out, int max);
    void*     (*entity_ptr)(const shvi_entity_ref* ref);

    void*     (*static_ptr)(uint32_t program_hash, uint32_t module_hash, uint32_t field);

    int       (*present_register)(shvi_present_fn fn, void* user);
    int       (*present_unregister)(shvi_present_fn fn, void* user);

    int       (*native_exists)(uint64_t hash);

    int       (*script_function_call)(uint32_t program_hash, uint32_t code_offset, const uint64_t* args,
                                      uint32_t argc, uint64_t* ret, uint32_t retc);

    int       (*script_object_pin)(uint64_t object, uint64_t* pin);
    int       (*script_object_unpin)(uint64_t pin);

    /* ABI 1.8. The entities of `kind` within `radius` metres of `at` (3 floats, NULL: all) and of `model`
       (0: any), nearest first. Writes at most `max` and returns how many there are, or below 0. */
    int       (*world_find)(uint32_t kind, const float* at, float radius, uint64_t model, shvi_entity_info* out, int max);
    /* A reference to one of them: 1, or 0 when it is gone or the game needs the slots that are left. */
    int       (*world_ref)(uint32_t kind, const shvi_entity_info* entity, shvi_entity_ref* out);
} shvi_api;

#if defined(_WIN32)
#  define SHVI_PLUGIN_EXPORT __declspec(dllexport)
#else
#  define SHVI_PLUGIN_EXPORT __attribute__((visibility("default")))
#endif
typedef int  (*shvi_plugin_load_fn)(const shvi_api* api);
typedef void (*shvi_plugin_unload_fn)(void);

SHVI_INLINE uint64_t shvi_f2u(float f)   { uint32_t b; memcpy(&b, &f, 4); return b; }
SHVI_INLINE float    shvi_u2f(uint64_t u){ uint32_t b = (uint32_t)u; float f; memcpy(&f, &b, 4); return f; }
SHVI_INLINE uint64_t shvi_p2u(const void* p) { return (uint64_t)(uintptr_t)p; }

#define SHVI_ENGINE_HASH_TAG 0x5649000000000000ULL
SHVI_INLINE uint64_t shvi_engine_hash(const char* s) {
    uint32_t h = 0;
    int quoted = (*s == '"');
    if (quoted) ++s;
    for (; *s && !(quoted && *s == '"'); ++s) {
        char c = *s;
        if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
        else if (c == '\\') c = '/';
        h += (uint8_t)c;
        h += h << 10;
        h ^= h >> 6;
    }
    h += h << 3;
    h ^= h >> 11;
    h += h << 15;
    return SHVI_ENGINE_HASH_TAG | h;
}

#define SHVI_API_HAS(api, field)     ((api)->size >= offsetof(shvi_api, field) + sizeof(((shvi_api*)0)->field))

SHVI_INLINE int shvi_api_compatible(const shvi_api* api) {
    return api && api->abi_major == SHVI_ABI_MAJOR && api->size >= sizeof(shvi_api);
}

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif
#if defined(_MSC_VER)
__declspec(selectany) char shvi_module_anchor = 0;
#else
__attribute__((weak, visibility("hidden"))) char shvi_module_anchor = 0;
#endif
#ifdef __cplusplus
}
#endif
#define SHVI_THIS_MODULE ((void*)&shvi_module_anchor)

#endif
