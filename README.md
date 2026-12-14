# Stretch It

Native macOS arm64 Audio Unit v2 for Logic Pro.

Type `aufx`, subtype `StIt`, manufacturer `Drvn`.

The shared contract is `docs/shared-contract.md`.

```bash
cmake -S . -B build-mac -G Xcode -DCMAKE_OSX_ARCHITECTURES=arm64
cmake --build build-mac --config Release --target StretchIt_AU
./scripts/install-and-auval.sh
```
