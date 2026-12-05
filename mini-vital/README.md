# mini vital

A simplified neon-styled wavetable-inspired synthesizer project for macOS VST3, built with JUCE and CMake.

## Build without installing Xcode locally (cloud build)

This repository includes `.github/workflows/build-macos.yml`. It uses a GitHub-hosted macOS runner to build an Intel-only VST3 (x86_64) for your Mac.

1. Create a GitHub account and a new **private** repository.
2. Upload the contents of this folder to the repository (the `.github` folder must be included).
3. Open the repository's **Actions** tab and allow workflows if GitHub asks.
4. Run **Build mini vital for Intel Mac** using **Run workflow** (or push to `main`).
5. When the run finishes, open it and download the `mini-vital-Intel-Mac-VST3` artifact.
6. Unzip it. Move `mini vital.vst3` to `~/Library/Audio/Plug-Ins/VST3/`.
7. Restart FL Studio and rescan plugins.

GitHub's hosted macOS runner supplies Apple's compiler and SDK; you do not need Xcode installed on your own Mac. The build downloads JUCE from its official Git repository, so the runner needs network access.

## Local build

Requires macOS build tools (Apple Command Line Tools are enough; the full Xcode IDE is not required), CMake 3.22+, and network access to fetch JUCE.

```sh
xcode-select --install
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target mini_vital_VST3
```

## Notes

- This is an original starter synth, not a copy of Vital and not affiliated with Vital Audio.
- Presets are original starter presets, not commercial or copyrighted preset-bank copies.
- The Intel macOS VST3 binary is not included in this source archive; use the cloud workflow above to compile it.
