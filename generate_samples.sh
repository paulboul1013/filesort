#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
if [[ -f "${SCRIPT_DIR}/main.c" ]]; then
  ROOT_DIR="${SCRIPT_DIR}"
else
  ROOT_DIR="$(cd "${SCRIPT_DIR}/.." && pwd)"
fi

SAMPLES_DIR="${ROOT_DIR}/samples"
COUNT="${1:-1}"

if ! [[ "${COUNT}" =~ ^[0-9]+$ ]] || [[ "${COUNT}" -lt 1 ]]; then
  echo "Usage: $0 [count_per_extension >= 1]"
  exit 1
fi

mkdir -p "${SAMPLES_DIR}"

create_file() {
  local filepath="$1"
  local content="$2"
  printf '%s\n' "${content}" > "${filepath}"
}

for ((i = 1; i <= COUNT; i++)); do
  create_file "${SAMPLES_DIR}/sample_${i}.txt" "Sample TXT ${i}"
  create_file "${SAMPLES_DIR}/sample_${i}.pdf" "Sample PDF ${i}"
  create_file "${SAMPLES_DIR}/sample_${i}.doc" "Sample DOC ${i}"
  create_file "${SAMPLES_DIR}/sample_${i}.docx" "Sample DOCX ${i}"

  create_file "${SAMPLES_DIR}/sample_${i}.jpg" "Sample JPG ${i}"
  create_file "${SAMPLES_DIR}/sample_${i}.png" "Sample PNG ${i}"
  create_file "${SAMPLES_DIR}/sample_${i}.gif" "Sample GIF ${i}"

  create_file "${SAMPLES_DIR}/sample_${i}.mp4" "Sample MP4 ${i}"
  create_file "${SAMPLES_DIR}/sample_${i}.mkv" "Sample MKV ${i}"

  create_file "${SAMPLES_DIR}/sample_${i}.mp3" "Sample MP3 ${i}"
  create_file "${SAMPLES_DIR}/sample_${i}.wav" "Sample WAV ${i}"
done

echo "Created sample files in: ${SAMPLES_DIR}"
