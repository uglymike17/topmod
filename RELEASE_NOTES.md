# TopMod27 1.4.0-dev

This version is being worked on and isn't released yet.

## What is new since 1.3.0

**Saved files keep every digit.** Files in .obj, .mtl, .dlfl and .stl, and the curved patches,
used to keep only 6 digits of each number: 1234.5678 became 1234.57. Now a model that you
save and open again is exactly the same, however small or large it is: its points, its
texture coordinates and its colors. TopMod27 writes only the digits that are needed, so 0.5
stays 0.5.

- TopMod27 1.3.0 and other programs can open the new files too.
- The files of models with many digits are larger. A model of 200,000 faces takes 115 MB as
  .obj instead of 68 MB. Saving it takes 1.4 seconds instead of 3.1, and opening it takes
  as long as before.
- The first faces of a colored model keep their color in a .dlfl file. They could turn grey.
- Two colors with the same name stay two colors in a file. Both became the first one.
- The .mtl file, which holds the colors, no longer gets longer each time you open and save a
  model.
- A colored .obj or .dlfl file whose .mtl file is missing opens in grey, and can be saved
  again.
- The export for LiveGraphics3D (.m) still writes 6 digits.

The notes of 1.3.0 follow.

# TopMod27 1.3.0

This is the second stable version of TopMod27. It is faster with large models, and its undo
is exact.

## What TopMod27 is

TopMod27 is a free 3D modeling program for Windows, Linux and macOS. It makes shapes
with many holes and handles, wireframes, shells and lattices, starting from a simple
solid such as a cube. Its tools are made to keep the surface closed, which suits
sculpture and 3D printing. It continues TopMod, which was created by the TopMod team
at Texas A&M University and which nobody had worked on for many years. It is free
software under the GNU General Public License, version 2.

## The most important news

Compared with 1.2.0:

- Large models **open about three times as fast**.
- **Undo is exact**, and about six times as fast on a large model.
- TopMod27 takes **much less memory**.
- **Freeze Transforms** can be undone.
- **Columns and convex hulls work at every size**, from very small to very large.
- The **largest thickness** that you can set follows the size of the model.

## How to install

Nothing else has to be installed. The packages aren't signed with a paid
certificate, so Windows and macOS warn about them the first time.
`SHA256SUMS.txt` has the checksums of the packages, if you want to check your
download.

If you have TopMod27 1.2.0, 1.1.0-beta or 1.1.0-beta2, the installer for Windows
replaces it. On a Mac, replace the app in Applications. Your settings and your own keys
stay.

### Windows 10 (1809 or later) or 11, 64-bit

- **Installer:** run `TopMod27-1.3.0-win64-setup.exe`, then start TopMod27
  from the Start menu.
- **Without installing:** unpack all of `TopMod27-1.3.0-win64.zip` into a
  folder and start `topmod27.exe` there.

If Windows says "Windows protected your PC", click **More info**, then **Run
anyway**. The installer also asks for permission to change your computer, from
an unknown publisher: click **Yes**.

### Linux, x86-64, with glibc 2.35 or newer (as Ubuntu 22.04)

Make the file executable and run it:

    chmod +x TopMod27-1.3.0-x86_64.AppImage
    ./TopMod27-1.3.0-x86_64.AppImage

If it says that FUSE is missing, install the package `fuse3`, or add
`--appimage-extract-and-run` to the second line.

### macOS 14.4 or newer, Apple Silicon

Open `TopMod27-1.3.0-macos-arm64.dmg`, copy TopMod27 to Applications and
open it there. macOS refuses at first, because Apple hasn't checked this app.
To open it all the same, once:

- **macOS 15 or newer:** click **Done**. Then open System Settings, Privacy &
  Security, scroll down to "TopMod27 was blocked" and click **Open Anyway**.
  Click **Open Anyway** again and give your password.
- **macOS 14:** Control-click TopMod27 in the Finder, choose **Open**, then
  **Open**.

If macOS says that TopMod27 "is damaged and can't be opened", the download isn't
broken. Type this in Terminal, and TopMod27 opens:

    xattr -dr com.apple.quarantine /Applications/TopMod27.app

There is no package for Macs with an Intel processor.

