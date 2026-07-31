#pragma once

#include <hyprland/src/plugins/PluginAPI.hpp>

inline HANDLE STACKOVERVIEW_HANDLE = nullptr;

bool ensureStackOverviewHooks();
void disableStackOverviewHooks();
