#include "servo.h"

using namespace std;

atomic<bool> g_servo_sweeping{false};

// Sweeps the servo back and forth between two angles until g_servo_sweeping is
// cleared, then centers it. A standard (positional) servo like the MG996R can't
// spin continuously, so we fake motion by bouncing between two positions.
void servo_sweep_loop() {
    const int LOW = 20, HIGH = 160;   // stay off the hard stops to avoid buzzing
    const int HOLD_MS = 600;          // time to let the servo reach each end
    bool high = false;
    while (g_servo_sweeping) {
        servo_write_angle(high ? HIGH : LOW);
        high = !high;
        // Sleep in small slices so "stop" halts the sweep promptly.
        for (int i = 0; i < HOLD_MS / 20 && g_servo_sweeping; ++i)
            this_thread::sleep_for(chrono::milliseconds(20));
    }
    servo_write_angle(90);            // center the servo when we stop
}
