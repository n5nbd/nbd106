#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"

PORT="${1:-}"

if [[ -z "$PORT" ]]; then
  mapfile -t CANDIDATES < <(
    find /dev/serial/by-id -maxdepth 1 -type l 2>/dev/null \
      | grep -Ei 'CH340|CH341|QinHeng|1a86|USB.?Serial|wch' || true
  )

  if [[ ${#CANDIDATES[@]} -eq 1 ]]; then
    PORT="${CANDIDATES[0]}"
  else
    echo "Could not uniquely identify the CYD serial port."
    echo
    "$ROOT/tools/ports.sh"
    echo
    echo "If more than one candidate is shown, run:"
    echo "  ./tools/upload.sh '/dev/serial/by-id/<the-CYD-device>'"
    exit 2
  fi
fi

echo "Uploading NBD106 to:"
echo "  $PORT"
exec pio run -e cyd -t upload --upload-port "$PORT"
