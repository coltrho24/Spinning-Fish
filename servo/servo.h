#pragma once

#include <atomic>
#include <thread>
#include <chrono>

#include "serial.h"

// Set to true while the servo should be sweeping; clear it to stop the sweep.
extern std::atomic<bool> g_servo_sweeping;

// Sweeps the servo back and forth between two angles until g_servo_sweeping is
// cleared, then centers it. Meant to run on its own detached thread.
void servo_sweep_loop();
