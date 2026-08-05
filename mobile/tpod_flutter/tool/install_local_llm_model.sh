#!/usr/bin/env bash
set -euo pipefail

MODEL_PATH="${1:-}"
ADB="${ADB:-adb}"
DESTINATION="/data/local/tmp/llm/tpod.gguf"

if [[ -z "$MODEL_PATH" || ! -f "$MODEL_PATH" ]]; then
  echo "Usage: $0 /path/to/qwen2.5-0.5b-instruct-q4_k_m.gguf" >&2
  exit 2
fi

if [[ "${MODEL_PATH##*.}" != "gguf" ]]; then
  echo "The local LLM must be supplied as a .gguf file." >&2
  exit 2
fi

"$ADB" get-state >/dev/null
"$ADB" shell mkdir -p /data/local/tmp/llm
"$ADB" push "$MODEL_PATH" "$DESTINATION"
"$ADB" shell chmod 0644 "$DESTINATION"

echo "Installed local LLM at $DESTINATION"
