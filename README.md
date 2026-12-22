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

TopMod is being modernized on the `1.0.alpha` branch. So far this covers the
geometry core and its tests. The user interface still needs the old qmake
project and Qt 4. The tag `original` marks the code as it was before.

You need CMake 3.21 or newer.

Windows, with Visual Studio 2022 or newer:

    cmake --preset msvc
    cmake --build --preset msvc-release
    ctest --preset msvc-release

Linux, with GCC or Clang and the OpenGL and GLU headers
(`libgl-dev libglu1-mesa-dev` on Debian and Ubuntu):

    cmake --preset linux
    cmake --build --preset linux
    ctest --preset linux

The `linux-check` preset does the same with memory checking switched on.
