#!/usr/bin/env bash
# Set IRQ affinity for PCM/DMA related IRQs to a specific CPU mask
set -euo pipefail

if [ $# -lt 1 ]; then
  echo "Usage: $0 <cpu_mask_hex> [irq_name_substring]"
  exit 1
fi

CPUMASK=$1
SUBSTR=${2:-pcm}

echo "Setting IRQ affinity for IRQs matching '$SUBSTR' to mask $CPUMASK"

for irq in /proc/irq/*; do
  if grep -qi "$SUBSTR" "$irq"/description 2>/dev/null; then
    NUM=$(basename "$irq")
    echo "$CPUMASK" > "$irq"/smp_affinity || echo "Failed to write affinity for IRQ $NUM"
    echo "Set IRQ $NUM"
  fi
done
