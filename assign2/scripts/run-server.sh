#!/usr/bin/env bash
set -euo pipefail
PORT="${1:-12345}"
sudo docker start ollama14 || sudo docker run -d -v ollama:/root/.ollama -p 11434:11434 --name ollama14 ollama/ollama
sudo docker exec ollama14 ollama pull llama3
gradle runServer -Pport="$PORT"
