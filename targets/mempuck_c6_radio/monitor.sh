#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
pio device monitor -e mempuck_c6_radio
