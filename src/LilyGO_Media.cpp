#include "LilyGO_Media.h"
#include <vector>

LilyGOMedia::LilyGOMedia()
    : _callback(nullptr),
      _user(nullptr),
      _interval(33),
      _lastFrameTime(0),
      _frames(0),
      _ready(false),
      _paused(false) {
}

bool LilyGOMedia::begin() {
    // Official T-HMI pin definitions: SD_MMC_DATA0=13, CMD=11, CLK=12.
    if (!SD_MMC.setPins(12, 11, 13)) {
        setError("SD_MMC.setPins failed");
        return false;
    }

    // T-HMI SD interface is used in 1-bit mode.
    if (!SD_MMC.begin("/sdcard", true, false)) {
        setError("SD card mount failed. Check card format and pins.");
        return false;
    }

    if (SD_MMC.cardType() == CARD_NONE) {
        setError("No SD card detected");
        return false;
    }

    _ready = true;
    _error = "";
    return true;
}

bool LilyGOMedia::open(const char *path) {
    if (!_ready) {
        setError("Call begin() before open()");
        return false;
    }

    if (_file) {
        _file.close();
    }

    _file = SD_MMC.open(path, FILE_READ);
    if (!_file || _file.isDirectory()) {
        setError("Could not open video file");
        return false;
    }

    _frames = 0;
    _paused = false;
    _lastFrameTime = 0;
    _error = "";
    return true;
}

void LilyGOMedia::setFrameCallback(FrameCallback callback, void *user) {
    _callback = callback;
    _user = user;
}

void LilyGOMedia::setFrameInterval(uint32_t intervalMs) {
    _interval = intervalMs;
}

void LilyGOMedia::pause() {
    _paused = true;
}

void LilyGOMedia::resume() {
    _paused = false;
}

void LilyGOMedia::stop() {
    if (_file) {
        _file.close();
    }
    _paused = false;
}

bool LilyGOMedia::isReady() const { return _ready; }
bool LilyGOMedia::isOpen() const { return (bool)_file; }
bool LilyGOMedia::isPaused() const { return _paused; }
uint32_t LilyGOMedia::frameCount() const { return _frames; }
const char *LilyGOMedia::lastError() const { return _error.c_str(); }

void LilyGOMedia::setError(const char *message) {
    _error = message;
    Serial.println(_error);
}

bool LilyGOMedia::loop() {
    if (!_ready || !_file || _paused || !_callback) {
        return false;
    }

    const uint32_t now = millis();
    if (_lastFrameTime != 0 && (uint32_t)(now - _lastFrameTime) < _interval) {
        return false;
    }

    if (!readNextJpeg()) {
        if (_file && _file.available() == 0) {
            _file.close();
        }
        return false;
    }

    _lastFrameTime = now;
    return true;
}

bool LilyGOMedia::readNextJpeg() {
    // Find JPEG Start Of Image marker FF D8.
    int previous = -1;
    int value = -1;

    while (_file.available()) {
        value = _file.read();
        if (previous == 0xFF && value == 0xD8) {
            break;
        }
        previous = value;
    }

    if (previous != 0xFF || value != 0xD8) {
        return false;
    }

    // Collect one JPEG until End Of Image marker FF D9.
    // 256 KB cap prevents runaway allocation on a damaged/non-MJPEG file.
    static const size_t MAX_JPEG_SIZE = 256 * 1024;
    uint8_t previousByte = 0xFF;
    std::vector<uint8_t> jpeg;
    jpeg.reserve(48 * 1024);
    jpeg.push_back(0xFF);
    jpeg.push_back(0xD8);

    while (_file.available()) {
        int next = _file.read();
        if (next < 0) break;

        jpeg.push_back((uint8_t)next);

        if (jpeg.size() > MAX_JPEG_SIZE) {
            setError("JPEG frame exceeds 256 KB; lower video resolution/quality");
            return false;
        }

        if (previousByte == 0xFF && next == 0xD9) {
            if (_callback) {
                _callback(jpeg.data(), jpeg.size(), _user);
            }
            ++_frames;
            return true;
        }

        previousByte = (uint8_t)next;
    }

    setError("Incomplete JPEG frame at end of file");
    return false;
}
