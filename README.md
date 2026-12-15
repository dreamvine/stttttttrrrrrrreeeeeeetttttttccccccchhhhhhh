# Stretch It

Native macOS arm64 Audio Unit v2 for Logic Pro.

Type `aufx`, subtype `StIt`, manufacturer `Drvn`.

The shared contract is `docs/shared-contract.md`.

The editor replaces the generic parameter view. Core controls stay visible. Texture and Filter collapse, each module has its own bypass, and the spectrum view reads the post-module snapshot at 60 fps. Factory programs are Default, Evolving Cloud, Resonant Wash, and Gated Shimmer. The window opens at 860 by 640 and can be resized. Texture and Filter scroll when they do not fit. Load Recording plays a file through the insert; Live Input returns to the track. Save Result writes the processed audio off the audio thread.

```bash
cmake -S . -B build-mac -G Xcode -DCMAKE_OSX_ARCHITECTURES=arm64
cmake --build build-mac --config Release --target StretchIt_AU
./scripts/install-and-auval.sh
```
