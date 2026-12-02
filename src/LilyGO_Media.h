#pragma once

#include <Arduino.h>
#include <FS.h>
#include <SD_MMC.h>

class LilyGOMedia {
public:
    using FrameCallback = void (*)(const uint8_t *jpeg, size_t length, void *user);

    LilyGOMedia();

    // LILYGO T-HMI SD_MMC pins from the official LilyGO pin definition:
    // CLK=GPIO12, CMD=GPIO11, D0=GPIO13. Uses 1-bit SD mode.
    bool begin();

    // Open a raw MJPEG file: concatenated JPEG images (FF D8 ... FF D9).
    bool open(const char *path);

    // Call repeatedly from loop(). A frame is delivered when frameIntervalMs elapsed.
    // Returns true when a frame was delivered.
    bool loop();

    void setFrameCallback(FrameCallback callback, void *user = nullptr);
    void setFrameInterval(uint32_t intervalMs);
    void pause();
    void resume();
    void stop();

    bool isReady() const;
    bool isOpen() const;
    bool isPaused() const;
    uint32_t frameCount() const;
    const char *lastError() const;

private:
    File _file;
    FrameCallback _callback;
    void *_user;
    uint32_t _interval;
    uint32_t _lastFrameTime;
    uint32_t _frames;
    bool _ready;
    bool _paused;
    String _error;

    bool readNextJpeg();
    void setError(const char *message);
};
