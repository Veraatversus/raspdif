#!/usr/bin/env bash
# Simple benchmark/test script for raspdif
# Writes a continuous 16-bit stereo 44.1kHz sine to /tmp/spdif_fifo and tails journal for raspdif messages

set -euo pipefail

FIFO=/tmp/spdif_fifo
RATE=44100
DURATION=${1:-10} # seconds

if [ ! -p "$FIFO" ]; then
  echo "Creating FIFO $FIFO"
  mkfifo -m 666 "$FIFO"
fi

echo "Starting raspdif in background (if not running)."
if ! pgrep -f raspdif >/dev/null; then
  sudo raspdif --input "$FIFO" &
  sleep 1
fi

echo "Generating white noise to FIFO for ${DURATION}s"
# Use ffmpeg to generate a sine wave or noise and pipe raw PCM
ffmpeg -hide_banner -loglevel error -f lavfi -i "sine=frequency=1000:sample_rate=${RATE}:duration=${DURATION}" -f s16le -ac 2 -ar ${RATE} -  > "$FIFO" &

echo "Tailing raspdif journal for 5s"
journalctl -f -n0 -u raspdif --since "-1s" &

wait
