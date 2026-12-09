#!/usr/bin/env bash
# tools/test.sh — @kama/jolt's gate: the roadmap's shape, `kama check` on the package and on its tests (natively and for
# the web), then the tests program built debug and release and run natively, and built for the web, debug and release,
# and run under node. Every leg holds the fixed scene's hash to the one recorded (AGENTS.jolt.md § Decided, 5), so the
# legs together hold Jolt's cross-platform determinism: native against wasm, Jolt at -O0 against Jolt optimized. Every
# leg then runs each of the package's panics, one to a run (tests/src/misuse.kama).
#
#   tools/test.sh
#
# Run it from msys2 UCRT64 on Windows (bash -lic, so emcc and node are on PATH for the wasm leg), or any shell elsewhere.
# Set KAMA inside that shell (`bash -lic 'KAMA=… tools/test.sh'`): one set in Git Bash never reaches it, and the script
# then falls back to ../kama's own build. The run's first step names the compiler it runs.
# A leg with no `emcc` or `node` is skipped, and says so. A build that fails fails its leg: no binary of an earlier
# build is ever run in its place. Every failure is a FAIL line.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"

case "$(uname -s)" in
    MINGW*|MSYS*|CYGWIN*) PLAT="${MSYSTEM:-$(uname -s)}-$(uname -m)"; EXE=.exe ;;
    *) PLAT="$(uname -s)-$(uname -m)"; EXE= ;;
esac
if [ -n "${KAMA:-}" ]; then :
elif command -v kama >/dev/null 2>&1; then KAMA=kama
elif [ -x "$ROOT/../kama/out/$PLAT/kama$EXE" ]; then KAMA="$ROOT/../kama/out/$PLAT/kama$EXE"
else echo "test: no kama (set KAMA)" >&2; exit 1
fi

failed=0
step() { echo; echo "== $*"; }
# Every failure the gate meets is a FAIL line, which CI annotates as it is printed (.github/annotate.awk): kama's own
# errors and a build's log print none. `must` runs a command the gate holds to pass and names it when it does not;
# `quiet` drops a command's output but not must's FAIL line. From kyoten's tools/test.sh.
must() {
    local what="$1"; shift
    "$@" && return 0
    echo "FAIL $what: exit $?"
    failed=1
}
quiet() { "$@" > /dev/null; }
gateCase() {
    local name="$1" want="$2" got="$3"
    if [ "$got" = "$want" ]; then echo "ok   gate: $name"
    else echo "FAIL gate: $name: said '$got', where '$want'"; failed=1; fi
}
# A run's last line is its count; a run that ends without one ended early, whatever its exit status.
counted() {
    local log="$1" leg="$2"
    if ! grep -q '^jolt tests: [0-9]* cases, 0 failed$' "$log"; then
        echo "FAIL the tests ($leg): $(tail -1 "$log")"
        failed=1
    fi
}
# Each misuse the program lists, run on its own: it must end its run failing, printing `kama: panic: ` and its message,
# which only the panic prints. The listing's last line says how many there are, so a list cut short fails. The rest of
# the arguments are the command that runs the program, from tests/.
misused() {
    local leg="$1"; shift
    local list want n=0
    if ! list=$( (cd tests && "$@" misuses) 2>&1 ); then
        echo "FAIL the misuses ($leg): the listing failed: $(tail -1 <<<"$list")"
        failed=1
        return
    fi
    want=$(sed -n 's/^jolt misuses: \([0-9]*\)$/\1/p' <<<"$list")
    while IFS=$'\t' read -r name message; do
        [ -n "$message" ] || continue
        local out code=0
        out=$( (cd tests && "$@" misuse "$name") 2>&1 ) || code=$?
        if [ "$code" = 0 ] || ! grep -qF "kama: panic: $message" <<<"$out"; then
            echo "FAIL misuse $name ($leg): exit $code, $(tail -1 <<<"$out")"
            failed=1
        fi
        n=$((n + 1))
    done <<<"$list"
    if [ -z "$want" ] || [ "$n" != "$want" ]; then
        echo "FAIL the misuses ($leg): ran $n of ${want:-a count the listing never stated}"
        failed=1
    fi
    echo "jolt misuses: $n run, each to be ended by its panic ($leg)"
}

