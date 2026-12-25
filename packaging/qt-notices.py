# Writes the copyright notices of the third-party code that is built into
# the Qt libraries and plugins of a package:
#   python3 -I qt-notices.py <Qt's folder> <package folder> <licence folder> <output file>
#
# Qt lists that code in the SBOM it installs (<Qt's folder>/sbom/*.spdx),
# which it makes from the qt_attribution.json files of its source: each
# library and plugin, the code built into it, and that code's copyright
# notice and licence. This takes the Qt libraries and plugins found in the
# package folder, follows what each of them is built from, and writes the
# notices of that code, with the name of the licence file for each one in
# the licence folder (Qt's LICENSES folders, as packaging/licenses/Qt).
#
# A Qt library or plugin in the package that the SBOM doesn't list, or a
# licence without its file, is an error: the notices would be incomplete.

import glob
import os
import re
import sys

qt, package, licences, output = sys.argv[1:5]


def read_spdx(path):
    """The packages of an SPDX tag-value file, the files that each one
    contains, and the relationships between them."""
    elements = {}
    relationships = []
    current = None
    with open(path, encoding="utf-8") as f:
        lines = iter(f.read().splitlines())
    for line in lines:
        tag, _, value = line.partition(": ")
        if value.startswith("<text>"):
            value = value[len("<text>"):]
            while not value.endswith("</text>"):
                value += "\n" + next(lines)
            value = value[: -len("</text>")]
        # A package or a file starts with its name, then its SPDXID
        if tag in ("PackageName", "FileName"):
            current = {tag: value}
        elif tag == "SPDXID" and current is not None:
            current["id"] = value
            elements[value] = current
        elif tag == "Relationship":
            a, kind, b = value.split()
            relationships.append((a, kind, b))
        elif current is not None and tag:
            current.setdefault(tag, value)
    return elements, relationships


def key(name):
    """A binary's name without its version or folder: libQt6Core.so.6.12.1
    and libQt6Core.so.6 are libqt6core.so; Qt6Core.dll is qt6core.dll."""
    name = os.path.basename(name).lower()
    return re.sub(r"\.so(\.[0-9]+)*$", ".so", name)


elements = {}
relationships = []
for path in sorted(glob.glob(os.path.join(qt, "sbom", "*.spdx"))):
    if path.endswith(".source.spdx"):
        continue
    e, r = read_spdx(path)
    elements.update(e)
    relationships += r
if not elements:
    sys.exit(f"qt-notices.py: {qt}/sbom has no SPDX files: is this a Qt 6.8 or newer from The Qt Company?")

depends = {}
binaries = {}  # key -> the package that contains the binary
plugin_types = set()
for a, kind, b in relationships:
    if kind == "DEPENDS_ON":
        depends.setdefault(a, []).append(b)
    elif kind == "CONTAINS" and b in elements and "FileName" in elements[b] and a in elements:
        name = elements[b]["FileName"]
        if elements[b].get("FileType") == "BINARY":
            binaries[key(name)] = a
            parts = name.replace("\\", "/").split("/")
            if "plugins" in parts[:-2]:
                plugin_types.add(parts[parts.index("plugins") + 1])


def attribution(package_id):
    """The qt_attribution.json entry that a package comes from, or None"""
    comment = elements.get(package_id, {}).get("PackageComment", "")
    if "qt_attribution.json" not in comment:
        return None
    entry = dict(re.findall(r"^\s*(Id|Name): (.*)$", comment, re.M))
    return entry


# The Qt binaries in the package
shipped = {}  # package id -> the files in the package
missing = []
for folder, folders, files in os.walk(package):
    folders.sort()
    for name in sorted(files):
        path = os.path.join(folder, name)
        relative = os.path.relpath(path, package).replace(os.sep, "/")
        # As the links of a framework to its binary: the binary is there too
        if os.path.islink(path):
            continue
        # A framework's binary has the framework's name: QtCore
        found = binaries.get(key(name))
        if found:
            shipped.setdefault(found, []).append(relative)
        elif (re.match(r"^(lib)?qt6", name.lower()) and re.search(r"\.(dll|so|dylib)", name.lower())) \
                or os.path.basename(folder) in plugin_types and re.search(r"\.(dll|so|dylib)$", name.lower()) \
                or re.search(r"(^|/)%s\.framework/" % re.escape(name), relative) and name.startswith("Qt"):
            missing.append(relative)
