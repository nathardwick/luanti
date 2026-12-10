#!/bin/bash
# ShedCraft: copies our pictures over the engine's own, as listed in
# shedcraft/branding.txt. Run from the top of the engine, before the build:
#   shedcraft/apply_branding.sh [folder the pictures come from]
# The folder defaults to shedcraft/branding. If any listed picture is
# missing, nothing is copied and the build stops, naming every missing one.
set -e

list=shedcraft/branding.txt
from=${1:-shedcraft/branding}

# Read the list: skip comments and blank lines.
wanted=()
while IFS= read -r line || [ -n "$line" ]; do
	line="${line%%#*}"
	line="$(echo "$line" | xargs)"
	[ -n "$line" ] && wanted+=("$line")
done < "$list"

if [ ${#wanted[@]} -eq 0 ]; then
	echo "Branding: $list lists no pictures, so the engine keeps its own."
	exit 0
fi

# Check every picture is there before copying any.
missing=()
for path in "${wanted[@]}"; do
	[ -f "$from/$path" ] || missing+=("$from/$path")
done
if [ ${#missing[@]} -gt 0 ]; then
	echo "Branding: these pictures are listed in $list but missing:"
	printf '  %s\n' "${missing[@]}"
	echo "The build stops here, so a release never goes out half branded."
	exit 1
fi

for path in "${wanted[@]}"; do
	mkdir -p "$(dirname "$path")"
	cp -v "$from/$path" "$path"
done
echo "Branding: ${#wanted[@]} pictures copied in."
