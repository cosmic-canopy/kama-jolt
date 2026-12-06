#!/bin/sh
# vendor-jolt.sh — Jolt Physics and its C API, joltc, vendored (AGENTS.package.md, "Vendoring a C library";
# AGENTS.jolt.md § Decided, 2 and 3).
#
# It owns third_party/JoltPhysics/, third_party/joltc/, third_party/VENDORED.md, csrc/units/, and kama.json's `csources`
# array (fenced by its own `"csources": [` line and the `],` that closes it; entries outside third_party/ and csrc/units/
# are kept as written). Nothing
# it writes is hand-edited: upgrading is a change to the constants below (the two pins move together: joltc's
# `src/joltc.cpp` is written against one Jolt release), a run, a read of the diff, and a version bump of the package.
#
# Neither project's tarball is used. joltc has no tags, so both are fetched by commit and the commit is verified, and
# Jolt's tag is checked against its commit as well, since a tag can move (the-mallow-man's `tools/fetch-jolt.sh`).
#
# Jolt is configured through joltc's own CMake, as the package builds it (AGENTS.jolt.md § Decided, 5): cross-platform
# determinism on, single precision, 32-bit object layers (joltc's), and no asserts, profiler, debug renderer,
# ObjectStream, GPU compute or floating-point exceptions. The configuration is built once with ninja, and what it
# compiles (its compile commands) and includes (ninja's record of the compiler's own dependency lists) is copied, byte
# for byte. The defines every Jolt source was compiled with are checked against the list below, which kama.json's
# `cxxflags` repeats, so a pin whose CMake defines something new fails here rather than building differently.
#
# Runs in msys2 UCRT64 (git, cmake, ninja, clang, cygpath) or any shell with git, cmake, ninja and clang.
set -eu

JOLT_TAG=v5.6.0
JOLT_SHA=e77f175595e64cb44218cc9d9d56fc365ad0e36a
JOLT_REPO=https://github.com/jrouwe/JoltPhysics
JOLTC_SHA=886e088675bae3a086f8318c7803f8ee962c2f2c
JOLTC_REPO=https://github.com/amerkoleci/joltc
# What Jolt's CMake defines for every Jolt source under the configuration below. NDEBUG is its Release build's; the
# package defines JPH_NO_DEBUG in its place, so a debug and a release build compile the same Jolt (AGENTS.jolt.md §
# Decided, 5).
JOLT_DEFINES="-DJPH_CROSS_PLATFORM_DETERMINISTIC -DJPH_OBJECT_LAYER_BITS=32 -DNDEBUG"

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT
fail() { echo "vendor-jolt: $1" >&2; exit 1; }
for t in git cmake ninja clang; do command -v "$t" >/dev/null 2>&1 || fail "needs $t on PATH"; done
native() { if command -v cygpath >/dev/null 2>&1; then cygpath -m "$1"; else printf '%s\n' "$1"; fi; }

fetch() {   # dir, repo, sha
  git init -q "$WORK/$1"
  git -C "$WORK/$1" fetch -q --depth 1 "$2" "$3" || fail "could not fetch $2 at $3"
  git -C "$WORK/$1" checkout -q FETCH_HEAD
  [ "$(git -C "$WORK/$1" rev-parse HEAD)" = "$3" ] || fail "$2: what was fetched is not $3"
}
fetch JoltPhysics "$JOLT_REPO" "$JOLT_SHA"
fetch joltc "$JOLTC_REPO" "$JOLTC_SHA"
TAGGED=$(git ls-remote --tags "$JOLT_REPO" "refs/tags/$JOLT_TAG" | cut -f1)
[ "$TAGGED" = "$JOLT_SHA" ] || fail "Jolt's $JOLT_TAG is $TAGGED now, not $JOLT_SHA: the tag moved"

