#include <LilyGO_Media.h>

LilyGOMedia media;

void onJpegFrame(const uint8_t *jpeg, size_t length, void *user) {
    // This first test verifies SD access and MJPEG frame extraction.
    // Next, connect this callback to your working LovyanGFX JPEG decoder.
    Serial.printf("JPEG frame %lu: %u bytes\n",
                  (unsigned long)media.frameCount() + 1,
                  (unsigned int)length);
}

void setup() {
    Serial.begin(115200);
    delay(1000);

    Serial.println("\nLILYGO T-HMI - LilyGO_Media SD/MJPEG test");

    media.setFrameCallback(onJpegFrame);
    media.setFrameInterval(33); // about 30 frames/second

    if (!media.begin()) {
        Serial.print("SD ERROR: ");
        Serial.println(media.lastError());
        return;
    }

    Serial.printf("SD card mounted. Size: %llu MB\n",
                  SD_MMC.cardSize() / (1024ULL * 1024ULL));

    // Put a raw MJPEG file named sample.mjpg in the root of the SD card.
    if (!media.open("/sample.mjpg")) {
        Serial.print("VIDEO ERROR: ");
        Serial.println(media.lastError());
        return;
    }

    Serial.println("Video opened. Reading frames...");
}

void loop() {
    media.loop();

    if (!media.isOpen()) {
        static bool reported = false;
        if (!reported) {
            Serial.printf("Finished. Frames read: %lu\n",
                          (unsigned long)media.frameCount());
            reported = true;
        }
    }
}
