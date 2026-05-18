#!/usr/bin/env bash
set -euo pipefail
PORT="${1:-12345}"
gradle runServer -Pport="$PORT"
