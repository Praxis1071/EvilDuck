#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
DATA_DIR="$(dirname -- "$SCRIPT_DIR")/data"

mkdir -p -- "$DATA_DIR"
find "$DATA_DIR" -type f \( -name '*.txt' -o -name '*.duck' \) -delete

while IFS= read -r -d '' source; do
  relative="${source#"$SCRIPT_DIR"/}"
  if (( ${#relative} > 30 )); then
    printf 'SPIFFS path too long (%s chars): %s\n' "${#relative}" "$relative" >&2
    exit 1
  fi
  destination="$DATA_DIR/$relative"
  mkdir -p -- "$(dirname -- "$destination")"
  cp -- "$source" "$destination"
done < <(
  find "$SCRIPT_DIR" -type f \( -name '*.txt' -o -name '*.duck' \) ! -name 'README.txt' -print0
)

echo "Script files synchronized to $DATA_DIR"
