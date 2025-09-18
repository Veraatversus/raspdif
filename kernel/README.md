raspdif_gpio kernel module (PoC)

This is a minimal kernel module that toggles a GPIO line at a configurable frequency using the high-resolution timer (hrtimer).

Purpose
- Proof-of-concept: provide a kernel-space toggler for experimentation with S/PDIF bitstream generation on a GPIO pin.
- NOT a production S/PDIF driver. Real S/PDIF needs precise timing, DMA, and careful bit/timing generation and should use dedicated hardware or a thoroughly tested kernel driver.

Build
  cd kernel
  make

Install
  sudo insmod raspdif_gpio.ko gpio_num=21 frequency=44100

Notes
- Use GPIO BCM numbering (default 21). On Raspberry Pi, change pinmux or ensure you have rights to control the pin.
- frequency is the square-wave frequency in Hz. The module toggles the GPIO every half-period. A 44.1kHz frequency will toggle at 44.1kHz (square wave 50% duty) — this is only a PoC and will not produce a valid S/PDIF waveform.
- To remove the module:
  sudo rmmod raspdif_gpio

Limitations & next steps
- S/PDIF is a complex encoded serial stream (biphase-mark) that requires precise timing at bit-level. A real kernel driver should use DMA (PCM hardware, DMA controller) and generate the exact bitstream.
- If you want, I can extend this PoC to use DMA and try to generate proper biphase-mark S/PDIF frames, but that is a larger task and requires careful hardware integration and testing.
