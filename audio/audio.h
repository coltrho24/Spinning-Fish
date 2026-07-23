#pragma once

#include <atomic>
#include <mutex>
#include <string>
#include <iostream>
#include <vector>
#include <thread>
#include <cstdlib>
#include <cctype>
#include <chrono>
#include <climits>
#include <unistd.h>

#include "serial.h"
#include "servo.h"

extern "C" {
    #include <pocketsphinx.h>
    #include <pulse/simple.h>
    #include <pulse/error.h>
}

using namespace std;

// ---- Shared speech/app state (defined in audio.cpp) ----
// g_running is cleared when the camera loop exits, telling the speech thread to
// stop. g_last_speech holds the most recent recognized keyword so the camera
// loop can draw it on the video; it's guarded by g_speech_mutex because two
// threads touch it.
extern std::atomic<bool> g_running;
extern std::mutex        g_speech_mutex;
extern std::string       g_last_speech;

// Captures microphone audio and runs PocketSphinx keyword spotting until
// g_running is cleared. Meant to run on its own thread.
void speech_recognition_loop();
