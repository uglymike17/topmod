# TopMod27

TopMod27 is a free 3D modeling program for Windows, Linux and macOS, a
modernized version of TopMod from Texas A&M University. It makes shapes with
many holes and handles, wireframes, shells and lattices, starting from a simple
solid such as a cube. Its tools are made to keep the surface closed, which
suits sculpture and 3D printing.

- Extrude faces in many ways, and join faces with handles and holes.
- Turn a model into a wireframe, a shell or a sponge.
- Remesh a whole model with more than thirty schemes, such as Catmull-Clark,
  Doo-Sabin and Loop.
- Script it all in Python, in the built-in script editor.
- Open .obj, .stl, .ply and .off files, save .obj, and export .stl, .ply and
  .off, for instance for 3D printing.
- Make minimal surfaces, fractals, branching structures, lattices and Voronoi
  frames with the Generators menu.

![TopMod27 with a dodecahedron, turned into a wireframe and smoothed](docs/topmod.png)

This is version 1.4.0-dev, which is being worked on. The packages on the releases
page are of 1.3.0, the stable version. Some tools can still damage a model, so keep
copies of models that matter to you. What is new and what doesn't work yet is in
[RELEASE_NOTES.md](RELEASE_NOTES.md).

## Download and start

Get the file for your system from the
[releases page](https://github.com/uglymike17/topmod/releases). Nothing else
has to be installed: Qt and Python are in the package.

| System | File |
| --- | --- |
| Windows 10 (1809 or later) or 11, 64-bit | `...-win64-setup.exe` (installer) or `...-win64.zip` |
| Linux, x86-64, glibc 2.35 or newer (as Ubuntu 22.04) | `...-x86_64.AppImage` |
| macOS 14.4 or newer, Apple Silicon | `...-macos-arm64.dmg` |

The packages aren't signed with a paid certificate, so Windows and macOS warn
about them the first time.

### Windows

Run the installer and start TopMod27 from the Start menu. Or unpack the whole
zip into a folder and start `topmod27.exe` there.

If Windows says "Windows protected your PC", click More info, then Run anyway.
The installer also asks for permission to change your computer, from an unknown
publisher.

### Linux

Make the file executable and run it:

    chmod +x TopMod27-*.AppImage
    ./TopMod27-*.AppImage

If it says that FUSE is missing, install the package `fuse3`, or run it with
`--appimage-extract-and-run`.

### macOS

Open the .dmg, copy TopMod27.app to Applications and open it there. macOS doesn't
open it at first: it says that Apple could not check it for malicious
software. To open it all the same, once:

- macOS 15 or newer: click Done. Then in System Settings, Privacy & Security,
  scroll down to "TopMod27 was blocked" and click Open Anyway, then Open Anyway
  again and your password.
- macOS 14: Control-click TopMod27 in the Finder, choose Open, then Open.

Or, in Terminal, take away the mark that the browser put on the download:

    xattr -dr com.apple.quarantine /Applications/TopMod27.app

If macOS says instead that "TopMod27 is damaged and can't be opened", the same
command opens it: that mark is on the download, the app isn't damaged.

After that it opens as other programs do. TopMod27 offers to open .obj and .dlfl
files (Open With in the Finder). It doesn't ask to be their default program, but
macOS 15 can choose it for .obj files all the same. To change that, click such a
file in the Finder and choose File > Get Info. Under Open with, choose the program
that you want, and click Change All.

## First steps

1. Make a solid with the Primitives menu or its toolbar, or open a model.
2. Choose a tool in the toolbars. Its values are in the Tool Options window.
3. Click the face, edge, vertex or corner that the tool works on. Some tools
   need two: hold Shift for the second click.

| Mouse or key | What it does |
| --- | --- |
| Middle button, drag | Turn the view |
| Shift + middle button, drag | Move the view |
| Alt + left button, drag | Turn the view, without a middle button |
| Alt + Shift + left button, drag | Move the view, without a middle button |
| Wheel | Zoom |
| F | Reset the view |
| Click | Use the tool, or select |
| Shift + click | Add to the selection |
| Right click | Menu for the current tool |
| Esc | Clear the selection |
| Del | Delete what is selected |
| Ctrl+Z, Ctrl+Shift+Z | Undo, redo |
| Ctrl+N, Ctrl+O, Ctrl+S | New, open, save |
| Ctrl+1 to Ctrl+7 | Cube, octahedron, tetrahedron, dodecahedron, icosahedron, soccer ball, geodesic dome |
| Ctrl+X | Extrude the selected faces |
| Ctrl+R | Remesh with the scheme chosen last |
| 1 to 7 | Ways of drawing: wireframe, normal, lighted, textured, textured and lighted, patches, colorable |
| W, V, G, X | Show or hide the edges, vertices, grid and axes |
| O | Show or hide the Tool Options window |
| Space | Type the name of a command |
| Ctrl+Shift+J | Script editor; Ctrl+Return in it runs the script |
| F1 | This page |

On a Mac, press Command for Ctrl, Option for Alt, and Fn+Delete for Del. The
menus show the other keys, and the Preferences change them.

Some Linux desktops use Alt + drag to move the window, and TopMod27 doesn't get
it then. Use the middle button there, or change that key in the settings of the
desktop.

### Remeshing

The Remeshing menu is ordered by what you get:

| Menu | What it makes |
| --- | --- |
| Dual | A corner in the middle of each face, and a face around each corner |
| Smooth | A rounder model |
| Make All Triangles, Quads or Pentagons | Any model becomes only that |
| Refine, Keep Face Type | A model with only triangles gets more triangles, and so for quads, pentagons and hexagons |
| Same Edges at Every Vertex | 3, 4 or 5 edges at every vertex of any model |
| Special | The other schemes, and Subdivide Face for the faces that you select |

Choose an entry, set its options in the Tool Options window, and press Ctrl+R.
Point at an entry, and the status bar says what it makes.

### The new drawing

Version 1.2 has new code that draws the model. It is much faster with large
models, and needs OpenGL 3.3. Without that, TopMod27 uses the old code by itself.

On a Mac, TopMod27 draws with Metal, and needs no OpenGL. If Metal isn't possible, it
uses OpenGL by itself and says why in the terminal.

If the picture is wrong, start TopMod27 with another drawing, and please report it. On a
Mac, start it with OpenGL:

    /Applications/TopMod27.app/Contents/MacOS/TopMod27 --opengl model.obj

On Windows and Linux, or if the picture is still wrong on a Mac, start it with the old code:

    topmod27 --old-drawing model.obj

On Windows and Linux, `--opengl` changes nothing, as OpenGL is the usual one there. If two
of these options contradict each other, TopMod27 says in the terminal which one it uses.

`topmod27 --help` shows all options. If TopMod27 doesn't know an option, it says so in
the terminal and starts without it.

### Light and dark

TopMod27 is light or dark as your system is, and changes with it. To choose
yourself, open Edit > Preferences, page Mode: Default (follows the system),
Light or Dark. A click shows the choice at once; OK keeps it and Cancel takes it
back. The colors of the model and its background, on the page Colors, and those
of the script editor are the same in both.

### Languages

**Help > Language** has English, Spanish, German, French, Italian and Hindi.
TopMod27 starts in English until you choose one, and then in the language of the
last time. The keys that you set in the Preferences are the same in all of them.

The translations into Spanish, German, Italian and Hindi, and the newer texts of the
French one, **have not been checked by a native speaker**. If a text sounds wrong,
please report it, or correct it in the files `topmodx/lang/topmod_*.ts`, with Qt
Linguist for instance.

Some texts are in English in every language: the numbers in the corner of the view,
the messages of Python and of the scripts, `--help`, and buttons that Qt makes,
such as Yes and No.

### Files of other programs

TopMod27 opens STL (text and binary), PLY (text and binary) and OFF files with
File > Open. It reads only their points and faces, no colours or textures. The
original file is never overwritten: Save asks for a new name and offers one
with .obj. File > Export writes STL, PLY and OFF; PLY and OFF keep faces with
more than 3 sides.

Some of these models have open edges, which have a face on one side only.
TopMod27 says how many there are. Most of its tools are made for closed models:
on others, some can't be used, and say so, and some give wrong results.

### Generators

The Generators menu replaces the model with one that a Python script makes:

| Group | Generator | What it makes |
| --- | --- | --- |
| Mathematical | Minimal Surfaces | Gyroid, Schwarz P, Diamond or Neovius, as a shell or with one side filled, inside a cube or a ball |
| Mathematical | Fractals | Menger sponge up to level 3, or Sierpinski tetrahedron up to level 6 |
| Growth | Branching | Branches that grow towards random points, thicker near their start |
| Structural | Lattice | Bars inside a box: cubic, body-centred, face-centred, octet or space frame |
| Structural | Voronoi Frame | Bars around random cells inside a cube |

Choosing one shows its values in the Tool Options window. Change them and click
Create; the model you have stays until then. You can change the values and
click Create again, and each Create can be undone. The camera moves so that the
whole model fills most of the view, but not when you click Create again and the
model has about the same size. Defaults brings back the values that the
generator starts with. TopMod27 asks before it makes a model of
more than 200,000 faces.

All models are closed, as 3D printing needs. The parts of the Sierpinski
tetrahedron touch only in points, so for printing choose Joined, which makes it
one solid piece.

The menu lists all scripts in the folder `scripts/generators` of TopMod27, also
your own. How a script describes its values is under Generators in the script
editor's command reference; the scripts in
[topmodx/scripts/generators](topmodx/scripts/generators) are examples. The
AppImage and TopMod27.app can't be changed: run scripts of your own with
Script > Execute File there.

### Scripts

The commands for scripts are described in `CommandReference.html`, which is in
the packages, and [in the source](topmodx/include/pydlfl/CommandReference.html).
Example scripts are in [topmodx/scripts](topmodx/scripts).

## Building

TopMod27 builds with CMake. You need CMake 3.21 or newer, Qt 6.4 or newer, and Python 3.10 or newer with
its headers and library.

### Windows

Install Visual Studio 2022 or newer, Python 3 from
[python.org](https://www.python.org/downloads/windows/) (64-bit), and Qt with the
[Qt online installer](https://www.qt.io/download-qt-installer-oss). Pick the
"MSVC 2022 64-bit" component of Qt. Tell CMake where Qt is, for example:

    cmake --preset msvc -DCMAKE_PREFIX_PATH=C:/Qt/6.12.1/msvc2022_64
    cmake --build --preset msvc-release
    ctest --preset msvc-release

The program is `build\msvc\topmodx\Release\topmod27.exe`.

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

The program is `build/linux/topmodx/topmod27`. The tests open its window. Without
a screen, run them with `xvfb-run -s "-screen 0 1920x1400x24" ctest --preset linux`.

The `linux-check` preset does the same with memory checking switched on.

### macOS

TopMod27 builds for Macs with Apple Silicon and macOS 14.4 or newer, the oldest
that Qt 6.12 supports. Install Xcode 16 or newer, CMake, Python 3 (from
[python.org](https://www.python.org/downloads/macos/) or Homebrew), and Qt with
the [Qt online installer](https://www.qt.io/download-qt-installer-oss): the
"macOS" component of Qt 6.12. Tell CMake where Qt is, for example:

    cmake --preset macos -DCMAKE_PREFIX_PATH=$HOME/Qt/6.12.1/macos
    cmake --build --preset macos
    ctest --preset macos

The program is `build/macos/topmodx/TopMod27.app`. The tests open its window, so
run them while you are logged in. TopMod27 draws with Metal, with `--opengl` with
OpenGL 3.3, and with `--old-drawing` with OpenGL 2.1. macOS still has both, although Apple
calls OpenGL deprecated.

To choose a Python, add `-DPython3_ROOT_DIR=<its prefix>`; with
`-DPython3_FIND_FRAMEWORK=NEVER`, CMake doesn't look for a Python.framework
first.

### Metal, and the trial of Direct3D

TopMod27 draws with Metal through QRhi of Qt. That is the usual drawing on macOS. On
Windows and Linux it is a trial:

    topmod27 --qrhi model.obj

draws with Direct3D 11 on Windows and with OpenGL on Linux, and shows all that TopMod27
shows without it. On macOS, `--qrhi` changes nothing.

It is built if Qt is 6.7 or newer and has the component "Qt Shader Tools"; CMake says
whether it is. `-DTOPMOD_QRHI=ON` makes a missing part an error. `-DTOPMOD_QRHI=OFF` leaves
it out, and TopMod27 then draws with OpenGL on macOS too.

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
embeddable Python of that version, and TopMod27 then runs only that one. The
installer also installs the Visual C++ runtime; the zip has it next to
topmod27.exe. `tests/package/test-package.ps1` tries a package out, as
GitHub Actions does; `tests/package/test-update.ps1` tries there whether an update
from 1.3.0 keeps the user's settings.

The installer removes a version that is installed already with its own
uninstaller, and then installs into its folder. While TopMod27 is running from
there, neither the installer nor the uninstaller changes anything: silently
they end with exit code 3. The other exit codes are at the top of
`packaging/windows/topmod.nsi`.

`cmake --install build/msvc --config Release --prefix <folder>` puts the
program in a folder, as the zip has it.

## Linux AppImage

The AppImage for x86-64 Linux comes from a Release build with a Python of its
own, built from python.org's source:

    packaging/unix/build-python.sh 3.14.11 $HOME/topmod-python
    cmake --preset linux -DTOPMOD_BUNDLE_PYTHON=ON -DPython3_ROOT_DIR=$HOME/topmod-python \
      -DCMAKE_PREFIX_PATH=<Qt>/6.12.1/gcc_64
    cmake --build --preset linux
    cmake --build --preset linux --target packages

It goes to `build/linux/packages`. That Python has no OpenSSL, and the
AppImage takes it along: TopMod27 then runs only that one. The tools that make
the AppImage (linuxdeploy, its Qt plugin and appimagetool) are downloaded at
the versions in `packaging/unix/downloads.sha256`, and their checksums are
checked. GitHub Actions makes it on Ubuntu 22.04, so it runs on Linux with
glibc 2.35 or newer, and tries it out on a newer Ubuntu without Qt, as
`tests/package/test-package.ps1` does on Linux with PowerShell 7.

`cmake --install build/linux --prefix <prefix>` installs the program into a
prefix, as /usr: `bin/topmod27`, and the models and scripts in `share/topmod27`.

## macOS .dmg

The .dmg for Apple Silicon comes from a Release build with a Python of its own,
built from python.org's source as for the AppImage:

    packaging/unix/build-python.sh 3.14.11 $HOME/topmod-python
    cmake --preset macos -DTOPMOD_BUNDLE_PYTHON=ON -DPython3_ROOT_DIR=$HOME/topmod-python \
      -DPython3_FIND_FRAMEWORK=NEVER -DCMAKE_PREFIX_PATH=$HOME/Qt/6.12.1/macos
    cmake --build --preset macos
    cmake --build --preset macos --target packages

It goes to `build/macos/packages`. TopMod27.app has Qt (from macdeployqt) and that
Python inside it, which has no OpenSSL and takes only the libraries of macOS:
it has no `lzma` or `compression.zstd`. TopMod27 then runs only that Python. The
models, scripts, `CommandReference.html` and the licences are in the app, in
`Contents/Resources` (in the Finder: Show Package Contents).

Everything in it is signed ad hoc, without an Apple developer account, and it
isn't notarized by Apple. GitHub Actions makes it on macOS 15 and tries it out
on macOS 26 without Qt, as `tests/package/test-package.ps1` does on macOS with
PowerShell 7.

`cmake --install build/macos --prefix <folder>` makes `<folder>/TopMod27.app`,
which runs on that Mac; the `packages` target also thins it to arm64, signs it
as a whole and checks it, as `packaging/macos/make-dmg.sh` shows.

## Making a release

The text of a release page on GitHub comes from `RELEASE_NOTES.md`. GitHub shows each
line break of that text as a new line on the release page, though not in the file itself.
So join the lines of each paragraph first, with [pandoc](https://pandoc.org):

    pandoc -f gfm -t gfm --wrap=none RELEASE_NOTES.md -o release-page.md

Leave out the title at the top, as the release page has its own, and use the rest as the
text of the release. Headings, lists, tables and commands stay as they are.
`RELEASE_NOTES.md` keeps its short lines.

## Background and related projects

- [Topological Mesh Modeling](https://people.tamu.edu/~ergun/research/topology/index.html),
  Prof. Ergun Akleman's page at Texas A&M University, has the research behind
  TopMod, with papers and pictures.
- [TopMod 3D](https://github.com/AMAXIMAL/topmod3d) by AMAXIMAL is a new program
  inspired by TopMod, which runs in the browser and on iPhone and iPad. It is a
  separate project and not part of this one.

## History and licence

The original TopMod is by Ergun Akleman, Vinod Srinivasan and Jianer Chen of
Texas A&M University. Its code was on Google Code, which keeps
[an archive](https://code.google.com/archive/p/topmod); this repository comes
from [a copy of it on GitHub](https://github.com/erjiang/topmod). TopMod27
is TopMod, modernized: its first test version, 1.0.0-alpha, was still called
TopMod. The tag `original` marks the code as it was before.

TopMod27 is free software under the GNU General Public License, version 2: see
[COPYING](COPYING).
