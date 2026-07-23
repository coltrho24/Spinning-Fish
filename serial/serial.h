#pragma once

#include <iostream>
#include <string>
#include <cstring>
#include <chrono>
#include <thread>
#include <fcntl.h>
#include <termios.h>
#include <unistd.h>

using namespace std;

// Simple serial link to the Arduino servo controller.
//
// Protocol (matches the Arduino sketch): 9600 baud, 8N1. The sketch reads an
// integer angle with Serial.parseInt(), so we send the angle as ASCII text
// terminated by '\n' (a non-digit, which makes parseInt() return immediately
// instead of waiting out its ~1s timeout).

// Open and configure the serial port. Returns false (and leaves the servo
// disabled) if the port can't be opened, so the rest of the program still runs.
bool serial_open(const char *device);

// Send a servo angle to the Arduino (as "<angle>\n"). No-op if not open.
void servo_write_angle(int angle);

// Close the serial port if it is open.
void serial_close();
