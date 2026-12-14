# thesephist/kami-os

Personal fork of [kamiOS](https://github.com/Origami-Computing/origami-firmware-public), based on upstream v1.0.18 (`6d92ec4`). See the [upstream README](UPSTREAM_README.md) for device features, flash layout, and recovery.

## What changes on the camera

The fork makes still photos faster and keeps **SAVING** on screen until the camera can take another shot. The shutter icon lights on press. On a tap, the camera secures a fresh frame before firing the flash, haptics, and sound. The second core writes the original sensor JPEG while the UI plays the shutter cue and restores preview mode.

On a rev-4 Kami, median time from tap to **SAVED** fell from 2.02 s to 1.70 s. The next input dispatch followed about 23 ms later. A quick tap entirely within SAVING can still be missed. See [capture performance](docs/capture-performance.md) for measurements, failure handling, and the tradeoffs.

The unified Camera, QVGA preview, 3MP QS8 capture, [auto exposure](docs/cine-camera-auto-exposure.md), [color profiles](docs/cine-color-modes.md), video, and gallery are shared with upstream. The fork preserves the sensor’s compressed image data.

## Building and updating

Follow [local setup and checks](CONTRIBUTING.md#local-fork-development) before running `./build.sh`. The optional `./build.sh --diagnostics` target enables rotary encoder tracing. Both builds use the same camera pipeline.

**Installing an official OTA update replaces this fork on the device.** Even an official release with the same version number can be offered over a custom build. Checking for updates is safe. Installation requires confirmation. To keep the fork’s changes, merge upstream into the fork and install the rebuilt custom firmware over USB. [Normal OTA updates](UPSTREAM_README.md#how-ota-works) preserve settings and SD photos.

## Engineering notes

- [JPEG compression study](docs/cine-jpeg-compression-study.md) and [aggregate results](docs/cine-jpeg-compression-results.json)
- [Archived camera reviews and validation](docs/archive/README.md) from before the unified Camera

Local build artifacts, captures, and device records stay outside Git. Upstream and third-party licenses remain applicable. See [LICENSE](LICENSE) and [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
