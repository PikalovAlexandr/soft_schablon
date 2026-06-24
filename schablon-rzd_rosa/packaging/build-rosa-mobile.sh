#!/usr/bin/env bash
# Сборка RPM (aarch64) в Docker для установки на ROSA Mobile.
#
# Использование:
#   ./packaging/build-rosa-mobile.sh
#
# Результат:
#   output/rosa-schablon-rzd-0.1.0-1-rosa2021.15.aarch64.rpm
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
WS_NAME="rosa-schablon-rzd"
DOCKERFILE="$ROOT/.rosa/Dockerfile"
OUTPUT_DIR="$ROOT/output"

echo "=== Docker-образ ${WS_NAME} (arm64) ==="
docker build -t "$WS_NAME" -f "$DOCKERFILE" "$ROOT"

echo "=== RPM aarch64 (эмуляция arm64 на x86, ~10–20 мин) ==="
docker run --rm -i --platform linux/arm64 \
  -v "$ROOT:/home/builder/${WS_NAME}" \
  -v "$ROOT/.ccache:/root/.ccache" \
  -w "/home/builder/${WS_NAME}" \
  "$WS_NAME" \
  env WS_NAME="$WS_NAME" \
  bash -s <<'EOF'
set -euo pipefail
specPath="/home/builder/${WS_NAME}/.rosa/rpm/${WS_NAME}.spec"
rpmPacketVersion=$(grep 'Version:' "$specPath" | cut -d: -f2 | sed 's/^[[:space:]]*//')
rpmReleaseVersion=$(grep '^Release:' "$specPath" | sed 's/Release:[ \t]*//;s/[ \t]*%.*//')
tarballName="${WS_NAME}-${rpmPacketVersion}"
sourceDir="/tmp/${tarballName}"

dnf install -y ninja rsync >/dev/null
ln -sf /usr/bin/ninja /usr/sbin/ninja 2>/dev/null || true

rm -rf "$sourceDir" "/home/builder/${WS_NAME}.tar.gz"
mkdir -p "$sourceDir"
rsync -a \
  --exclude='.git' \
  --exclude='rpm' \
  --exclude='output' \
  --exclude='Release_*' \
  --exclude='Debug_*' \
  --exclude='build' \
  --exclude='build-release' \
  --exclude='.ccache' \
  "/home/builder/${WS_NAME}/" "${sourceDir}/"
tar -C /tmp -zcpf "/home/builder/${WS_NAME}.tar.gz" "$tarballName"

rm -rf /root/rpmbuild/BUILD /root/rpmbuild/BUILDROOT
rpmdev-setuptree
cp "/home/builder/${WS_NAME}.tar.gz" "/root/rpmbuild/SOURCES/${tarballName}.tar.gz"
export DONT_CHECK_ELF_FILES=1
rpmbuild -ba "$specPath"

mkdir -p "/home/builder/${WS_NAME}/output"
cp "/root/rpmbuild/RPMS/aarch64/${tarballName}-${rpmReleaseVersion}"*.aarch64.rpm \
  "/home/builder/${WS_NAME}/output/"
EOF

echo "=== Готово ==="
ls -la "$OUTPUT_DIR/"
file "$OUTPUT_DIR/"*.rpm 2>/dev/null || true
