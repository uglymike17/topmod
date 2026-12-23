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
CMake and runs on Qt 6. Its script editor runs Python 3, with the `dlfl`
module for modeling. The tag `original` marks the code as it was before.

You need CMake 3.21 or newer, Qt 6.4 or newer, and Python 3.10 or newer with
its headers and library.

### Windows

Install Visual Studio 2022 or newer, Python 3 from
[python.org](https://www.python.org/downloads/windows/) (64-bit), and Qt with the
[Qt online installer](https://www.qt.io/download-qt-installer-oss). Pick the
"MSVC 2022 64-bit" component of Qt. Tell CMake where Qt is, for example:

    cmake --preset msvc -DCMAKE_PREFIX_PATH=C:/Qt/6.12.1/msvc2022_64
    cmake --build --preset msvc-release
    ctest --preset msvc-release

The program is `build\msvc\topmodx\Release\TopMod.exe`.

CMake takes the newest Python it finds. To choose one, add
`-DPython3_ROOT_DIR=C:/Python312` or wherever it is. Python from python.org has
no debug library; the Debug build uses the normal one.

### Linux

On Debian and Ubuntu, install these packages:

    sudo apt install build-essential cmake libgl-dev libglu1-mesa-dev \
      qt6-base-dev qt6-tools-dev qt6-tools-dev-tools qt6-l10n-tools python3-dev

Then:

    cmake --preset linux
    cmake --build --preset linux
    ctest --preset linux

The program is `build/linux/topmodx/TopMod`. The tests open its window. Without
a screen, run them with `xvfb-run -s "-screen 0 1920x1400x24" ctest --preset linux`.

The `linux-check` preset does the same with memory checking switched on.

### Without Python

Add `-DTOPMOD_PYTHON=OFF` to build the program without the script editor. It
doesn't need Python then.

### Without the user interface

Add `-DTOPMOD_GUI=OFF` to build only the geometry core and its tests. That
doesn't need Qt.

## Windows packages

From a Release build, this makes an installer and a zip that runs without
installing:

    cmake --build build/msvc --config Release --target packages

They go to `build/msvc/packages`. It needs [NSIS 3](https://nsis.sourceforge.io)
(or `-DTOPMOD_MAKENSIS=<makensis.exe>`) and a Python whose version has a line
in `packaging/python-embed.sha256`: both packages come with python.org's
embeddable Python of that version, and TopMod then runs only that one. The
installer also installs the Visual C++ runtime; the zip has it next to
TopMod.exe. `tests/package/test-package.ps1` tries a package out, as
GitHub Actions does.

The installer removes a version that is installed already with its own
uninstaller, and then installs into its folder. While TopMod is running from
there, neither the installer nor the uninstaller changes anything: silently
they end with exit code 3. The other exit codes are at the top of
`packaging/windows/topmod.nsi`.

`cmake --install build/msvc --config Release --prefix <folder>` puts the
program in a folder, as the zip has it.

## Linux AppImage

The AppImage for x86-64 Linux comes from a Release build with a Python of its
own, built from python.org's source:

    packaging/linux/build-python.sh 3.14.11 $HOME/topmod-python
    cmake --preset linux -DTOPMOD_BUNDLE_PYTHON=ON -DPython3_ROOT_DIR=$HOME/topmod-python \
      -DCMAKE_PREFIX_PATH=<Qt>/6.12.1/gcc_64
    cmake --build --preset linux
    cmake --build --preset linux --target packages

It goes to `build/linux/packages`. That Python has no OpenSSL, and the
AppImage takes it along: TopMod then runs only that one. The tools that make
the AppImage (linuxdeploy, its Qt plugin and appimagetool) are downloaded at
the versions in `packaging/linux/downloads.sha256`, and their checksums are
checked. GitHub Actions makes it on Ubuntu 22.04, so it runs on Linux with
glibc 2.35 or newer, and tries it out on a newer Ubuntu without Qt, as
`tests/package/test-package.ps1` does on Linux with PowerShell 7.

`cmake --install build/linux --prefix <prefix>` installs the program into a
prefix, as /usr: `bin/TopMod`, and the models and scripts in `share/topmod`.
