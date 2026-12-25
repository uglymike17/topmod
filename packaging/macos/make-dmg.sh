#!/bin/sh
# Makes the .dmg from a Release build. Run by the "packages" target:
#   cmake --build build/macos --target packages
# with the build folder, the folder to make it in, its name (without .dmg)
# and the name of its volume.
#
# The program is installed into <out>/dmg/TopMod27.app, with Qt (macdeployqt)
# and, if it is configured with -DTOPMOD_BUNDLE_PYTHON=ON, its Python. Every
# program and library in it is made arm64 only, as TopMod27 is, and must need
# no library but those in the app and the system's. Then everything is
# signed ad hoc, from the inside out: the libraries and plugins, the
# frameworks, the app; and checked with codesign --verify --deep --strict.
# There is no Apple developer account behind it and it isn't notarized: the
# README says how to open it.
set -eu
build=$1
out=$2
name=$3
volume=$4

stage="$out/dmg"
app="$stage/TopMod27.app"
dmg="$out/$name.dmg"
rm -rf "$stage"
rm -f "$dmg"
mkdir -p "$out"
cmake --install "$build" --prefix "$stage"
if [ ! -d "$app/Contents/Frameworks/QtCore.framework" ]; then
  echo "macdeployqt didn't put Qt into $app" >&2
  exit 1
fi

# Every program and library: the files that lipo knows
machos="$out/machos.txt"
find "$app/Contents" -type f | sort | while read -r file; do
  if lipo -archs "$file" > /dev/null 2>&1; then
    echo "$file"
  fi
done > "$machos"

# Only arm64: Qt's are for Intel too
while read -r file; do
  archs=$(lipo -archs "$file")
  case " $archs " in
    *" arm64 "*) ;;
    *) echo "$file is not for arm64 ($archs)" >&2; exit 1 ;;
  esac
  if [ "$archs" != arm64 ]; then
    lipo -thin arm64 -output "$file.thin" "$file"
    mv "$file.thin" "$file"
  fi
done < "$machos"

# What they load: from the app (@executable_path, @loader_path, @rpath,
# which macdeployqt points into it) or from the system
outside=$(while read -r file; do
  otool -L "$file" | tail -n +2 | awk '{ print $1 }'
done < "$machos" | sort -u | grep -v -e '^@executable_path/' -e '^@loader_path/' -e '^@rpath/' \
  -e '^/usr/lib/' -e '^/System/Library/' || true)
if [ -n "$outside" ]; then
  echo "The app needs libraries from outside of it and of the system: $outside" >&2
  exit 1
fi
# Its rpaths may point only into it
rpaths=$(while read -r file; do
  otool -l "$file" | awk '$1 == "cmd" { cmd = $2 } cmd == "LC_RPATH" && $1 == "path" { print $2 }'
done < "$machos" | sort -u | grep -v -e '^@executable_path' -e '^@loader_path' || true)
if [ -n "$rpaths" ]; then
  echo "The app looks for libraries outside of it: $rpaths" >&2
  exit 1
fi

# Nothing may bring OpenSSL in
openssl=$(find "$app" -name 'libssl*' -o -name 'libcrypto*' -o -name '_ssl*.so' -o -name '_hashlib*.so')
if [ -n "$openssl" ]; then
  echo "OpenSSL is in the app: $openssl" >&2
  exit 1
fi

# Signed ad hoc, inside out: first the libraries, plugins and Python's
# extension modules that aren't in a framework, then each framework (which
# signs its binary), last the app (which signs Contents/MacOS/TopMod27)
sign() {
  codesign --force --sign - --timestamp=none "$@"
}
grep -v -e '\.framework/' -e '/Contents/MacOS/' "$machos" | while read -r file; do
  sign "$file"
done
for framework in "$app"/Contents/Frameworks/*.framework; do
  sign "$framework"
done
sign "$app"
rm "$machos"
codesign --verify --deep --strict --verbose=2 "$app"

# The .dmg: the app, and a link to Applications to drag it to
ln -s /Applications "$stage/Applications"
hdiutil create -quiet -volname "$volume" -srcfolder "$stage" -fs HFS+ -format UDZO -ov "$dmg"
sign "$dmg"
codesign --verify --strict --verbose=2 "$dmg"
echo "$dmg: $(stat -f %z "$dmg") bytes ($(( $(stat -f %z "$dmg") / 1048576 )) MiB)"
