#pragma once
// SPDX-License-Identifier: GPL-3.0-or-later
// MinHook's interface over PengVIn's detour chains (compat/hooks.cpp).
enum MH_STATUS { MH_UNKNOWN = -1, MH_OK = 0, MH_ERROR_ALREADY_INITIALIZED, MH_ERROR_NOT_INITIALIZED, MH_ERROR_ALREADY_CREATED,
                 MH_ERROR_NOT_CREATED, MH_ERROR_ENABLED, MH_ERROR_DISABLED, MH_ERROR_NOT_EXECUTABLE, MH_ERROR_UNSUPPORTED_FUNCTION,
                 MH_ERROR_MEMORY_ALLOC, MH_ERROR_MEMORY_PROTECT };
#define MH_ALL_HOOKS nullptr
MH_STATUS MH_Initialize();
MH_STATUS MH_Uninitialize();
MH_STATUS MH_CreateHook(void *target, void *detour, void **original);
MH_STATUS MH_RemoveHook(void *target);
MH_STATUS MH_EnableHook(void *target);
MH_STATUS MH_DisableHook(void *target);
MH_STATUS MH_QueueEnableHook(void *target);
MH_STATUS MH_ApplyQueued();
const char *MH_StatusToString(MH_STATUS status);