## Known problems

- **Keep copies of models that matter to you.** The problems below can damage a
  model.
- **No native speaker has checked the Spanish, German, Hindi and Italian texts, nor
  the new French ones.** If a text sounds wrong in your language, please send us
  a correction: at the address below, or in the files `topmodx/lang/topmod_*.ts`.
- Some texts are in English in every language: the numbers in the corner of the
  view, and the messages of Python.
- Some tools need a closed model. On a model with open edges they show a
  message with the number of open edges, and in a script they raise
  `dlfl.error`:
  - deleting and collapsing edges, splicing corners, cutting, the cleanup
    tools, and the octahedral extrusion
  - the crusts, wireframes, columns, Menger sponge, connecting midpoints, and
    handles between many faces
  - these remeshing schemes and those built on them: dual, Doo-Sabin, dome,
    fractal, loop style, root 3, root 4, simplest, vertex cutting, the
    stellations of the whole model, and subdividing all faces
- Other tools can give a wrong result on a model with open edges. Catmull-Clark,
  for instance, makes 24 faces instead of 16 from a flat sheet of 2 x 2 squares.
- A few tools can crash or take very long on a closed model that several other
  tools have changed before, for instance the dome, the wireframes and Cleanup
  2-gons. Save your work before you use them on such a model.
- Collapsing a large part of a model's edges can damage the mesh. Save first,
  and undo when the model looks wrong afterwards.
- Some tools write no command in the script editor's history, for instance the
  extrusions, handles and wireframes. The commands that are written only fit the
  exact model they were made on: they name its faces, edges and corners by
  number.

Something else wrong? Tell us at <https://github.com/uglymike17/topmod/issues>.

# The details

You don't need these to start. They are for those who know an earlier version.

## What is new since 1.2.0

**Undo is exact, several times faster, and takes much less memory.** An undo step used to
be kept as text, which rounded every number to 6 digits. Now it is kept as plain numbers:
undo and redo give back every point exactly as it was, however small or large the model is
and however often you go back and forth. They also give back all colors. Before, the first
faces of a colored model could turn grey.

**Undo also gives back the position, the scale and the rotation.** These are the values under
Transforms that you haven't frozen yet. Before, undo brought back the points of the model but
not these values, so the model could end up in another place or at another size. Turning a box
makes no undo step of its own. A new or opened model now always starts without a transform;
before, it took over the values of the model before it.

**Freeze Transforms can be undone.** It is now an undo step like any other, and it marks the
model as modified, so that TopMod27 asks before you lose it. Afterwards the boxes go back to 0
and 1. In scripts, `translate()`, `scale()` and `freezeTrans()` do the same, and the boxes show
what a script has set.

**Columns work at every size.** Create Columns used to crash, damage the model or delete it
when the model was very small (0.01 and less) or large (1,000 and more). Now it gives the same
result at every size from 0.001 to 1,000,000. The same goes for **Convex Hull**, **Dual Convex
Hull** and **Multi-Face Handle**.

- If one of these tools can't make its result, TopMod27 now says why and leaves the model as
  it is. Columns, for example, need a model without two points in the same place.
- At the usual sizes a few models get a slightly different result than in 1.2.0. Where
  columns meet, a few joints of the octahedron and of the geodesic dome are divided into faces
  in another way. The thickness and the place of the columns are practically the same.
- The largest **Thickness** and **Width** that you can set for the crust, the wireframes and the
  columns now follow the size of the model, where they used to stop at 1.
- **Multi-Face Handle** with the largest offsets now measures the model as it is. After
  points had moved, it could measure from where they were before.
- Very small models with faces of more than three corners are now shaded correctly. Some
  faces looked inside out.

**Large models open faster.** TopMod27 used to make the curved patches of the Patch Renderer
each time the model changed, also when nothing showed them. Now it makes them only when you
look at them or save them. It also no longer calculates the same normals several times while
it opens a file.

With a model of 200,000 faces, on a PC with Windows:

