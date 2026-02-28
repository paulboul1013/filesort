#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
if [[ -f "${SCRIPT_DIR}/main.c" ]]; then
  ROOT_DIR="${SCRIPT_DIR}"
else
  ROOT_DIR="$(cd "${SCRIPT_DIR}/.." && pwd)"
fi

SAMPLES_DIR="${ROOT_DIR}/samples"

mkdir -p "${SAMPLES_DIR}"

# Remove all files under samples/, then remove all subdirectories.
find "${SAMPLES_DIR}" -mindepth 1 -type f -delete
find "${SAMPLES_DIR}" -mindepth 1 -type d -exec rm -rf {} +

echo "Cleared all subdirectories and demo files in: ${SAMPLES_DIR}"
