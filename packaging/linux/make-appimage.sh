#!/bin/sh
# Makes the AppImage from a Release build. Run by the "packages" target:
#   cmake --build build/linux --target packages
# with the build folder, the folder to make it in, its name (without
# .AppImage), Qt's qmake and the folder of the Python library that TopMod27
# is built with ("" without Python).
#
# The program is installed into <out>/AppDir/usr, with its Python if it is
# configured with -DTOPMOD_BUNDLE_PYTHON=ON. linuxdeploy and its Qt plugin
# add the libraries it needs (but those that every Linux has, such as the C
# library, OpenGL and X11) and Qt's plugins, and appimagetool makes the
# AppImage. They are downloaded into <build>/appimage-tools, at the
# versions and with the SHA256 sums in packaging/unix/downloads.sha256.
set -eu
build=$1
out=$2
name=$3
qmake=$4
python_library_dir=$5
here=$(cd "$(dirname "$0")" && pwd)

tools="$build/appimage-tools"
for tool in linuxdeploy-x86_64.AppImage linuxdeploy-plugin-qt-x86_64.AppImage appimagetool-x86_64.AppImage runtime-x86_64; do
  "$here/../unix/download.sh" "$tool" "$tools"
done
chmod +x "$tools"/*.AppImage
# The tools are AppImages too: this runs them without FUSE, which a build
# machine may not have
export APPIMAGE_EXTRACT_AND_RUN=1

appdir="$out/AppDir"
rm -rf "$appdir"
mkdir -p "$out"
DESTDIR="$appdir" cmake --install "$build" --prefix /usr

# Where linuxdeploy finds the libraries of Qt and Python, which aren't in
# the system's folders
qt_libraries=$("$qmake" -query QT_INSTALL_LIBS)
LD_LIBRARY_PATH="$qt_libraries${python_library_dir:+:$python_library_dir}${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export LD_LIBRARY_PATH
export QMAKE="$qmake"
export PATH="$tools:$PATH"
set --
if [ -n "$python_library_dir" ]; then
  for dynload in "$appdir"/usr/lib/python3.*/lib-dynload; do
    if [ ! -d "$dynload" ]; then
      echo "There is no Python in $appdir: configure with -DTOPMOD_BUNDLE_PYTHON=ON" >&2
      exit 1
    fi
    # The libraries that Python's extension modules need
    set -- --deploy-deps-only "$dynload"
  done
fi
linuxdeploy-x86_64.AppImage --appdir "$appdir" --plugin qt \
  --executable "$appdir/usr/bin/topmod27" \
  --desktop-file "$appdir/usr/share/applications/topmod27.desktop" \
  --icon-file "$appdir/usr/share/icons/hicolor/256x256/apps/topmod27.png" \
  "$@"

# The licences of the libraries that linuxdeploy took from this system: the
# copyright file of each one's package. (linuxdeploy looks for them too, but
# misses those in /lib, which on Ubuntu is /usr/lib.) Qt's and Python's,
# which aren't the system's, are in share/doc/TopMod27/licenses.
for library in "$appdir"/usr/lib/*.so*; do
  file=$(basename "$library")
  case "$file" in libQt6*|libicu*|libpython*) continue ;; esac
  package=""
  for folder in /usr/lib/x86_64-linux-gnu /lib/x86_64-linux-gnu; do
    for path in "$folder/$file" "$(readlink -f "$folder/$file")"; do
      if [ -z "$package" ] && [ -e "$path" ]; then
        package=$(dpkg-query -S "$path" 2> /dev/null | head -1 | sed 's/[:,].*//') || package=""
      fi
    done
  done
  if [ -z "$package" ] || [ ! -f "/usr/share/doc/$package/copyright" ]; then
    echo "No licence was found for $file" >&2
    exit 1
  fi
  mkdir -p "$appdir/usr/share/doc/$package"
  cp "/usr/share/doc/$package/copyright" "$appdir/usr/share/doc/$package/copyright"
  echo "$file: the licence of $package"
done

# The copyright notices of the third-party code in the Qt libraries and
# plugins that linuxdeploy took, from the SBOM that Qt installs; and the
# licence of ICU, whose libraries come with Qt's
licences="$appdir/usr/share/doc/TopMod27/licenses"
python3 -I "$here/../qt-notices.py" "$("$qmake" -query QT_INSTALL_PREFIX)" "$appdir/usr" \
  "$here/../licenses/Qt" "$licences/Qt/third-party.txt"
if ls "$appdir"/usr/lib/libicu* > /dev/null 2>&1; then
  mkdir -p "$licences/ICU"
  cp "$here/../licenses/ICU/LICENSE" "$licences/ICU/LICENSE"
fi

# Nothing may bring OpenSSL in
openssl=$(find "$appdir" -name 'libssl*' -o -name 'libcrypto*' -o -name '_ssl*.so' -o -name '_hashlib*.so')
if [ -n "$openssl" ]; then
  echo "OpenSSL is in the AppImage: $openssl" >&2
  exit 1
fi

appimage="$out/$name.AppImage"
rm -f "$appimage"
ARCH=x86_64 appimagetool-x86_64.AppImage --no-appstream --runtime-file "$tools/runtime-x86_64" "$appdir" "$appimage"
echo "$appimage: $(stat -c %s "$appimage") bytes ($(( $(stat -c %s "$appimage") / 1048576 )) MiB)"
