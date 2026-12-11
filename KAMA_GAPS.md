# Gaps found in kama, from building @kama/jolt

What this package hits in kama. Each entry is reduced to the smallest program that shows it and **run** on the version
it names. Never edit `../kama` from here: this file is how kama hears about it, relayed by the owner.

**Current compiler:** kama 0.9.1068+g41baf742 (kyoten's pin; seeded on it, 2026-12-05).

Ids are `KJOLT-<n>` and are permanent. **Next id: KJOLT-3**

## Open

### KJOLT-2: kama's docs never name `@kama/jolt`, nor record it as first-party

**Found** 2026-12-10, while preparing the first publish (JOLT-10). **Checked** against kama's `docs/` and `README.md`
at the tag `v0.9.1118`, with `git grep -o -E "@kama/[a-z_]+"`. This is a gap in kama's docs, not its compiler, so no
program reduces it.

The owner ruled on 2026-12-10 that `@kama/jolt` is first-party, as every `@kama/*` package is ("all of these are first
party btw the kama packages"). kama's docs name sixteen `@kama/` packages. They record six as first-party, each with
its ruling: `@kama/gpu` (KR-25), `@kama/window` (KR-26), `@kama/graphics` (KR-309, ruled 2026-11-04), `@kama/http`
(KR-173), `@kama/tls` and `@kama/xr`. They never name `@kama/jolt`. This package's JOLT-10 waited on that ruling, which
had no place in kama's docs to be read from.

**Proposed,** kama's to decide:
- record this ruling as the others are recorded, in `docs/ROADMAP.md`, beside KR-309's; or
- state once, in kama's docs, that every `@kama/*` package is first-party: the registry already admits `@kama/*`
  alone, as the curated official scope. A new package then needs no ruling of its own.

**Workaround here:** none is needed. The owner's ruling is relayed in [AGENTS.jolt.md](AGENTS.jolt.md#decided) (1),
and JOLT-10 publishes on it.

### KJOLT-1: a `csources` entry's folder is on the include path of every file in the program

**Found** 2026-12-05, building Jolt from its sources. **Reproduced** on kama 0.9.1068+g41baf742, Windows, UCRT64.
**Reproduced again** on 2026-12-06 on macOS arm64 (APFS, which ignores case), on 0.9.1068 and on 0.9.1073+g07679969,
the same program failing the same way.

kama puts each `csources` entry's own folder on the include path (`-I`) of every C, C++ and Objective-C file it
compiles: the program's own generated C, every other entry, and every other package's. It does so on purpose, so that
a header beside a `.c` is found from the `.c` and from the kama file that `extern "shim.h";`s it
(`src/kama.driver.cpp`, the comment above `incList`). But a library whose source folders hold a header named as the C
library's then shadows the C library for the whole program, angle brackets included, and the package has no way to
keep its folders to itself.

Jolt is such a library: `Jolt/Math/Math.h`, `Jolt/Core/Memory.h`, `Jolt/Core/Mutex.h` and `Jolt/Core/Semaphore.h`
sit beside its sources. On a file system that ignores case (Windows' and macOS' defaults), `<math.h>` finds
`Math.h`, and a program that names Jolt's `Math/Vec3.cpp` as an entry fails to compile its own C. With the folder of
a one-line wrapper on the path instead, that wrapper's folder (`csrc/jolt/`) captured `<Jolt/...>` itself, on the same
file systems, and the wrapper included itself until clang stopped ("#include nested too deeply").

**The smallest program:**

```
kama.json   { "name": "kg1", "version": "0.1.0", "kind": "executable", "entry": "src/main.kama",
              "modules": { ".": { "visibility": "internal" } },
              "cincludes": ["include"], "csources": ["c/helper.c"] }
c/helper.c  int helper_answer(void) { return 42; }
c/math.h    #error "c/math.h, a header beside a csources entry, was included in place of the C library's <math.h>"
include/helper.h
            int helper_answer(void);
src/main.kama
            import { core::println };
            extern "helper.h";
            extern "<math.h>";
            extern fn int32 helper_answer();
            extern fn float64 sqrt(float64 x);
            unsafe fn int32 answer() { return helper_answer(); }
            unsafe fn float64 root() { return sqrt(x: 2.0); }
            fn uint8 main() {
                int32 a = answer();
                float64 r = root();
                println(s: "answer ${a}, root ${r}");
                return 0;
            }
```

`kama build kama.json` fails in the program's own C:

```
In file included from out/main.c:3:
c/math.h:1:2: error: "c/math.h, a header beside a csources entry, was included in place of the C library's <math.h>"
```

With `c/math.h` moved away, it builds and prints `answer 42, root 1.4142135623730951`. A second entry in another
folder whose file includes `<math.h>` fails the same way (`d/other.c`, `In file included from d/other.c:1`).

**Proposed,** kama's to decide:
- put an entry's folder on the path with `-iquote` rather than `-I`: a quoted `#include "shim.h"` still finds a
  header beside its source, as kama's own `extern "shim.h";` emits it, while `<math.h>` never reaches it; or
- let an entry say its folder is not an include folder, as an object entry already carries a gate
  (`{ "path": …, "includeDir": false }`).

**Workaround here:** no Jolt source is an entry. Each is compiled through a one-line wrapper in `csrc/units/`
(`#include <Jolt/Physics/Body/Body.cpp>`), a folder holding no header, and Jolt's own includes resolve under
`cincludes`' `third_party/JoltPhysics`. The seam sits in `csrc/seam/`, apart from the wrappers. `tools/vendor-jolt.sh`
writes the wrappers.

## Seen, not yet reduced

- **A link warning on Windows,** `duplicate section ... has different size` naming libstdc++'s `thread.o`, on every
  native link of the tests under UCRT64. It warns only: the program runs and passes. It is not filed until it is
  reduced to a program without Jolt and shown to be kama's rather than the toolchain's.
