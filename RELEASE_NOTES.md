# TopMod 1.0.0-alpha

This is a first test version of a modernized TopMod. Try it out, but keep
copies of models that matter to you.

## What TopMod is

TopMod is a free 3D modeling program. It makes shapes with many holes and
handles, wireframes, shells and lattices, starting from a simple solid such as
a cube. It was created by the TopMod team at Texas A&M University, and nobody
had worked on it for many years. It is free software under the GNU General
Public License, version 2.

## What is new since the original

**It runs on today's computers**

- There are packages for Windows, Linux and Macs with Apple Silicon. They
  contain all that TopMod needs, also Python.
- TopMod uses Qt 6 and Python 3 now, instead of Qt 4 and Python 2.
- It works on screens with scaling, and with file names that have accents.

**Your work is safer**

- TopMod asks about unsaved changes before you open a file or make a new solid.
- Undo and redo also work across opening a file.
- When saving fails, TopMod says so. Exporting STL no longer changes your model.
- Many crashes are fixed, for instance when deleting, collapsing, undoing or
  opening damaged files.

**The tools work as they were meant to**

- Shift and a click adds to the selection again, so Connect Faces works again.
- You can turn the view without a middle button: hold Alt (Option on a Mac)
  and drag with the left button. With Shift too, it moves the view.
- The right-click menu shows the actions for the current tool again.
- No two actions share a shortcut anymore. The script editor is on
  Ctrl+Shift+J.
- French is back as a language.

**Scripts**

- The script editor runs a whole script at once, shows errors with their line
  number, and counts a run as one undo step.
- Many commands were repaired, and the command reference describes them as they
  are.
- `TopMod --script file.py model.obj` opens a model and runs a script.

**No longer there**

- The tutorial films and the links to web pages that are gone. Help opens the
  README on GitHub now.

## How to install

Nothing else has to be installed. The packages aren't signed with a paid
certificate, so Windows and macOS warn about them the first time.
`SHA256SUMS.txt` has the checksums of the packages, if you want to check your
download.

### Windows 10 (1809 or later) or 11, 64-bit

- **Installer:** run `TopMod-1.0.0-alpha-win64-setup.exe`, then start TopMod
  from the Start menu.
- **Without installing:** unpack all of `TopMod-1.0.0-alpha-win64.zip` into a
  folder and start `TopMod.exe` there.

If Windows says "Windows protected your PC", click **More info**, then **Run
anyway**. The installer also asks for permission to change your computer, from
an unknown publisher: click **Yes**.

### Linux, x86-64, with glibc 2.35 or newer (as Ubuntu 22.04)

Make the file executable and run it:

    chmod +x TopMod-1.0.0-alpha-x86_64.AppImage
    ./TopMod-1.0.0-alpha-x86_64.AppImage

If it says that FUSE is missing, install the package `fuse3`, or add
`--appimage-extract-and-run` to the second line.

### macOS 14.4 or newer, Apple Silicon

Open `TopMod-1.0.0-alpha-macos-arm64.dmg`, copy TopMod to Applications and open
it there. macOS refuses at first, because Apple hasn't checked this app. To
open it all the same, once:

- **macOS 15 or newer:** click **Done**. Then open System Settings, Privacy &
  Security, scroll down to "TopMod was blocked" and click **Open Anyway**. Click
  **Open Anyway** again and give your password.
- **macOS 14:** Control-click TopMod in the Finder, choose **Open**, then
  **Open**.

If macOS says that TopMod "is damaged and can't be opened", the download isn't
broken. Type this in Terminal, and TopMod opens:

    xattr -dr com.apple.quarantine /Applications/TopMod.app

There is no package for Macs with an Intel processor.

## Known problems

- Collapsing a large part of a model's edges can damage the mesh. Save first,
  and undo when the model looks wrong afterwards.
- Some tools write no command in the script editor's history, for instance the
  extrusions, handles and wireframes. The commands that are written only fit the
  exact model they were made on: they name its faces, edges and corners by
  number.
- The Linux AppImage was only tested on GitHub's virtual computers, not on a
  real one yet.

Something else wrong? Tell us at <https://github.com/uglymike17/topmod/issues>.
