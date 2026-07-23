#include "camera.h"

int camera() {
    // Start speech recognition on a background thread so it runs alongside
    // the camera. It keeps going until g_running is cleared below.
    thread speech_thread(speech_recognition_loop);

    VideoCapture cap(0);
    if (!cap.isOpened()) {
        cerr << "Error: could not open camera" << endl;
        g_running = false;
        speech_thread.join();
        return -1;
    }

    // Ask the camera for a small frame so it delivers frames fast,
    // and keep only the newest frame so we never display stale ones.
    cap.set(CAP_PROP_FRAME_WIDTH, 640);
    cap.set(CAP_PROP_FRAME_HEIGHT, 480);
    cap.set(CAP_PROP_BUFFERSIZE, 1);

    CascadeClassifier face_cascade;

    // Helper to bail out cleanly: stop the speech thread before returning.
    auto shutdown = [&](int code) {
        g_running = false;
        speech_thread.join();
        return code;
    };

    if (!face_cascade.load(samples::findFile(
            "haarcascades/haarcascade_frontalface_default.xml"))) {
        cerr << "Error: could not load cascade file" << endl;
        return shutdown(-1);
    }

    Mat frame, gray;
    double fps = 0;
    int64 t = getTickCount();
    while (cap.read(frame)) {
        if (frame.cols != 640 || frame.rows != 480)
            resize(frame, frame, Size(640, 480));

        cvtColor(frame, gray, COLOR_BGR2GRAY);
        equalizeHist(gray, gray);

        vector<Rect> faces;

        face_cascade.detectMultiScale(gray, faces, 1.1, 4, 0, Size(50, 50));

        for (size_t i = 0; i < faces.size(); i++) {
            rectangle(frame, faces[i], Scalar(0, 255, 0), 2);
        }

        putText(frame, "FPS: " + to_string(int(fps)), Point(10, 30),
                FONT_HERSHEY_SIMPLEX, 1, Scalar(0, 255, 0), 2);

        // Overlay the most recent recognized speech at the bottom of the frame.
        string heard;
        {
            lock_guard<mutex> lock(g_speech_mutex);
            heard = g_last_speech;
        }
        if (!heard.empty()) {
            putText(frame, "Heard: " + heard, Point(10, 460),
                    FONT_HERSHEY_SIMPLEX, 0.7, Scalar(0, 255, 255), 2);
        }

        imshow("Face and Hand Detection", frame);

        // esc to quit
        if (waitKey(1) == 27)
            break;

        // Measure the full loop (read + process + draw + show) for a real FPS.
        int64 now = getTickCount();
        fps = getTickFrequency() / (now - t);
        t = now;
    }

    cap.release();
    destroyAllWindows();
    return shutdown(0);
}
