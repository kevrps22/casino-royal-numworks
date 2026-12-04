#!/usr/bin/env bash
# Touches au hasard dans le simulateur (AddressSanitizer + UBSan actifs).
set -e
cd "$(dirname "$0")/.."
mkdir -p build/fuzz
for seed in $(seq 1 ${1:-32}); do
  script=$(python3 -c "
import random
r = random.Random($seed)
menu = ['W2', 'W80'] + ['R'] * (($seed - 1) % 16) + ['OK']
keys = ['L','R','U','D','OK','OK','OK','EXE','PLUS','MINUS','DEL','TOOL','W20','W90']
if $seed > 16: keys.append('BACK')
print(' '.join(menu + [r.choice(keys) for _ in range(900)]))")
  ./build/casino-sim --script "$script" build/fuzz || { echo "ÉCHEC graine $seed"; exit 1; }
  echo "graine $seed OK"
done
