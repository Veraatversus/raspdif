# raspdif - Raspberry Pi S/PDIF
S/PDIF audio output on the Raspberry Pi without a HAT.

raspdif provides a native ALSA device for S/PDIF audio output. Samples are encoded and transmitted as S/PDIF data on GPIO21 (Pin 40 on J8). For older boards or other pin configurations, see [Alternative GPIO](#alternative-gpio).

**Table of Contents**
- [Compiling](#compiling)
- [ALSA Configuration](#alsa-configuration)
- [Signal Level](#signal-level)
- [Alternative GPIO](#alternative-gpio)
- [Optical TOSLINK Output](#optical-toslink-output)

## Compiling
### Prerequisites
* clang
* libasound2-dev - Required for compiling the ALSA plugin.
* Raspberry Pi OS

Install the necessary packages
```
sudo apt-get install build-essential clang git libasound2-dev
```

Simply run `make`. No configuration is currently required.
```
make
```
Install to the standard location (`/usr/local/bin` and ALSA plugin directory)
```
sudo make install
```

## ALSA Configuration
ALSA can be configured to use raspdif seamlessly. Any application that supports ALSA will then output via raspdif. This also allows access to other ALSA plugins such as `softvol`.

The [example configuration](asound.conf) can be used either in `/etc/asound.conf` for a system-wide configuration or in `~/.asoundrc` for a user configuration.
```
# /etc/asound.conf
# This file configures the native raspdif ALSA plugin.

# 1. Define the low-level hardware device with our native plugin.
#    Here we can pass options to the plugin.
pcm.raspdif_hw {
    type raspdif
    # Optional: Uncomment the following line to use the alternate GPIO pin (GPIO31)
    # gpio "alt"
}

# 2. Create a plug layer over the hardware device.
#    This allows automatic sample rate and format conversion,
#    making the device compatible with a wider range of applications.
pcm.raspdif {
  type plug
  slave.pcm "raspdif_hw"
  hint {
    description "S/PDIF output via raspdif plugin"
  }
}

# 3. Set raspdif as the default output device for all applications.
pcm.!default {
    type plug
    slave.pcm "raspdif"
}
```

A raspdif device should now be visible with `aplay -L`.
```
$ aplay -L
null
    Discard all samples (playback) or generate zero samples (capture)
default
    S/PDIF output via raspdif plugin
raspdif
    S/PDIF output via raspdif plugin
```

## The `raspdif` Tool
The `raspdif` tool is a command-line program primarily intended for debugging and advanced use cases. It reads raw PCM data from stdin or from a file and outputs it to the S/PDIF output.

### Command Line Arguments
```
Usage: raspdif [OPTION...]

  -i, --input=INPUT_FILE     Read data from file instead of stdin.
  -r, --rate=RATE            Set audio sample rate. Default: 44.1 kHz
  -f, --format=FORMAT        Set audio sample format to s16le or s24le. Default: s16le
  -k, --no-keep-alive        Don't send silent noise during underrun.
  -d, --disable-pcm-on-idle  Disable PCM during underrun.
  -v, --verbose              Enable debug messages.
      --alt-gpio             Use alternate GPIO pin (GPIO31).
      --buffer-size=SIZE     Set the buffer size in frames.
      --buffer-count=COUNT   Set the number of buffers.
  -?, --help                 Give this help list
      --usage                Give a short usage message
  -V, --version              Print program version
```

## Signal Level
The S/PDIF specification requires 0.5 Vpp when 75 ohms are connected to the output. To achieve these levels from the Raspberry Pi's nominal 3.3V signaling, a simple resistive divider can be built with a 390-ohm resistor in series with the output.

![Resistive Divider](raspdif_divider.png)

However, my DAC and receiver had no problem receiving the full 3.3V signal. Use at your own risk.

## Alternative GPIO
raspdif can be configured to output on GPIO31 instead of the default GPIO21. On Rev 2 boards, GPIO31 is located on the P5 header.

To do this, add the `gpio "alt"` option to the `raspdif_hw` definition in your `asound.conf`.

## Optical TOSLINK Output
Thanks to @tlalexander.
> I found that if you connect a red LED and a resistor (I used about 600 ohms) to the output pin and ground, this works for optical audio output.
