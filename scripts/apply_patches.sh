#!/usr/bin/env bash
# apply_patches.sh — Apply or re-export VesperaOS patches against the jdk8u submodule.
#
# Usage:
#   ./scripts/apply_patches.sh           # Apply patches/jdk8u-vespera.patch into jdk8u/
#   ./scripts/apply_patches.sh --check   # Check whether patch is already applied or applies cleanly
#   ./scripts/apply_patches.sh --export  # Re-export current `git -C jdk8u diff` to patches/jdk8u-vespera.patch

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "${SCRIPT_DIR}/.." && pwd)"
JDK_DIR="${ROOT_DIR}/jdk8u"
PATCH_FILE="${ROOT_DIR}/patches/jdk8u-vespera.patch"

if [[ ! -d "${JDK_DIR}/.git" && ! -f "${JDK_DIR}/.git" ]]; then
    echo "ERROR: jdk8u submodule not initialized. Run: git submodule update --init" >&2
    exit 1
fi

case "${1:-apply}" in
    --export)
        mkdir -p "${ROOT_DIR}/patches"
        git -C "${JDK_DIR}" diff > "${PATCH_FILE}"
        echo "==> Exported jdk8u patches to ${PATCH_FILE} ($(wc -l < "${PATCH_FILE}") lines)"
        ;;
    --check)
        if git -C "${JDK_DIR}" apply --reverse --check "${PATCH_FILE}" 2>/dev/null; then
            echo "==> Patch is already applied."
        elif git -C "${JDK_DIR}" apply --check "${PATCH_FILE}" 2>/dev/null; then
            echo "==> Patch is NOT applied yet, and applies cleanly."
        else
            echo "ERROR: Patch neither applies cleanly nor appears applied." >&2
            exit 1
        fi
        ;;
    apply|"")
        if [[ ! -f "${PATCH_FILE}" ]]; then
            echo "ERROR: Patch file not found: ${PATCH_FILE}" >&2
            exit 1
        fi
        if git -C "${JDK_DIR}" apply --reverse --check "${PATCH_FILE}" 2>/dev/null; then
            echo "==> VesperaOS jdk8u patch is already applied."
            exit 0
        fi
        echo "==> Applying ${PATCH_FILE} to ${JDK_DIR}..."
        git -C "${JDK_DIR}" apply "${PATCH_FILE}"
        echo "==> Done."
        ;;
    *)
        echo "Usage: $0 [--check | --export]" >&2
        exit 1
        ;;
esac
