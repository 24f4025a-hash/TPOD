# Third-Party Runtime Notes

Third-party components retain their upstream copyrights and licenses. TPOD's
MIT license does not replace those terms.

## Android local-LLM runtime

`mobile/tpod_flutter/android/app/libs/llama-aichat-release.aar` is the arm64
runtime used by the latest tested development app. SHA-256:

```text
0336a4bfb0e642e0316ad75ddf747ca8648cb3c741bcd98a9b5f700d1ae71208
```

The API and native library names correspond to the Android binding documented
by llama.cpp (`com.arm.aichat.AiChat` and `InferenceEngine`). The archive
contains llama.cpp/ggml, Arm KleidiAI kernels, and LLVM OpenMP runtime code.

- llama.cpp and ggml: MIT, <https://github.com/ggml-org/llama.cpp>
- Arm KleidiAI: Apache-2.0, <https://gitlab.arm.com/kleidi/kleidiai>
- LLVM OpenMP: Apache-2.0 with LLVM exceptions,
  <https://github.com/llvm/llvm-project/tree/main/openmp>

The original build did not preserve an exact upstream commit identifier inside
the AAR. The checksum above therefore identifies the released artifact exactly.
Replace it with a reproducible source build before a production release.

## Language and speech models

The SenseVoice and Qwen model files are intentionally not committed. Obtain
them from their upstream distributors and review the license of the exact model
before downloading or redistributing it.

## Offline speech-recognition runtime

The Android source tree includes the sherpa-onnx Kotlin/JNI integration and
arm64 native libraries used for offline SenseVoice recognition. These
components retain their upstream licenses; ONNX Runtime is also distributed
under the MIT license.

- sherpa-onnx: Apache-2.0, <https://github.com/k2-fsa/sherpa-onnx>
- ONNX Runtime: MIT, <https://github.com/microsoft/onnxruntime>

The separately downloaded SenseVoice model is not part of this repository.
Review the model card and license for the exact release before redistribution.
