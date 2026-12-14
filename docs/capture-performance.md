# Still photo capture

**SAVED means the shutter is ready again.** A normal tap captures one photo. There is no burst queue. The camera can miss a tap that begins and ends while it shows SAVING, so wait for SAVED before pressing B again.

## From button press to the next shot

1. **Press and release.** The [Camera app](../src/apps/cine_camera_app.cpp) lights the shutter icon on B press. Release produces a tap and the CAPTURE caption. Holding B for video remains a separate gesture.
2. **Secure the exposure.** The [capture session](../src/services/cine_camera.cpp) switches from a 320×240 preview source to 2048×1536. It checks the frame timestamp, dimensions, and JPEG structure, then samples exposure for metadata. The flash starts after the sensor has captured the frame. The app requests haptics when the flash transfer finishes and starts shutter audio as storage begins.
3. **Save and restore.** During SAVING, a worker writes the JPEG, records ownership, and writes the JSON sidecar. The UI handles sound and the flash fade. Once the cue and JPEG write are both complete, the UI returns the sensor frame and restores preview mode. This can overlap the remaining storage work.
4. **Finish the shot.** The UI waits for the worker, handles local upload admission, and checks the two-frame exposure guard. It paints SAVED directly and lets input run before decoding another preview. The live preview can arrive slightly later. Network transfer happens separately.

The worker borrows the existing shared task stack. If the stack is busy or startup fails, the same write runs synchronously. The display and SD card share SPI. During audio, the fade skips a busy transfer and retries between audio buffers. After playback it can wait for the bus.

## Storage and failure handling

- [Photo storage](../src/services/photo_storage.cpp) inserts EXIF when available, preserving the sensor's original compressed bytes. The [QS8 setting](cine-jpeg-compression-study.md), color processing, and frame freshness checks stay intact.
- The [SD writer](../src/hal/hal_sd.cpp) creates the JPEG exclusively, releases SPI between chunks of up to 8 KiB, and checks every write, `fsync`, and close. On failure it attempts to remove only the partial JPEG it created. A write failure must never produce SAVED.
- Ownership handling and the best-effort JSON sidecar finish before confirmation. Their success is separate from JPEG durability. A metadata failure leaves the original intact. A preview restart failure takes the UI to an error screen even if the JPEG was saved.
- Local upload admission includes the on-card backlog when the active queue is full. SAVED does not guarantee cloud delivery. A reported admission failure displays SAVED / NOT QUEUED. The setup tutorial defers upload admission until review.

## Measurements from December 14, 2026

Each build had 20 measured shots on the same ESP32-S3 N16R8 rev-4 device and SD card, with Camera open, Sunny selected, automatic exposure, and the account signed out. Timings start when software detects the B tap on release. Figures are milliseconds. The first three columns of timings are medians. The final column is the 19th sorted observation for the ready build.

| Milestone | Original | Early SAVED | Ready at SAVED | Ready p95 |
| --- | ---: | ---: | ---: | ---: |
| CAPTURE displayed | — | 16 | 12 | 111 |
| Full-resolution frame validated | 471 | 448 | 489 | 594 |
| Flash transfer complete | 564 | 506 | 548 | 651 |
| JPEG closed | 1,304 | 756 | 820 | 925 |
| SAVED displayed | 2,021 | 798 | 1,704 | 1,830 |
| Next input dispatch opportunity | 2,047 | 1,842 | 1,727 | 1,853 |
| First fresh preview decoded | 2,114 | 1,887 | 1,754 | 1,879 |
| Gap from SAVED to dispatch | 26 | 1,034 | 23 | 25 |

The original was the fork at `f6f20ce`, based on upstream v1.0.18. Its timer followed an unchecked close. The two optimized builds checked sync and close. The early experiment confirmed immediately after the JPEG write, leaving about a second of blocked input behind the message. The selected design finished sooner overall and kept that gap between 22 and 26 ms. Gaps were calculated per shot before taking the median.

The first run filled the active queue after 14 shots. All early-confirmation shots used overflow indexing. In the selected run, the first shot filled the final slot and the remaining 19 used overflow indexing. Scene, JPEG size, and directory contents varied. The early run resumed after a host interruption and excluded one incomplete record.

Display timings mark completion of a software transfer. In the selected run the first audio buffer reached I2S a median 26 ms after the flash transfer. These tests did not measure physical speaker, motor, or panel onset, signed-in performance, or power-cut survival. Temporary timing probes were removed. These numbers predate the final code cleanup in `3647768`.

## Checking future changes

Run the [fork checks](../CONTRIBUTING.md#local-fork-development) first. On hardware, verify that an immediate tap after each SAVED produces a distinct photo and that the preview resumes. Exercise muted audio and a full upload queue. Read back the JPEG and sidecar, check EXIF and the recorded quality scale, and compare dimensions, quantization tables, and 4:2:2 sampling with a known-good capture.

For a timing comparison, record tap detection, checked JPEG close, caption transfer, first input sample, next dispatch opportunity, and first decoded preview separately. Keep queue occupancy and card contents comparable. The original test used temporary firmware timestamps and USB-driven button inputs. Host command round-trip time includes USB latency.