| | 1.2.0 | 1.3.0 |
|---|---|---|
| Opening the model | 8.5 seconds | 2.5 seconds |
| A tool (smoothing the model) | 14 seconds | 1.9 seconds |
| Undo | 17 seconds | 2.6 seconds |
| Redo | 17 seconds | 2.6 seconds |
| Memory with the model open | 3.4 GB | 0.9 GB |
| Memory for 20 undo steps | 1.2 GB | 0.45 GB |

One thing is slower: switching to the patch view, the **Patch Renderer**. With this model it
takes 6.7 seconds instead of 1.4, because the curved patches are made at that moment.

- If there isn't enough memory for an undo step, TopMod27 now says so and leaves the model
  as it is, instead of crashing. **Edit > Clear Undo List** frees some memory.
- The crusts, the columns and the quick dual (the one that isn't accurate) no longer round
  the points to 6 digits either. Crusts and duals have the same shapes as before. The inner
  shell of a crust now has all the colors of the outer one.
- The curved patches are the same as before. While you work in the Patch Renderer, as
  much memory is used as before, and tools and undo take longer than in the other views.
  Leaving it frees most of that memory.
- **Connect Edges** now also shows the right curved patches. The Patch Renderer went on
  showing those of the model before it.
- In scripts, the `normal` that `edgeInfo()` gives is now always that of the edge as it is.
  After undo, or when points had moved, it could be zero or out of date.

## What was new in 1.2.0, since 1.1.0-beta2

**Light and dark**

- TopMod27 is light or dark as Windows, macOS or Linux is, and changes at once
  when the system does. If the system doesn't say, it is light.
- Preferences has a page **Mode**, with **Default (follows the system)**,
  **Light** and **Dark**. Light and Dark win over the system. A click shows the
  choice at once, OK keeps it, and Cancel takes it back.
- Title bars, file dialogs and message boxes match where the system allows it.
- Dark is new: the item under the mouse stands out in the menus, check boxes and
  number fields are easy to see, and the dark icons have lighter versions.
- The page Mode replaces the page Stylesheets, with its Qt styles and its text box
  for a style sheet. TopMod27 chooses the style itself.
- The colors of the 3D view and of the script editor stay as they are.

**The Remeshing menu**

- The menu is ordered by what you get: **Smooth**, **Make All Triangles**, **Make All
  Quads**, **Make All Pentagons**, **Refine, Keep Face Type**, **Same Edges at Every
  Vertex** and **Special**. The toolbar has the same order. What the operations do hasn't
  changed, and neither have their names in scripts, such as `subdivide("root4")`.
- The status bar and the tool tips say what an entry makes. The list of quick commands
  (Space) shows it too, after the name.
- The view and the Tool Options window show the name that is in the menu. Before, the
  view said "Star" for Double Stellate, "Global Stellate" for Stellate and "Linear Vertex
  Truncation" for Linear Vertex Insertion.
- No name is there twice any more. These have a new one:

  | Before | Now |
  | --- | --- |
  | Loop Style Remeshing (3-Preservation) | Loop Style |
  | Loop Style (6-Preservation) | **Loop Style with Twist** |
  | Dual Loop Style Remeshing (3-Preservation) and Dual Loop Style (6-Preservation), which did the same | Dual Loop Style |
  | Double Stellate (Miscellaneous) | Double Stellate (Quads) |
  | Loop Subdivision | Loop |
  | Dual Loop Subdivision | Dual Loop |
  | Catmull Clark | Catmull-Clark |
  | Doo Sabin, Doo Sabin BC, Doo Sabin BC New | Doo-Sabin, Doo-Sabin BC, Doo-Sabin BC New |

- Keys that you gave to these entries go with them to the new names. The key of the two
  Double Stellate now belongs to the one that makes triangles.
- **Offset** of 12.6.4 did nothing, and does now. It is the same value as that of Dual
  12.6.4, whose box showed 0.06 at the start although 0.7 was used.
- Loop Style with Twist has **Twist** and **Weight**, the same values as those of Dual
  Loop Style. It had a **Length**, which did nothing.
- If two entries have the same key at the start, neither worked before. Now one of them
  keeps it, and TopMod27 tells you which one.

**Selecting with the mouse**

- A click in the notch of a face, such as between the points of a star, no longer
  selects that face.
- Selecting in large models is much faster: in a model with 200,000 faces, a click
  took 160 ms on our computer and takes 18 ms now, and selecting all faces with a
  rectangle took 800 ms and takes 23 ms.

**Drawing**

- A face with holes, as Insert Edge between two faces makes it, can be clicked
  exactly where it is: not in its holes.
- New code draws the model. With 200,000 faces and their edges, a picture took
  230 ms on our computer while the view turns, and takes 3 ms now. It also draws
  concave faces and faces with holes right.
- **On macOS, TopMod27 draws with Metal** instead of OpenGL, which Apple calls
  deprecated. The picture is the same. If Metal isn't possible, TopMod27 uses OpenGL and
  says why in the terminal.
- **If the picture is wrong on macOS, start TopMod27 with `--opengl`**, which draws with
  OpenGL, **and please report it**, with your Mac and the version of macOS:
  `/Applications/TopMod27.app/Contents/MacOS/TopMod27 --opengl`
- **If the picture is wrong on Windows or Linux, start TopMod27 with `--old-drawing`**,
  which draws with the old code, **and please report it**, with your system and graphics
  card. On macOS, `--old-drawing` works too.
- If options contradict each other, such as `--opengl` and `--old-drawing`, TopMod27 says
  in the terminal which one it uses.
- With OpenGL, the new code needs version 3.3. On a computer without it, TopMod27 uses the old code
  by itself.
- `--help` lists the options of the command line. If TopMod27 doesn't know an option, it
  says so in the terminal and starts without it.

**The light**

- The warm and the cool light color and the light intensity that you choose in
  Preferences are used at the next start too. Before, TopMod27 saved the two colors but
  started with its own, and didn't save the intensity.
- If you never chose a light, nothing changes in the 3D view. Preferences shows the
  light that TopMod27 really starts with now, and **Reset** goes back to it.
- If you chose a light color in an older version, it was saved, and the 3D view starts
  with it now. **Reset** gives you the usual light again, but it also resets the other
  settings.

**Textures**

- A model without texture coordinates, such as the built-in shapes and what the
  generators make, shows the whole texture upright on every face: from corner to
  corner on a face with 4 corners, and fitted to the outline of any other. Before,
  such a model had a single color. This is only how it is drawn: the model and its
  file stay as they are.
- **Tools > Object > Assign Texture Coordinates** has three choices now. Each can be
  undone, and is saved with the model:
  - **Whole Picture on Each Face**
  - **Around the Model** lays the texture on the model from the front, the back,
    the right, the left, the top and the bottom. Each face gets it from the side
    that it looks at most.
  - **Random Tiles** is what Assign Texture Coordinates did. Faces with more or
    fewer than 4 corners get a whole tile too; with more than 10 corners, TopMod27
    could crash.
- Textures are no longer mirrored: a .obj file with texture coordinates looks as in
  other programs. A file that an older version saved after Assign Texture
  Coordinates shows its tiles mirrored now: assign them again.
- The border of a texture no longer shows pixels of its opposite border, where a
  face ends at the border of the texture.
- A large texture on a small face is smooth instead of speckled. Shown larger than
  it is, a texture keeps its sharp pixels.

**Languages**

- TopMod27 speaks German, Spanish, Italian and Hindi now, besides English and
  French: **Help > Language**. The Preferences window, the generators
  and the names of the modes in the corner of the view change with the language too,
  and the French texts that were missing are there. No native speaker has checked
  the new texts: see "Known problems".
- TopMod27 starts in the language that you chose the last time.
- The quick command finds the commands by their names in your language.
- A key that you gave to Add Hole/Handle, or to another entry with a / in its name,
  is no longer lost at the next start. TopMod27 takes over the one that an older
  version saved for it; if another entry has that key, it keeps it, and TopMod27
  says so.
- Turkish and Catalan are no longer in the menu: they had no translation, and
  choosing them changed nothing.

## What was new in 1.1.0-beta2, since 1.1.0-beta

- **Load Texture opens every kind of picture that Qt can read**, such as .jpeg,
  .bmp and .gif, and no longer crashes on them. If it can't read a file, it says
  so and keeps the texture that you had.
- Pictures with accents and other special characters in their name open on
  Windows too.
- Load Texture starts in your Pictures folder, and then in the folder that you
  used last.
- Textures have their right colors: red and blue were swapped.
- Drawing with a texture no longer takes more memory with every picture that is
  drawn.

## What was new in 1.1.0-beta, since 1.0.0-alpha

**Generators**

- The new menu **Generators** makes minimal surfaces (Gyroid, Schwarz P, Diamond
  and Neovius), fractals (Menger sponge and Sierpinski tetrahedron), branching
  structures, lattices and Voronoi frames. All are closed models.
- You set the values of a generator in the **Tool Options** window, such as the
  size, the thickness and the pattern. The model changes only when you click
  Create, and each Create can be undone.
- After Create, the whole model fills most of the view. When you click Create
  again and the model has about the same size, the view stays as it is.
- If the values give no model, TopMod27 says so, and says what to change.
- After a generator has run, the status bar shows how many faces the model has
  and which key hides the edges.
- Generators are Python scripts. Your own can have values too: a list at the top
  of the script describes them. The command reference shows how.
- New script commands: `createMesh(points, faces)` makes a model from lists,
  `surface()` finds the surface around part of a grid, `tubes()` makes one closed
  surface around lines, and `values()` gives a generator its values.

**New file formats**

- **STL, PLY and OFF files open** in File > Open, on the command line and with
  `load()` in a script: STL and PLY as text and binary. A damaged file gives a
  message and leaves your model as it is. These file types aren't linked to
  TopMod27 in Windows or macOS.
- **Export PLY and OFF**, next to STL. They keep faces with more than 3 sides.
- After opening an STL, PLY or OFF file, Save asks for a new name and offers one
  with .obj, so that the original file isn't overwritten.
- Opening a large .obj file and exporting a large model as STL take seconds now.
  With 40,000 faces, each took minutes.

**No more crashes on open models**

- Models with open edges, such as a sheet or a box without a lid, no longer
  crash TopMod27 or make it hang in our tests. Tools that can't work on them say
  so and leave the model as it is; see "Known problems".
- TopMod27 says when a model that you open has open edges, and how many.
- Exporting a model of a single face as STL no longer crashes.
- Undo and Save no longer lose a model with spikes or flat, double-sided parts
  after Modified Corner Cutting, a crust, a cut or the dual convex hull.

**The new name**

- The program is called TopMod27 now, to tell it from the original TopMod. On
  Windows it is `topmod27.exe`, in the folder `TopMod27`.
- It installs next to TopMod 1.0.0-alpha and doesn't replace it. Uninstall the
  alpha if you don't need it anymore.
- It has settings of its own: preferences and shortcuts that you changed in the
  alpha have to be set again.

**The view**

- TopMod27 starts with a larger window, in the middle of the screen. On a small
  screen it is as large as fits.
- When you zoom in closely, or look at a very large model, less of the model is
  cut off.

## What was new in 1.0.0-alpha, since the original TopMod

**It runs on today's computers**

- There are packages for Windows, Linux and Macs with Apple Silicon. They
  contain all that TopMod27 needs, also Python.
- TopMod27 uses Qt 6 and Python 3 now, instead of Qt 4 and Python 2.
- It works on screens with scaling, and with file names that have accents.

**Your work is safer**

- TopMod27 asks about unsaved changes before you open a file or make a new
  solid.
- Undo and redo also work across opening a file.
- When saving fails, TopMod27 says so. Exporting STL no longer changes your
  model.
- Many crashes are fixed, for instance when deleting, collapsing, undoing or
  opening damaged files.

**The tools work as they were meant to**

- Shift and a click adds to the selection again, so Connect Faces works again.
- You can turn the view without a middle button: hold Alt (Option on a Mac)
  and drag with the left button. With Shift too, it moves the view.
- The right-click menu shows the actions for the current tool again.
- No two actions share a shortcut anymore. The script editor is on
  Ctrl+Shift+J.

**Scripts**

- The script editor runs a whole script at once, shows errors with their line
  number, and counts a run as one undo step.
- Many commands were repaired, and the command reference describes them as they
  are.
- `topmod27 --script file.py model.obj` opens a model and runs a script.

**No longer there**

- The tutorial films and the links to web pages that are gone. Help opens the
  README on GitHub now.
