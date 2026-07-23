#include "audio.h"

// Definitions for the shared state declared in audio.h.
atomic<bool> g_running{true};
mutex        g_speech_mutex;
string       g_last_speech;

// Only used within this file, so it stays file-local.
static atomic<bool> g_song_playing{false};

// Returns the project root directory, resolved at runtime from the executable's
// own location (which lives at <project>/build/spinning_fish). This keeps the
// resource paths below working no matter where the project folder is moved,
// without hardcoding an absolute path.
static string project_dir() {
    char buf[PATH_MAX];
    ssize_t n = readlink("/proc/self/exe", buf, sizeof(buf) - 1);
    if (n <= 0)
        return ".";
    buf[n] = '\0';
    string path(buf);                             // <project>/build/spinning_fish
    for (int up = 0; up < 2; ++up) {              // strip the exe name, then "build"
        size_t slash = path.find_last_of('/');
        path = (slash == string::npos) ? "." : path.substr(0, slash);
    }
    return path;                                  // <project>
}

// Continuously captures microphone audio and runs PocketSphinx keyword
// spotting. Runs on its own thread so it doesn't block the camera/display
// loop. Whenever one of the keyphrases in keywords.list is spotted it
// updates g_last_speech and prints to stdout.
void speech_recognition_loop() {
    ps_config_t *config = ps_config_init(NULL);
    if (config == nullptr) {
        cerr << "[speech] Failed to create PocketSphinx configuration." << endl;
        return;
    }
    // Fill in the default acoustic model (hmm), language model (lm) and
    // dictionary paths from the installed model directory. Without this the
    // decoder has no -hmm and ps_init() fails ("Acoustic model ... not specified").
    ps_default_search_args(config);

    ps_decoder_t *decoder = ps_init(config);
    if (decoder == nullptr) {
        cerr << "[speech] Failed to initialize PocketSphinx decoder." << endl;
        ps_config_free(config);
        return;
    }

    // Keyword spotting: load keyphrases + thresholds from the file and make
    // that the active search. Edit keywords.list to change the commands.
    string kwfile = project_dir() + "/audio/keywords.list";
    if (ps_add_kws(decoder, "kws", kwfile.c_str()) < 0) {
        cerr << "[speech] Failed to load keyword file." << endl;
        ps_free(decoder);
        ps_config_free(config);
        return;
    }
    ps_activate_search(decoder, "kws");

    // Open the default microphone via PulseAudio: 16-bit native-endian,
    // mono, at the decoder's expected sample rate (16 kHz).
    pa_sample_spec ss;
    ss.format = PA_SAMPLE_S16NE;
    ss.channels = 1;
    ss.rate = ps_config_int(config, "samprate");

    int err = 0;
    pa_simple *s = pa_simple_new(NULL, "camera_test", PA_STREAM_RECORD, NULL,
                                 "speech", &ss, NULL, NULL, &err);
    if (s == nullptr) {
        cerr << "[speech] Failed to connect to PulseAudio: "
             << pa_strerror(err) << endl;
        ps_free(decoder);
        ps_config_free(config);
        return;
    }

    // Connect to the Arduino for servo control (optional; speech still works
    // without it if the board isn't plugged in).
    serial_open("/dev/ttyACM0");

    cerr << "[speech] Listening on the default microphone..." << endl;

    // Keyword spotting streams one continuous utterance and we poll for a
    // spotted keyphrase. Read the mic in fixed chunks (~128 ms @ 16 kHz).
    const size_t CHUNK = 2048;
    vector<int16_t> buf(CHUNK);

    ps_start_utt(decoder);
    while (g_running) {
        if (pa_simple_read(s, buf.data(),
                           CHUNK * sizeof(buf[0]), &err) < 0) {
            cerr << "[speech] Error in pa_simple_read: "
                 << pa_strerror(err) << endl;
            break;
        }
        if (ps_process_raw(decoder, buf.data(), CHUNK, 0, 0) < 0) {
            cerr << "[speech] ps_process_raw() failed" << endl;
            break;
        }
        const char *hyp = ps_get_hyp(decoder, NULL);
        if (hyp != nullptr && *hyp != '\0') {
            // KWS hypotheses come back with a trailing space (e.g. "dance "),
            // so trim it before comparing or the == check silently fails.
            string keyword(hyp);
            while (!keyword.empty() && isspace((unsigned char)keyword.back()))
                keyword.pop_back();

            {
                lock_guard<mutex> lock(g_speech_mutex);
                g_last_speech = keyword;
            }
            cout << "[speech] Keyword: " << keyword << endl;

            // "dance": play the song (once) and start the servo sweeping.
            if (keyword == "dance") {
                if (!g_song_playing.exchange(true)) {
                    // Single-quote the path for the shell (it contains parens).
                    string cmd = "paplay '" + project_dir() +
                                 "/Caramell_-_Caramelldansen_(mp3.pm).wav'";
                    thread([cmd]{
                        std::system(cmd.c_str());
                        g_song_playing = false;                // clear when it finishes
                    }).detach();
                }
                if (!g_servo_sweeping.exchange(true))
                    thread(servo_sweep_loop).detach();
            }

            // "stop": halt the music and stop the servo sweep (it centers itself).
            if (keyword == "stop") {
                std::system("pkill paplay");   // harmless if nothing is playing
                g_servo_sweeping = false;
            }

            // Reset the utterance so the same keyword can fire again.
            ps_end_utt(decoder);
            ps_start_utt(decoder);
        }
    }
    g_servo_sweeping = false;   // stop the sweep thread before closing the port
    this_thread::sleep_for(chrono::milliseconds(50));
    ps_end_utt(decoder);
    pa_simple_free(s);
    ps_free(decoder);
    ps_config_free(config);
    serial_close();
    cerr << "[speech] Speech thread stopped." << endl;
}
