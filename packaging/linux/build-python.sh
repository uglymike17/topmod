#!/bin/sh
# Builds Python from python.org's source, for the AppImage:
#   build-python.sh <version> <prefix>
# Its version must have a line in downloads.sha256. It is a shared library
# that TopMod links to, with its standard library, but without OpenSSL
# (TopMod's scripts don't go on the internet; hashlib then takes Python's
# own SHA-2, SHA-3, BLAKE2 and MD5) and without the modules that a program's
# scripts don't need: Tk, readline, curses, dbm and Python's own tests.
# Needs the development packages of zlib, bzip2, xz, libffi, SQLite, zstd
# and libuuid; a module whose library is missing is left out.
set -eu
version=$1
prefix=$2
here=$(cd "$(dirname "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

"$here/download.sh" "Python-$version.tar.xz" "$work"
tar -xJf "$work/Python-$version.tar.xz" -C "$work"
cd "$work/Python-$version"
# py_cv_module_<name>=n/a leaves a module out, whatever is installed
./configure --prefix="$prefix" --enable-shared --without-ensurepip --disable-test-modules \
  --without-system-libmpdec --without-system-expat \
  LDFLAGS="-Wl,-rpath,$prefix/lib" \
  py_cv_module__ssl=n/a py_cv_module__hashlib=n/a \
  py_cv_module__tkinter=n/a py_cv_module_readline=n/a \
  py_cv_module__curses=n/a py_cv_module__curses_panel=n/a \
  py_cv_module__dbm=n/a py_cv_module__gdbm=n/a > "$work/configure.log" || { cat "$work/configure.log"; exit 1; }
make -j"$(nproc)" > "$work/make.log" 2>&1 || { tail -50 "$work/make.log"; exit 1; }
# What was left out, and why
sed -n '/^The necessary bits to build these optional modules were not found/,/^$/p;/^Following modules built successfully but were removed/,/^$/p' "$work/make.log"
make install > /dev/null

major_minor=$(echo "$version" | cut -d. -f1-2)
python="$prefix/bin/python$major_minor"
"$python" -c "import sys; assert sys.version.split()[0] == '$version', sys.version"
if "$python" -c "import ssl" 2> /dev/null; then
  echo "This Python has the ssl module" >&2
  exit 1
fi
if find "$prefix" -name 'libssl*' -o -name 'libcrypto*' -o -name '_ssl*.so' -o -name '_hashlib*.so' | grep .; then
  echo "This Python has OpenSSL" >&2
  exit 1
fi
"$python" -c "import hashlib, random, zlib, ctypes, sqlite3, lzma, bz2, decimal; print(hashlib.sha256(b'TopMod').hexdigest())"
