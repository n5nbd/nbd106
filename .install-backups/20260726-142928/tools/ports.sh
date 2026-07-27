#!/usr/bin/env bash
set -euo pipefail

echo "Serial devices by stable ID:"
if [[ -d /dev/serial/by-id ]]; then
  find /dev/serial/by-id -maxdepth 1 -type l -printf '%p -> %l\n' 2>/dev/null | sort || true
else
  echo "  /dev/serial/by-id does not exist."
fi

echo
echo "Likely CYD / CH340-family devices:"
if [[ -d /dev/serial/by-id ]]; then
  find /dev/serial/by-id -maxdepth 1 -type l 2>/dev/null \
    | grep -Ei 'CH340|CH341|QinHeng|1a86|USB.?Serial|wch' || true
fi
