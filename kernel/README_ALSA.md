raspdif ALSA kernel PoC

This module provides a minimal ALSA PCM device skeleton. It does NOT output real S/PDIF data yet. It's a starting point to implement an ALSA PCM driver that integrates with the existing raspdif GPIO/DMA code.

Build
  cd kernel
  make

Install
  sudo insmod raspdif_alsa.ko

Testing
- After loading, list ALSA cards:
  aplay -l
- You can try to open the PCM with aplay using a hw device or plug with the newly registered card (card name: raspdif_card).

Next steps to implement real S/PDIF
- Implement proper buffer management and pointer tracking in `.pointer()` and `.trigger()`.
- Use DMA (bcm283x DMA controller) to feed a GPIO toggling hardware driver or PCM peripheral.
- Implement frame/biphase-mark encoding of PCM samples to S/PDIF bitstream.
- Provide user controls for sample rate / channel status etc.

Notes
- Kernel development/testing requires a Raspberry Pi with headers and correct kernel headers installed.
- This PoC is intentionally small and synchronous to make it easy to iterate on the integration work.
