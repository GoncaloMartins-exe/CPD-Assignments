#!/usr/bin/env bash
set -euo pipefail
HOST="${1:-localhost}"
PORT="${2:-12345}"
gradle runClient -Phost="$HOST" -Pport="$PORT"
