# Installs the Python that runs this script where TopMod27 finds a Python of
# its own (see PyDLFL::start):
#   python3.X -I bundle-python.py <library folder> <extension folder> <licence folder>
#
# - <library folder>/python3XY.zip: the standard library, compiled, as in
#   python.org's embeddable package for Windows. It is stored, not
#   compressed: Python then reads it without zlib, and the packages are
#   compressed anyway.
# - <extension folder>: the extension modules.
# - <licence folder>/LICENSE.txt: Python's licence.
#
# In the AppImage these are <prefix>/lib and <prefix>/lib/python3.X/
# lib-dynload; in TopMod27.app, Contents/Resources and Contents/Frameworks/
# python/lib-dynload, where macOS wants code. There, an extension module
# that links to Python's library finds it in Contents/Frameworks, and each
# one changed is signed again (ad hoc).
#
# Left out: what a program's scripts don't need (Python's tests, IDLE, Tk,
# turtle, pip and venv, which need a python program) and OpenSSL, if this
# Python has it. The libraries that the extension modules need are
# linuxdeploy's to bundle.

import os
import py_compile
import subprocess
import re
import shutil
import sys
import sysconfig
import zipfile

library_folder, extensions, licences = sys.argv[1:4]
stdlib = sysconfig.get_paths()["stdlib"]
dynload = os.path.join(stdlib, "lib-dynload")
library = os.path.join(library_folder, f"python{sys.version_info.major}{sys.version_info.minor}.zip")

# Folders of the standard library, and its files at the top
left_out = {"test", "idlelib", "tkinter", "turtledemo", "ensurepip", "venv", "lib-dynload",
            "site-packages", "__pycache__", "__phello__"}
left_out_files = {"turtle.py", "LICENSE.txt"}
left_out_modules = re.compile(r"^(_ssl|_hashlib|_tkinter|readline|_curses.*|_dbm|_gdbm|_test.*|xx.*|_xx.*|_ctypes_test)\.")


def wanted(relative):
    parts = relative.split(os.sep)
    if parts[0] in left_out or parts[0].startswith("config-") or "__pycache__" in parts:
        return False
    # The tests of a package, as in sqlite3/test
    if any(part in ("test", "tests", "idle_test") for part in parts[:-1]):
        return False
    return not (len(parts) == 1 and parts[0] in left_out_files)


os.makedirs(os.path.dirname(library), exist_ok=True)
compiled = os.path.join(os.path.dirname(library), "bundle-python.pyc")
count = 0
with zipfile.ZipFile(library + ".part", "w", zipfile.ZIP_STORED) as archive:
    for folder, folders, files in os.walk(stdlib):
        folders.sort()
        for name in sorted(files):
            path = os.path.join(folder, name)
            relative = os.path.relpath(path, stdlib)
            if not wanted(relative):
                continue
            entry = relative.replace(os.sep, "/")
            if name.endswith(".py"):
                # As in the embeddable package: the .pyc in the place of the .py
                py_compile.compile(path, cfile=compiled, dfile=entry, doraise=True,
                                   invalidation_mode=py_compile.PycInvalidationMode.UNCHECKED_HASH)
                archive.write(compiled, entry + "c")
                count += 1
            elif not name.endswith((".pyc", ".exe")):
                archive.write(path, entry)
os.remove(compiled)
os.replace(library + ".part", library)

os.makedirs(extensions, exist_ok=True)
modules = []
for name in sorted(os.listdir(dynload)):
    if name.endswith(".so") and not left_out_modules.match(name):
        shutil.copy2(os.path.join(dynload, name), extensions)
        modules.append(name.split(".")[0])
        if sys.platform == "darwin":
            module = os.path.join(extensions, name)
            links = subprocess.run(["otool", "-L", module], check=True, capture_output=True, text=True).stdout
            for link in re.findall(r"^\s+(\S*/libpython[0-9.]+\.dylib) ", links, re.M):
                subprocess.run(["install_name_tool", "-change", link,
                                "@executable_path/../Frameworks/" + os.path.basename(link), module], check=True)
                subprocess.run(["codesign", "--force", "--sign", "-", module], check=True, capture_output=True)

os.makedirs(licences, exist_ok=True)
shutil.copy2(os.path.join(stdlib, "LICENSE.txt"), os.path.join(licences, "LICENSE.txt"))

print(f"Python {sys.version.split()[0]}: {count} modules in {library}, "
      f"{len(modules)} in {extensions}: {' '.join(modules)}")
