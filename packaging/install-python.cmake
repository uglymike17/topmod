# Installs python.org's embeddable Python next to topmod27.exe, so that the
# program runs it and no other Python (see PyDLFL::start). Run at install
# time, with PYTHON_VERSION, PYTHON_SHA256 and PYTHON_CACHE set: the folder
# that keeps the download between installs.

if(NOT PYTHON_SHA256)
  message(FATAL_ERROR
    "packaging/python-embed.sha256 has no checksum for python-${PYTHON_VERSION}-embed-amd64.zip. "
    "Add the one python.org gives, build with a Python listed there, "
    "or configure with -DTOPMOD_BUNDLE_PYTHON=OFF to install without Python's library.")
endif()

set(name "python-${PYTHON_VERSION}-embed-amd64.zip")
set(zip "${PYTHON_CACHE}/${name}")
# Skipped when the file is there and has this checksum; a download with
# another one is an error
file(DOWNLOAD "https://www.python.org/ftp/python/${PYTHON_VERSION}/${name}" "${zip}"
  EXPECTED_HASH SHA256=${PYTHON_SHA256}
  STATUS status)
list(GET status 0 code)
if(NOT code EQUAL 0)
  file(REMOVE "${zip}")
  message(FATAL_ERROR "Could not download ${name}: ${status}")
endif()

set(unpacked "${PYTHON_CACHE}/${PYTHON_VERSION}")
file(REMOVE_RECURSE "${unpacked}")
file(ARCHIVE_EXTRACT INPUT "${zip}" DESTINATION "${unpacked}")

# Not the programs, which TopMod27 doesn't need, nor the Visual C++ runtime,
# which is installed with the program's own. Nor OpenSSL, which only the ssl
# module needs (TopMod27's scripts don't go on the internet): hashlib then
# takes Python's own SHA-2, SHA-3, BLAKE2 and MD5, which random uses too.
file(GLOB files "${unpacked}/*")
list(FILTER files EXCLUDE REGEX "/(python\\.exe|pythonw\\.exe|python\\.cat|LICENSE\\.txt|vcruntime[^/]*\\.dll)$")
list(FILTER files EXCLUDE REGEX "/(libcrypto-[^/]*\\.dll|libssl-[^/]*\\.dll|_ssl\\.pyd|_hashlib\\.pyd)$")
file(INSTALL ${files} DESTINATION "${CMAKE_INSTALL_PREFIX}")
file(INSTALL "${unpacked}/LICENSE.txt" DESTINATION "${CMAKE_INSTALL_PREFIX}/licenses/Python")
