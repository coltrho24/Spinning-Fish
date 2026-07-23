#pragma once

#include <opencv2/opencv.hpp>
#include <opencv2/objdetect.hpp>
#include <iostream>
#include <string>
#include <thread>
#include <mutex>

#include "audio.h"

using namespace cv;
using namespace std;
// Opens the webcam, runs face detection with a live speech-recognition thread
// alongside, and draws the overlay. Blocks until the user quits (Esc).
// Returns 0 on normal exit, negative on error.
int camera();
