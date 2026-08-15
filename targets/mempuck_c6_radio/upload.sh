#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
pio run -e mempuck_c6_radio -t upload
