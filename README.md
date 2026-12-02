# LilyGO_Media 0.1.0

A first-stage Arduino library for the **LILYGO T-HMI (ESP32-S3)**. It mounts the onboard SD card and extracts individual JPEG frames from a raw MJPEG stream. Each frame is passed to a callback so the project can use its existing LovyanGFX display setup and JPEG decoder.

## Important limits of this first version

- Supports **raw MJPEG**: a file containing JPEG frames concatenated one after another (`FF D8 ... FF D9`).
- Does **not** parse MP4, AVI, or an AVI-wrapped MJPEG file.
- Does **not yet draw frames on the display**. The callback is the integration point for the user's existing LovyanGFX/JPEG decoder.
- Audio is intentionally not implemented because the user selected no audio hardware.
- Maximum JPEG frame size is 256 KB in this initial version.

## Hardware pin mapping

The SD_MMC pin mapping below is taken from the official LILYGO T-HMI repository `examples/power_on/pins.h`:
- CLK: GPIO12
- CMD: GPIO11
- D0: GPIO13

The library mounts the card in 1-bit SD_MMC mode.

## Install

1. Close Arduino IDE.
2. Extract the `LilyGO_Media` folder from the ZIP.
3. Copy the whole folder into:
   `Documents/Arduino/libraries/`
4. Start Arduino IDE.
5. Open `examples/01_SD_MJPEG_Test/01_SD_MJPEG_Test.ino` from the installed library folder.

## Arduino IDE board settings

Use the settings documented by LILYGO for T-HMI:
- Board: ESP32S3 Dev Module
- ESP32 Arduino core: **2.0.5 or newer, but below 3.0** (as specified by LILYGO)
- USB CDC On Boot: Enabled
- CPU Frequency: 240 MHz
- Flash Mode: QIO 80 MHz
- Flash Size: 16 MB
- Partition Scheme: Huge APP (3MB No OTA/1MB SPIFFS)
- PSRAM: OPI PSRAM
- USB Mode: Hardware CDC and JTAG
- Upload Mode / JTAG: Integrated USB JTAG where available

Do not update the board core or bundled display libraries during the first test; keep the known-good versions used by the official T-HMI package.

## Prepare the SD card

1. Format the card as FAT32.
2. Copy a **raw MJPEG** file to the card root.
3. Name it exactly `sample.mjpg`.
4. Insert the card into the T-HMI.

A normal `.mp4` file will not work. A `.mjpg` extension alone does not convert a video; the file contents must actually be concatenated JPEG frames.

## First test

1. Connect T-HMI by USB.
2. Select the correct COM port.
3. Upload the example.
4. Open Serial Monitor at 115200 baud.
5. Expected output includes `SD card mounted` and repeated `JPEG frame ... bytes` messages.

If mounting fails, check the card format and use the exact T-HMI board variant. Do not change SD pins at random.

## API

```cpp
LilyGOMedia media;

media.setFrameCallback(onJpegFrame);
media.setFrameInterval(33); // milliseconds between frames
media.begin();
media.open("/sample.mjpg");

void loop() {
    media.loop();
}
```

The callback signature is:

```cpp
void onJpegFrame(const uint8_t *jpeg, size_t length, void *user);
```

Use the callback to decode the JPEG and push the decoded pixels to the display with the already-working LovyanGFX configuration. Send your current working T-HMI/LovyanGFX sketch to add that exact display callback without guessing your LCD configuration.

## Controls

- `media.pause();`
- `media.resume();`
- `media.stop();`
- `media.frameCount();`
- `media.isOpen();`
- `media.lastError();`
