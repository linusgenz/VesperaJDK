#!/usr/bin/env bash
# build_host_jre.sh — Build the Linux-host OpenJDK 8 Zero image once to extract:
#   1. Platform-independent JRE class libraries (rt.jar, charsets.jar, jce.jar, ...)
#   2. Generated JDK JNI headers (gensrc_headers/)
#   3. Generated HotSpot Zero headers (jvmti.h, jvmtiEnv.hpp, ...)
#
# Usage:
#   ./scripts/build_host_jre.sh [/path/to/boot-jdk8]

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "${SCRIPT_DIR}/.." && pwd)"
JDK_SRC="${ROOT_DIR}/jdk8u"
HOST_OUT="${ROOT_DIR}/host-image"

BOOT_JDK="${1:-${BOOT_JDK:-}}"
if [[ -z "${BOOT_JDK}" ]]; then
    for candidate in \
        /usr/lib/jvm/java-8-openjdk-amd64 \
        /usr/lib/jvm/java-1.8.0-openjdk-amd64 \
        /usr/lib/jvm/temurin-8-jdk-amd64; do
        if [[ -x "${candidate}/bin/javac" ]]; then
            BOOT_JDK="${candidate}"
            break
        fi
    done
fi

if [[ -z "${BOOT_JDK}" || ! -x "${BOOT_JDK}/bin/javac" ]]; then
    echo "ERROR: No JDK 8 boot-jdk found." >&2
    echo "Install it via:" >&2
    echo "  sudo apt install openjdk-8-jdk libffi-dev zip unzip autoconf build-essential \\" >&2
    echo "    libfreetype6-dev libcups2-dev libx11-dev libxext-dev libxrender-dev libxtst-dev libxt-dev libasound2-dev" >&2
    echo "Or pass a JDK 8 path explicitly: $0 /path/to/jdk8" >&2
    exit 1
fi

echo "==> Using Boot JDK: ${BOOT_JDK}"
"${BOOT_JDK}/bin/java" -version

BUILD_CONF="linux-x86_64-normal-zero-release"
BUILD_DIR="${JDK_SRC}/build/${BUILD_CONF}"

pushd "${JDK_SRC}" >/dev/null

if [[ ! -f "${BUILD_DIR}/spec.gmk" ]]; then
    echo "==> Configuring OpenJDK 8 Zero host build..."
    bash configure \
        --with-boot-jdk="${BOOT_JDK}" \
        --with-jvm-variants=zero \
        --with-debug-level=release \
        --disable-zip-debug-info \
        --with-extra-cflags="-Wno-error -fcommon" \
        --with-extra-cxxflags="-Wno-error -std=gnu++98"
fi

echo "==> Building OpenJDK 8 Zero host images (JOBS=$(nproc))..."
make CONF="${BUILD_CONF}" WARNINGS_ARE_ERRORS="" JOBS="$(nproc)" images

popd >/dev/null

echo "==> Extracting JRE class libraries and generated headers into ${HOST_OUT}..."
rm -rf "${HOST_OUT}"
mkdir -p "${HOST_OUT}/jre/lib" "${HOST_OUT}/jdk/gensrc_headers" "${HOST_OUT}/hotspot/generated"

# 1. Platform-independent JRE lib/ (exclude Linux amd64 native .so binaries)
rsync -a --exclude='amd64/' "${BUILD_DIR}/images/j2re-image/lib/" "${HOST_OUT}/jre/lib/"

# 2. Generated JDK JNI headers
if [[ -d "${BUILD_DIR}/jdk/gensrc_headers" ]]; then
    rsync -a "${BUILD_DIR}/jdk/gensrc_headers/" "${HOST_OUT}/jdk/gensrc_headers/"
fi

# 3. Generated HotSpot Zero headers (jvmtifiles/, jfrfiles/, adfiles/)
HOTSPOT_GEN="${BUILD_DIR}/hotspot/linux_amd64_zero/generated"
if [[ -d "${HOTSPOT_GEN}" ]]; then
    rsync -a --exclude='dependencies/' --exclude='tools/' "${HOTSPOT_GEN}/" "${HOST_OUT}/hotspot/generated/"
else
    echo "WARNING: Expected HotSpot generated dir not found at ${HOTSPOT_GEN}" >&2
    find "${BUILD_DIR}/hotspot" -maxdepth 4 -type d -name generated >&2 || true
fi

echo ""
echo "==> Done! Extracted artifacts:"
du -sh "${HOST_OUT}/jre/lib" "${HOST_OUT}/jdk/gensrc_headers" "${HOST_OUT}/hotspot/generated"
echo "    rt.jar: $(ls -lh "${HOST_OUT}/jre/lib/rt.jar" | awk '{print $5}')"
