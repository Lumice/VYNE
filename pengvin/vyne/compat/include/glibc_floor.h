#pragma once
// SPDX-License-Identifier: GPL-3.0-or-later
// Included in every C++ file (build.rs). glibc 2.43 gave these functions a second version that
// does not set errno; the first one is in every glibc, so the library also loads on older ones.
__asm__(".symver sqrtf, sqrtf@GLIBC_2.2.5");
__asm__(".symver asinf, asinf@GLIBC_2.2.5");
__asm__(".symver acosf, acosf@GLIBC_2.2.5");
__asm__(".symver atan2f, atan2f@GLIBC_2.2.5");
__asm__(".symver remainderf, remainderf@GLIBC_2.2.5");
