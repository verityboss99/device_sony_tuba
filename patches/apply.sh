#!/usr/bin/env bash
# Run from the Android source root. Check every patch before modifying anything.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
pending=()
for project in build/make frameworks/av hardware/interfaces hardware/libhardware hardware/ril system/bt system/core; do
    patch="$here/${project//\//-}.patch"
    test -e "$project/.git" || { echo "Missing project $project" >&2; exit 1; }
    if git -C "$project" apply --reverse --check "$patch" 2>/dev/null; then
        echo "Already applied to $project"
    else
        git -C "$project" apply --check "$patch"
        pending+=("$project")
    fi
done
for project in "${pending[@]}"; do
    git -C "$project" apply "$here/${project//\//-}.patch"
    echo "Patched $project"
done