# Configure and build once, to learn what the configuration compiles and what that includes.
BUILD="$WORK/build"
cmake -S "$WORK/joltc" -B "$BUILD" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=clang \
  -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_EXPORT_COMPILE_COMMANDS=ON -DJOLT_PHYSICS_ROOT="$(native "$WORK/JoltPhysics")" \
  -DJPH_SAMPLES=OFF -DJPH_TESTS=OFF -DJPH_INSTALL=OFF -DUSE_ASSERTS=OFF -DDOUBLE_PRECISION=OFF \
  -DCROSS_PLATFORM_DETERMINISTIC=ON -DFLOATING_POINT_EXCEPTIONS_ENABLED=OFF \
  -DDEBUG_RENDERER_IN_DEBUG_AND_RELEASE=OFF -DDEBUG_RENDERER_IN_DISTRIBUTION=OFF \
  -DPROFILER_IN_DEBUG_AND_RELEASE=OFF -DPROFILER_IN_DISTRIBUTION=OFF -DENABLE_OBJECT_STREAM=OFF \
  -DJPH_USE_DX12=OFF -DJPH_USE_VK=OFF -DJPH_USE_MTL=OFF -DJPH_USE_CPU_COMPUTE=OFF \
  -DINTERPROCEDURAL_OPTIMIZATION=OFF -DGENERATE_DEBUG_SYMBOLS=OFF > "$WORK/configure.log" 2>&1 \
  || { tail -20 "$WORK/configure.log" >&2; fail "joltc's configure failed"; }
grep -q 'Using provided JOLT_PHYSICS_ROOT' "$WORK/configure.log" || fail "joltc's configure did not use the fetched Jolt"
# Leave cores for whatever else the machine runs.
ninja -C "$BUILD" -j 6 joltc > "$WORK/build.log" 2>&1 || { tail -20 "$WORK/build.log" >&2; fail "the build failed"; }

MJOLT=$(native "$WORK/JoltPhysics")
MJOLTC=$(native "$WORK/joltc")
CC_JSON="$BUILD/compile_commands.json"
{
  grep -oE "\"file\": \"$MJOLT/Jolt/[A-Za-z0-9_/.+-]+\.cpp\"" "$CC_JSON" | sed "s|^\"file\": \"$MJOLT/|JoltPhysics/|; s|\"$||"
  grep -oE "\"file\": \"$MJOLTC/src/[A-Za-z0-9_/.+-]+\.(c|cpp)\"" "$CC_JSON" | sed "s|^\"file\": \"$MJOLTC/|joltc/|; s|\"$||"
} | sort -u > "$WORK/sources"
JOLT_N=$(grep -c '^JoltPhysics/' "$WORK/sources" || true)
JOLTC_N=$(grep -c '^joltc/' "$WORK/sources" || true)
[ "$JOLT_N" -gt 0 ] && [ "$JOLTC_N" -gt 0 ] || fail "no sources found in the compile commands"
[ "$(grep -c '"file": ' "$CC_JSON")" -eq $((JOLT_N + JOLTC_N + 1)) ] \
  || fail "the compile commands hold a source outside Jolt's and joltc's trees and Jolt's precompiled header"

# Every Jolt source's defines, as one sorted line each, must be the one line expected.
EXPECTED=$(printf '%s\n' $JOLT_DEFINES | sort | tr '\n' ' ')
# Each entry's "command" line comes before its "file" line, so the last command seen is the file's.
awk -v jolt="\"file\": \"$MJOLT/Jolt/" '
  /^ *"command": / { command = $0; next }
  index($0, jolt) && /\.cpp",?$/ { print command }
' "$CC_JSON" | while IFS= read -r c; do
  printf '%s\n' "$c" | grep -oE -- '-D[A-Za-z0-9_]+(=[A-Za-z0-9_]+)?' | sort | tr '\n' ' '; echo
done | sort -u > "$WORK/defines"
[ -s "$WORK/defines" ] || fail "no compile command found for Jolt's sources"
[ "$(wc -l < "$WORK/defines" | tr -d ' ')" = 1 ] || fail "Jolt's sources were compiled with more than one set of defines"
[ "$(cat "$WORK/defines")" = "$EXPECTED" ] \
  || fail "Jolt's sources were compiled with '$(cat "$WORK/defines")', not '$EXPECTED': read the pin's CMake"

# What they include, from ninja's record, within the two trees.
ninja -C "$BUILD" -t deps > "$WORK/deps"
{
  grep -oE "$MJOLT/Jolt/[A-Za-z0-9_/.+-]+" "$WORK/deps" | sed "s|^$MJOLT/|JoltPhysics/|"
  grep -oE "$MJOLTC/(include|src)/[A-Za-z0-9_/.+-]+" "$WORK/deps" | sed "s|^$MJOLTC/|joltc/|"
  cat "$WORK/sources"
} | sort -u > "$WORK/closure"
grep -q '^joltc/include/joltc.h$' "$WORK/closure" || fail "joltc.h is not in what the build included"

