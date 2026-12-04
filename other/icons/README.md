# FeX icons

`FeX_logo.png` is the 512x512 source artwork. Keep it in sync with the supplied
logo; the other files in this directory are generated from it.

| File | Purpose |
|------|---------|
| `FeX.ico` | Windows application icon (also embedded in `FeX.exe` through `FeX.rc`). 16, 24, 32, 48 and 64 px are 32bpp DIBs; 128 and 256 px are PNG entries. |
| `FeX.icns` | macOS bundle icon (PNG-based ICNS elements). |
| `FeX_16x16x32.png`, `FeX_32x32x32.png`, `FeX_48x48x32.png`, `FeX_256x256x32.png` | Linux desktop icons and the Android launcher icon. |

The build does not regenerate these files. Replace them when the logo changes,
keeping the sizes and formats above so the exe resource, DMG bundle and desktop
install rules keep working.