# Builds into a fresh path, so a failed build leaves nothing to run.
build() {
    local out="$1"; shift
    rm -f "$out"
    if ! "$KAMA" build tests/kama.json "$@" -o "$out" > "$out.build.log" 2>&1 || [ ! -f "$out" ]; then
        grep -v 'duplicate section' "$out.build.log" | tail -20
        return 1
    fi
}

step "kama"
echo "$KAMA: $("$KAMA" --version)"

step "the gate's own verdicts, crafted"
mkdir -p tests/out
gateCase "a command that passes says nothing" "failed=0" "$(failed=0; must "a pass" true; echo "failed=$failed")"
gateCase "a command that fails is named with its exit status, and the gate goes on" \
    "FAIL a refusal: exit 3"$'\n'"failed=1" "$(failed=0; must "a refusal" sh -c 'exit 3'; echo "failed=$failed")"
gateCase "a quiet command's output is dropped, and its failure still named" \
    "FAIL a quiet refusal: exit 4"$'\n'"failed=1" \
    "$(failed=0; must "a quiet refusal" quiet sh -c 'echo said; exit 4'; echo "failed=$failed")"

step "the roadmap"
must "tools/check-roadmap.sh" sh tools/check-roadmap.sh

step "kama check"
for manifest in kama.json tests/kama.json; do
    must "kama pkg install $manifest" quiet "$KAMA" pkg install "$manifest"
    must "kama check $manifest" "$KAMA" check "$manifest"
done

for mode in debug release; do
    step "native, $mode"
    flag=; [ "$mode" = release ] && flag=--release
    mkdir -p "tests/out/native-$mode"
    log="tests/out/native-$mode.log"
    if build "tests/out/native-$mode/jolttests$EXE" $flag; then
        (cd tests && "./out/native-$mode/jolttests$EXE") > "$log" 2>&1 || true
        grep -E '^(FAIL|jolt tests:)' "$log" || true
        counted "$log" "native $mode"
        misused "native $mode" "./out/native-$mode/jolttests$EXE"
    else
        echo "FAIL the tests (native $mode): the build failed"
        failed=1
    fi
done

# The wasm leg runs a debug build and a release build, as the native legs do (kyoten's rendering.md § Decided,
# 2026-11-17): a wasm release runs Closure over its JS since kama 0.9.966, and a program ships that build.
for mode in debug release; do
    step "wasm, $mode, under node"
    if command -v emcc >/dev/null 2>&1 && command -v node >/dev/null 2>&1; then
        flag=; [ "$mode" = release ] && flag=--release
        mkdir -p "tests/out/wasm-$mode"
        log="tests/out/wasm-$mode.log"
        if build "tests/out/wasm-$mode/jolttests.js" $flag --target WASM; then
            (cd tests && node "out/wasm-$mode/jolttests.js") > "$log" 2>&1 || true
            grep -E '^(FAIL|jolt tests:)' "$log" || true
            counted "$log" "wasm $mode"
            misused "wasm $mode" node "out/wasm-$mode/jolttests.js"
            # A release build's JS that still names emscripten's `UTF8ToString` was never run through Closure, so the
            # leg would test nothing of what a program ships.
            if [ "$mode" = release ] && grep -q 'UTF8ToString' "tests/out/wasm-$mode/jolttests.js"; then
                echo "FAIL the wasm leg, release: its JS still names UTF8ToString, so Closure never ran over it"
                failed=1
            fi
        else
            echo "FAIL the tests (wasm $mode): the build failed"
            failed=1
        fi
    else
        echo "skip the wasm leg, $mode: no emcc or node on PATH"
    fi
done

echo
if [ "$failed" = 0 ]; then echo "test: all passed"; else echo "test: FAILED"; exit 1; fi
