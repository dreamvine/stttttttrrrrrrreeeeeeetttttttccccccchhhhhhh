# Stretch It

Native macOS arm64 Audio Unit v2 for Logic Pro.

Type `aufx`, subtype `StIt`, manufacturer `Drvn`.

The shared contract is `docs/shared-contract.md`.

The editor replaces the generic parameter view. Related controls live on light white modular panels above a soft off-white page, with dark type and calm slate accents. Stretch, window size, freeze, bypass, texture, filter, spectrum, presets, and the recording buttons stay in one view without scrolling. Texture and Filter can collapse, and each module has its own bypass. The spectrum view reads the post-module snapshot at 60 fps. The selected window button, the window parameter, and the latency readout use the same window size. Factory programs are Default, Evolving Cloud, Resonant Wash, and Gated Shimmer. The window opens at 1180 by 740 and can be resized down to 1040 by 680. Load Recording plays a file through the insert; Live Input returns to the track. Save Result writes the processed audio off the audio thread.

```bash
cmake -S . -B build-mac -G Xcode -DCMAKE_OSX_ARCHITECTURES=arm64
cmake --build build-mac --config Release --target StretchIt_AU
./scripts/install-and-auval.sh
```
