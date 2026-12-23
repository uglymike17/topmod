# topmod

![Image of object created with TopMod](http://people.tamu.edu/~ergun/research/topology/thumbnails/cgi08.jpg)

TopMod is a fun 3D modeling program originally developed at TAMU.
The repository at code.google.com has since been frozen, and work
seems to have been abandoned on it for many years.

This repo contains a git mirror of the original code from
code.google.com/p/topmod along with some fixes to get it to compile
on a more modern Linux system.

You can find some info about TopMod on Prof. Akleman's website at:

http://people.tamu.edu/~ergun/research/topology/index.html

and on the old Google Sites page:

https://sites.google.com/site/topmod3d/

## Building

TopMod is being modernized on the `1.0.alpha` branch. The program builds with
CMake and runs on Qt 6. Python scripting is switched off for now. The tag
`original` marks the code as it was before.

You need CMake 3.21 or newer, and Qt 6.4 or newer.

### Windows

Install Visual Studio 2022 or newer, and Qt with the
[Qt online installer](https://www.qt.io/download-qt-installer-oss). Pick the
"MSVC 2022 64-bit" component. Tell CMake where that is, for example:

    cmake --preset msvc -DCMAKE_PREFIX_PATH=C:/Qt/6.12.1/msvc2022_64
    cmake --build --preset msvc-release
    ctest --preset msvc-release

The program is `build\msvc\topmodx\Release\TopMod.exe`.

### Linux

On Debian and Ubuntu, install these packages:

    sudo apt install build-essential cmake libgl-dev libglu1-mesa-dev \
      qt6-base-dev qt6-tools-dev qt6-tools-dev-tools qt6-l10n-tools

Then:

    cmake --preset linux
    cmake --build --preset linux
    ctest --preset linux

The program is `build/linux/topmodx/TopMod`. The tests open its window. Without
a screen, run them with `xvfb-run -s "-screen 0 1920x1400x24" ctest --preset linux`.

The `linux-check` preset does the same with memory checking switched on.

### Without the user interface

Add `-DTOPMOD_GUI=OFF` to build only the geometry core and its tests. That
doesn't need Qt.
