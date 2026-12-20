#!/usr/bin/env bash
# Checks that the template still builds after scripts/rename.py: copies the
# working tree to a temporary folder, renames it, builds it and runs its
# tests. The copy doesn't install its plugins (COPY_PLUGINS=OFF).
set -euo pipefail

root="$(cd "$(dirname "$0")/.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT

# Share JUCE with the original checkout rather than cloning it again.
export CPM_SOURCE_CACHE="${CPM_SOURCE_CACHE:-$root/.cpm}"

echo "== copying the template to $work"
cd "$root"
git ls-files -z --cached --others --exclude-standard | while IFS= read -r -d '' file; do
    [ -e "$file" ] && printf '%s\0' "$file"
done | tar --null -T - -cf - | tar -xf - -C "$work"

cd "$work"
git init -q
git add -A
git -c user.name=test -c user.email=test@example.invalid commit -q -m template

echo "== renaming"
python3 scripts/rename.py "Rename Check" --company "Check Company" \
    --bundle-id com.example.renamecheck --manufacturer Rchk --code Rnc1

grep -q 'set(PLUGIN_TARGET            "RenameCheck")' CMakeLists.txt
grep -q '<title>Rename Check</title>' ui/index.html

echo "== building"
# Use the first ninja on PATH that runs (a broken wrapper can come first).
generator=()
while IFS= read -r candidate; do
    if "$candidate" --version >/dev/null 2>&1; then
        generator=(-G Ninja "-DCMAKE_MAKE_PROGRAM=$candidate")
        break
    fi
done < <(type -ap ninja)
cmake -S . -B build "${generator[@]}" -DCOPY_PLUGINS=OFF -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel

echo "== testing"
ctest --test-dir build --output-on-failure --no-tests=error

plist="build/RenameCheck_artefacts/Debug/VST3/Rename Check.vst3/Contents/Info.plist"
if [ "$(uname)" = Darwin ]; then
    grep -q 'com.example.renamecheck' "$plist"
fi

echo "== rename check passed"
