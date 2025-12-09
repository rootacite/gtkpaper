
# gtkpaper

> **"Ultimately low CPU usage, but the cost is..."**

**gtkpaper** is a "brute-force" dynamic wallpaper engine for Linux Wayland compositors (specifically those supporting the Layer Shell protocol, like **Hyprland** or Sway).

It is designed with a specific philosophy: **Trade everything for runtime performance.**

## ⚠️ The "VRAM Devourer" Warning

**Do not run this on low-spec hardware.**

Unlike traditional wallpaper engines that decode video frames on the fly (consuming CPU/GPU decode engines), `gtkpaper` pre-decodes the **entire** video file at startup and uploads **every single frame** into its own OpenGL texture in the VRAM.

* **Pros:** Near-zero CPU usage usage during playback.
* **Cons:** Massive VRAM usage and long startup times.

*Example:* A 10-second 1080p video might consume a few gigabytes of VRAM. A 4K video will likely crash your session.

## Features

* **Native Wayland Support:** Uses `gtk4-layer-shell` to render directly to the background layer.
* **Zero-Cost Playback:** Once loaded, playback consists solely of swapping texture IDs. No decoding, no bus transfer.
* **C++23:** Written using modern C++ standards.

## Dependencies

To build `gtkpaper`, you need a C++23 compliant compiler and the following development libraries.

### Arch Linux / Hyprland

```bash
sudo pacman -S base-devel cmake gtkmm-4.0 ffmpeg libepoxy portaudio glew gtk4-layer-shell
```

## Building

```bash
mkdir build
cd build
cmake ..
make
```

## Usage

Run the executable and pass the path to your video file as the first argument:

```bash
./gtkpaper /path/to/your/wallpaper.mp4
```

### Recommended Workflow

1.  Launch the program.
2.  Wait for the "freeze" (this is the engine decoding every frame and pushing it to VRAM).
3.  Enjoy a silky smooth wallpaper with nearly 0% CPU load.

## Technical Details

The core logic resides in `MainWindow.cpp`. Upon realization of the GL Context:

1.  **FFmpeg** reads the entire video stream.
2.  Frames are converted to raw BGRA data.
3.  `glGenTextures` is called for every resulting frame.
4.  During the render loop, the engine calculates the time delta and simply binds the texture index corresponding to the current timestamp.
