#pragma once
#include <windows.h>

// Create a simple solid-color icon in memory; fallback-safe if creation fails.
HICON CreateSolidIcon(COLORREF rgb, int size);

// Create and cache a UI font (Arial-based)
HFONT GetUIFont();
