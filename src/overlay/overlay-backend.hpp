#pragma once

#include <csignal>

extern volatile std::sig_atomic_t cppcrosshairOverlayRunning;

int runX11Overlay();
int runWaylandOverlay();

int runWin32Overlay();
