# To do

Known gaps, to come back to. Newest at the top of each section.

## Cameras

- **Brightness and colour.** Pictures from both cameras look dim and the colours are off.
  - The tuning files (`rootfs/camera/s5k3l6.yaml`, `s5k5e9.yaml`, installed to
    `/usr/share/libcamera/ipa/simple/`) fix the black level at 64 (10-bit). They also add a
    colour matrix that was not measured: a typical phone-sensor matrix.
  - Still to do:
    - Measure a real CCM (and AWB behaviour) for each sensor, e.g. from shots of a grey card or
      colour chart.
    - Check the AGC target and speed: the simple IPA moves the exposure at most ~6–15% per
      stats frame.
    - Add libcamera camera-sensor helpers for s5k3l6/s5k5e9. Without them the IPA treats gain
      codes as linear (32–512) and warns "Failed to create camera sensor helper".
    - Possibly add sensor properties/delays: "No static properties available".
  - Judge it in a lit room. Earlier raw tests in the dark showed only the black level.
- **Dropped video frames.** About 47 dropped in a 12 s 720p recording. x264 runs on the CPU;
  there is no Venus encoder for msm8953 in mainline. Look at the encoder preset/threads, and at
  doing the RGB→YUV conversion on the GPU.
- **libcamera picks the full 4208×3120 sensor mode even for the 1080p/720p preview**, so the
  binned 60/120 fps modes go unused.
- **Autofocus.** The rear module's VCM actuator has no driver yet.
- **Flash LED.** The PMI632 flash is not wired up.
