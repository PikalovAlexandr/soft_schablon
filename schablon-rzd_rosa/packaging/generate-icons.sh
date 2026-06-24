#!/usr/bin/env bash
# Генерация PNG-иконок из metainfo/rosa.schablon-rzd.svg
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
SVG="$ROOT/metainfo/rosa.schablon-rzd.svg"

if command -v rsvg-convert >/dev/null 2>&1; then
  CONVERT=(rsvg-convert -b none)
elif command -v inkscape >/dev/null 2>&1; then
  CONVERT=()
else
  echo "Нужен rsvg-convert или inkscape для генерации PNG"
  exit 1
fi

render() {
  local size="$1"
  local out="$ROOT/resources/icons/hicolor/${size}x${size}/apps/rosa.schablon-rzd.png"
  mkdir -p "$(dirname "$out")"
  if [[ ${#CONVERT[@]} -gt 0 ]]; then
    "${CONVERT[@]}" -w "$size" -h "$size" -o "$out" "$SVG"
  else
    inkscape "$SVG" -w "$size" -h "$size" -o "$out"
  fi
  echo "  $out"
}

echo "=== Иконки из $SVG ==="
for size in 16 32 48 64 128 192 256 512; do
  render "$size"
done
echo "=== Готово ==="
