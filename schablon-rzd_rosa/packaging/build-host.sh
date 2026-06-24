#!/usr/bin/env bash
# Сборка на хосте (x86_64 Linux): локальная разработка и запуск без Docker.
#
# Требования: cmake, g++, Qt5 (Core Gui Widgets Qml Quick Network).
# Опционально: qt5-serialport, qtconnectivity (Bluetooth) — см. docs/BLUETOOTH_BUILD.md
#
# Использование:
#   ./packaging/build-host.sh
#   ./packaging/build-host.sh run --emulator
#
# Результат:
#   build/schablon-rzd_rosa
#   build/instdir/bin/schablon-rzd_rosa
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BUILD_DIR="$ROOT/build"
INSTDIR="$BUILD_DIR/instdir"

do_build() {
  echo "=== Сборка на хосте (x86_64, системный Qt5) ==="
  cmake -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE=Release -DRZD_DEBUG_BUILD=ON
  cmake --build "$BUILD_DIR" -j"$(nproc)"
  cmake --install "$BUILD_DIR" --prefix="$INSTDIR"
  echo "=== Готово ==="
  file "$BUILD_DIR/schablon-rzd_rosa"
  ls -la "$INSTDIR/bin/schablon-rzd_rosa"
}

do_run() {
  [[ -x "$BUILD_DIR/schablon-rzd_rosa" ]] || { echo "Сначала: $0"; exit 1; }
  shift
  exec "$BUILD_DIR/schablon-rzd_rosa" "$@"
}

case "${1:-build}" in
  build) do_build ;;
  run)
    shift
    do_run "$@"
    ;;
  *)
    echo "Использование: $0 [build|run [аргументы schablon-rzd_rosa]]"
    exit 1
    ;;
esac
