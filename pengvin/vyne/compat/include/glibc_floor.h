#pragma once
// SPDX-License-Identifier: GPL-3.0-or-later
// Included in every C++ file (build.rs). glibc 2.43 gave these functions a second version that
// does not set errno; the first one is in every glibc, so the library also loads on older ones.
__asm__(".symver sqrtf, sqrtf@GLIBC_2.2.5");
__asm__(".symver asinf, asinf@GLIBC_2.2.5");
__asm__(".symver acosf, acosf@GLIBC_2.2.5");
__asm__(".symver atan2f, atan2f@GLIBC_2.2.5");
__asm__(".symver remainderf, remainderf@GLIBC_2.2.5");
__asm__(".symver remainder, remainder@GLIBC_2.2.5");

#ifdef __cplusplus
#include <cstddef>
#include <cstring>
// VYNE looks at a function's first bytes before it hooks or calls it. Where another mod's hook is
// already on the function, these compare the title's own bytes instead (compat/hooks.cpp).
bool vyOwnBytesAre(const void *at, const void *bytes, std::size_t n);
inline int vyMemcmp(const void *at, const void *bytes, std::size_t n) {
    const int r = std::memcmp(at, bytes, n);
    return r && vyOwnBytesAre(at, bytes, n) ? 0 : r;
}
// Whether a native's "cmp dword ptr [rcx + 10h]" is `i` bytes into the function at `at`.
inline bool vyIsNative(const unsigned char *at, int i) {
    static const unsigned char test[] = {0x83, 0x79, 0x10};
    return !vyMemcmp(at + i, test, sizeof test);
}
#endif
