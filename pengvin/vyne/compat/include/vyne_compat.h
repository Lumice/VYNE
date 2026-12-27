#pragma once
// SPDX-License-Identifier: GPL-3.0-or-later
// What the C++ parts of the port share: PengVIn's own table, and the modules VYNE looks for.
#include <windows.h>
#include <cstdint>
#include <pengvin_mod.h>

const pengvin_host_api_t *vyneHost();
// "shvi_core.dll": the host functions VYNE looks up by name.
HMODULE vyneCoreModule();
FARPROC vyneExport(HMODULE, const char *name);