# The trees, pristine.
rm -rf "$ROOT/third_party/JoltPhysics" "$ROOT/third_party/joltc"
while IFS= read -r f; do
  mkdir -p "$ROOT/third_party/$(dirname "$f")"
  cp "$WORK/$f" "$ROOT/third_party/$f"
done < "$WORK/closure"
cp "$WORK/JoltPhysics/LICENSE" "$ROOT/third_party/JoltPhysics/LICENSE"
cp "$WORK/joltc/LICENSE" "$ROOT/third_party/joltc/LICENSE"
cat > "$ROOT/third_party/VENDORED.md" <<EOF
# Vendored by tools/vendor-jolt.sh. Do not edit: run the script.

- \`JoltPhysics/\`: Jolt Physics $JOLT_TAG ($JOLT_REPO, commit $JOLT_SHA), MIT license (\`JoltPhysics/LICENSE\`): the
  $JOLT_N sources joltc's CMake compiles with cross-platform determinism on and the debug renderer, profiler,
  ObjectStream and GPU compute off, and the $(($(grep -c '^JoltPhysics/' "$WORK/closure") - JOLT_N)) files they include.
  Its \`Assets/\`, samples and tests are not here.
- \`joltc/\`: joltc ($JOLTC_REPO, commit $JOLTC_SHA, "Update to official JoltPhysics v5.6.0"), MIT license
  (\`joltc/LICENSE\`): its $JOLTC_N sources and its header.
EOF

# Each Jolt source is compiled through a wrapper of one line in csrc/units/, never as a `csources` entry of its own:
# kama puts an entry's folder on the include path of the whole program's every file, and Jolt's folders hold
# `Math/Math.h`, `Core/Memory.h`, `Core/Mutex.h` and `Core/Semaphore.h`, which a C file's `<math.h>`, `<memory.h>`,
# `<mutex.h>` or `<semaphore.h>` would find first (on a file system that ignores case, the first also by its case).
# csrc/units/ holds no header, and Jolt's own `<Jolt/...>` includes resolve under `cincludes`' third_party/JoltPhysics.
# joltc's src/ holds no header, so its sources are entries as they are (KAMA_GAPS.md, KJOLT-1).
rm -rf "$ROOT/csrc/units"
mkdir -p "$ROOT/csrc/units"
: > "$WORK/entries"
while IFS= read -r f; do
  case "$f" in
    JoltPhysics/Jolt/*)
      inner=${f#JoltPhysics/}
      flat=$(printf '%s\n' "${inner#Jolt/}" | tr '/' '_')
      [ ! -e "$ROOT/csrc/units/$flat" ] || fail "two of Jolt's sources flatten to csrc/units/$flat"
      {
        echo "// Written by tools/vendor-jolt.sh. Do not edit: run the script."
        echo "// Jolt's $inner, compiled from here so that its folder never joins every file's include path (KAMA_GAPS.md, KJOLT-1)."
        echo "#include <$inner>"
      } > "$ROOT/csrc/units/$flat"
      echo "csrc/units/$flat" >> "$WORK/entries" ;;
    *) echo "third_party/$f" >> "$WORK/entries" ;;
  esac
done < "$WORK/sources"

# kama.json's csources: the vendored entries regenerated, every other entry kept.
KJ="$ROOT/kama.json"
grep -q '^  "csources": \[$' "$KJ" || fail 'kama.json has no `  "csources": [` line of its own'
awk -v list="$WORK/entries" '
  /^  "csources": \[$/ { print; inside = 1; next }
  inside && /^  \],?$/ {
    n = 0; while ((getline f < list) > 0) entries[++n] = f
    for (i = 1; i <= n; i++) printf "%s    \"%s\"", (kept || i > 1 ? ",\n" : ""), entries[i]
    printf "\n"; print; inside = 0; next
  }
  inside && /"(third_party|csrc\/units)\// { next }
  inside { sub(/,$/, ""); printf "%s%s", (kept ? ",\n" : ""), $0; kept = 1; next }
  { print }
' "$KJ" > "$WORK/kama.json"
mv "$WORK/kama.json" "$KJ"
echo "vendor-jolt: Jolt $JOLT_TAG, $JOLT_N sources; joltc ${JOLTC_SHA%"${JOLTC_SHA#???????}"}, $JOLTC_N sources; $(wc -l < "$WORK/closure" | tr -d ' ') files"
