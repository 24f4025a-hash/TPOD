#!/bin/sh
set -eu

MODEL_NAME="sherpa-onnx-sense-voice-zh-en-ja-ko-yue-int8-2024-07-17"
MODEL_URL="https://github.com/k2-fsa/sherpa-onnx/releases/download/asr-models/${MODEL_NAME}.tar.bz2"
SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
PROJECT_DIR=$(CDPATH= cd -- "$SCRIPT_DIR/.." && pwd)
ASSET_PARENT="$PROJECT_DIR/android/app/src/main/assets/models"
TARGET="$ASSET_PARENT/$MODEL_NAME"
TMP_DIR=$(mktemp -d)

cleanup() {
  rm -rf "$TMP_DIR"
}
trap cleanup EXIT HUP INT TERM

if [ -f "$TARGET/model.int8.onnx" ] && [ -f "$TARGET/tokens.txt" ]; then
  echo "SenseVoice model already installed at $TARGET"
  exit 0
fi

mkdir -p "$ASSET_PARENT"
curl --fail --location "$MODEL_URL" --output "$TMP_DIR/model.tar.bz2"
tar -xjf "$TMP_DIR/model.tar.bz2" -C "$TMP_DIR"
rm -rf "$TARGET"
mv "$TMP_DIR/$MODEL_NAME" "$TARGET"

test -f "$TARGET/model.int8.onnx"
test -f "$TARGET/tokens.txt"
echo "Installed SenseVoice model at $TARGET"
