#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
DATA_DIR="$(dirname -- "$SCRIPT_DIR")/data"

find "$SCRIPT_DIR" -type f \( -name '*.txt' -o -name '*.duck' \) ! -name 'README.txt' -print0 |
while IFS= read -r -d '' source; do
  relative="${source#"$SCRIPT_DIR"/}"
  destination="$DATA_DIR/$relative"
  mkdir -p -- "$(dirname -- "$destination")"
  cp -- "$source" "$destination"
done

echo "Script files synchronized to $DATA_DIR"
