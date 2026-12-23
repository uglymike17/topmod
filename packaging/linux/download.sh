#!/bin/sh
# Downloads a file that downloads.sha256 lists into a folder, and checks its
# SHA256; a file that is there already with that sum is kept.
#   download.sh <file name> <folder>
set -eu
name=$1
folder=$2
list="$(dirname "$0")/downloads.sha256"
line=$(awk -v name="$name" '$1 !~ /^#/ && $2 == name { print; exit }' "$list")
if [ -z "$line" ]; then
  echo "$name is not in $list" >&2
  exit 1
fi
sum=$(echo "$line" | awk '{ print $1 }')
url=$(echo "$line" | awk '{ print $3 }')
mkdir -p "$folder"
file="$folder/$name"
if [ -f "$file" ] && echo "$sum  $file" | sha256sum -c --status; then
  exit 0
fi
rm -f "$file" "$file.part"
curl -fsSL --retry 3 -o "$file.part" "$url"
if ! echo "$sum  $file.part" | sha256sum -c --status; then
  echo "$name from $url does not have the SHA256 in $list" >&2
  rm -f "$file.part"
  exit 1
fi
mv "$file.part" "$file"