if missing:
    sys.exit("qt-notices.py: the SBOM in %s/sbom doesn't list these Qt files of the package: %s" % (qt, ", ".join(missing)))
if not shipped:
    sys.exit(f"qt-notices.py: no Qt library or plugin of {qt} is in {package}")

# What each one is built from: the packages it depends on, as far as they
# aren't other libraries or plugins of the package. Not the targets that
# only carry the build's settings (Platform, PlatformModuleInternal,
# GlobalConfig...): what hangs off them is CMake code of Qt's build system.
build_system = re.compile(r"^(Platform([A-Za-z]*Internal)?|GlobalConfig(Private)?)$")
found = {}  # attribution package id -> files of the package that have it
for start, files in shipped.items():
    seen = {start}
    todo = [start]
    while todo:
        for b in depends.get(todo.pop(), []):
            if b in seen or b in shipped or build_system.match(elements.get(b, {}).get("PackageName", "")):
                continue
            seen.add(b)
            todo.append(b)
            if attribution(b):
                found.setdefault(b, set()).update(files)
if not found:
    sys.exit("qt-notices.py: the SBOM names no third-party code in these Qt files, which can't be right")


def licence_files(expression):
    names = []
    for licence in re.findall(r"[A-Za-z0-9.+-]+", expression):
        if licence in ("AND", "OR", "WITH"):
            continue
        file = licence + ".txt"
        if not os.path.exists(os.path.join(licences, file)):
            sys.exit(f"qt-notices.py: {licence} has no licence file in {licences}")
        names.append(file)
    return names


version = next((e["PackageVersion"] for e in elements.values() if e.get("PackageName") == "Core"), "")
entries = []
for package_id, files in found.items():
    element = elements[package_id]
    entry = attribution(package_id)
    licence = element.get("PackageLicenseConcluded", "NOASSERTION")
    copyright = element.get("PackageCopyrightText", "NOASSERTION").strip()
    if licence == "NOASSERTION" or copyright == "NOASSERTION" or not copyright:
        sys.exit(f"qt-notices.py: {entry['Name']} has no licence or copyright notice in the SBOM")
    title = entry["Name"]
    if element.get("PackageVersion", "unknown") not in ("unknown", "NOASSERTION", ""):
        title += " " + element["PackageVersion"]
    entries.append((entry["Name"].lower(), entry["Id"], title, licence, licence_files(licence), copyright, sorted(files)))
# One entry per attribution: the same code may reach several libraries
merged = {}
for sort, ident, title, licence, files, copyright, where in sorted(entries):
    if ident in merged:
        merged[ident][5].extend(w for w in where if w not in merged[ident][5])
    else:
        merged[ident] = [sort, title, licence, files, copyright, list(where)]

with open(output + ".part", "w", encoding="utf-8", newline="\n") as out:
    out.write(f"Third-party code in the Qt {version} libraries of this package\n")
    out.write("=" * (len(f"Third-party code in the Qt {version} libraries of this package")) + "\n\n")
    out.write(
        "Qt builds code from other projects into its libraries and plugins. These\n"
        "are the copyright notices and licences of that code, for the Qt files\n"
        "that come with TopMod27, as Qt lists them in the SBOM that it installs\n"
        "with itself, which it makes from the qt_attribution.json files of its\n"
        "source. The licence texts are in the files named, in this folder.\n")
    for sort, title, licence, files, copyright, where in sorted(merged.values()):
        out.write("\n" + "-" * 72 + "\n")
        out.write(f"{title}\n")
        out.write(f"In: {', '.join(sorted(where))}\n")
        out.write(f"Licence: {licence} ({', '.join(files)})\n\n")
        out.write(copyright + "\n")
os.replace(output + ".part", output)
print(f"{output}: the notices of {len(merged)} pieces of third-party code in "
      f"{sum(len(f) for f in shipped.values())} Qt files")
