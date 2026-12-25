#include "trainer_pose.h"

#include <windows.h>

namespace posesync {
void* SkeletonOf(void* entity) {
    if (!entity) return nullptr;
    using Fn = void* (*)(void*);
    __try {
        auto vt = *reinterpret_cast<Fn**>(entity);
        return vt[0xA8 / 8](entity);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return nullptr;
    }
}
}
