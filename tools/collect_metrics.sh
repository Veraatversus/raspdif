#!/usr/bin/env bash
# Collect metrics from journal and /proc for a benchmark run and output CSV
set -euo pipefail

OUT=${1:-metrics.csv}
DURATION=${2:-30}
FIFO=/tmp/spdif_fifo

echo "time_seconds,cpu_usage,underruns,irq_affinity" > "$OUT"

START=$(date +%s)
END=$((START + DURATION))

while [ $(date +%s) -lt $END ]; do
  NOW=$(date +%s)
  # CPU usage (overall) - use top batch mode
  CPU=$(top -bn1 | grep "Cpu(s)" | awk '{print $2+$4}')
  # Underruns: count 'Buffer underrun' messages in journal since start
  UNDERRUNS=$(journalctl -u raspdif --since "-${DURATION}s" | grep -c "Buffer underrun" || true)
  # Example IRQ affinity: just placeholder
  IRQ_AFF=$(cat /proc/irq/*/smp_affinity_list 2>/dev/null | head -n1 || echo "-")

  echo "$((NOW - START)),$CPU,$UNDERRUNS,$IRQ_AFF" >> "$OUT"
  sleep 1
done

echo "Wrote metrics to $OUT"
