#!/bin/sh
# Builds Python from python.org's source, for the AppImage and the macOS
# app:
#   build-python.sh <version> <prefix>
# Its version must have a line in downloads.sha256. It is a shared library
# that TopMod27 links to, with its standard library, but without OpenSSL
# (TopMod27's scripts don't go on the internet; hashlib then takes Python's
# own SHA-2, SHA-3, BLAKE2 and MD5) and without the modules that a program's
# scripts don't need: Tk, readline, curses, dbm and Python's own tests.
#
# On Linux it needs the development packages of zlib, bzip2, xz, libffi,
# SQLite, zstd and libuuid; a module whose library is missing is left out.
# On macOS it takes only the libraries of the system, as the app may load
# no others: not those of Homebrew, which pkg-config would find. macOS has
# no xz or zstd for programs to build with, so lzma and compression.zstd
# are left out there. It is built for the macOS of
# MACOSX_DEPLOYMENT_TARGET, 14.4 if that isn't set: the oldest that Qt 6.12
# supports.
set -eu
version=$1
prefix=$2
here=$(cd "$(dirname "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
system=$(uname -s)

"$here/download.sh" "Python-$version.tar.xz" "$work"
tar -xJf "$work/Python-$version.tar.xz" -C "$work"
cd "$work/Python-$version"
if [ "$system" = Darwin ]; then
  MACOSX_DEPLOYMENT_TARGET=${MACOSX_DEPLOYMENT_TARGET:-14.4}
  export MACOSX_DEPLOYMENT_TARGET
  PKG_CONFIG_LIBDIR=/nonexistent
  export PKG_CONFIG_LIBDIR
  unset PKG_CONFIG_PATH
  set -- py_cv_module__lzma=n/a py_cv_module__zstd=n/a
else
  set -- LDFLAGS="-Wl,-rpath,$prefix/lib"
fi
# py_cv_module_<name>=n/a leaves a module out, whatever is installed
./configure --prefix="$prefix" --enable-shared --without-ensurepip --disable-test-modules \
  --without-system-libmpdec --without-system-expat \
  py_cv_module__ssl=n/a py_cv_module__hashlib=n/a \
  py_cv_module__tkinter=n/a py_cv_module_readline=n/a \
  py_cv_module__curses=n/a py_cv_module__curses_panel=n/a \
  py_cv_module__dbm=n/a py_cv_module__gdbm=n/a "$@" > "$work/configure.log" || { cat "$work/configure.log"; exit 1; }
make -j"$(getconf _NPROCESSORS_ONLN)" > "$work/make.log" 2>&1 || { tail -50 "$work/make.log"; exit 1; }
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
modules="hashlib, random, zlib, ctypes, sqlite3, bz2, decimal"
if [ "$system" = Darwin ]; then
  # Every library of its extension modules is the system's
  outside=$(otool -L "$prefix"/lib/python"$major_minor"/lib-dynload/*.so | grep -v ':$' | awk '{ print $1 }' \
    | grep -v -e '^/usr/lib/' -e '^/System/' -e "^$prefix/lib/libpython" || true)
  if [ -n "$outside" ]; then
    echo "Python's extension modules need libraries that macOS doesn't have: $outside" >&2
    exit 1
  fi
else
  modules="$modules, lzma"
fi
"$python" -c "import $modules; print(hashlib.sha256(b'TopMod').hexdigest())"
