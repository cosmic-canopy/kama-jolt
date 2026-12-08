# @kama/jolt

[Jolt Physics](https://github.com/jrouwe/JoltPhysics) for every [kama](https://kama-lang.org) target, natively and on
the web: rigid bodies, shapes, Jolt's character controller and queries, deterministic across platforms.
Jolt and its C API, [joltc](https://github.com/amerkoleci/joltc), are vendored and compiled by kama from source, with
no CMake.

**Status: a physics system, box, sphere and capsule shapes, bodies, characters, rays and swept shapes, and stepping
are built,** a fixed
scene's result bit for bit the same natively and on wasm, debug and release. [SPEC.md](SPEC.md) is what is built, [ROADMAP.md](ROADMAP.md) what
comes next.

**Name `jolt` in your program's `debug.optimize`.** A debug build compiles every package at `-O0`, and only your
program's manifest can raise one (kama's `docs/targets.md`). Jolt at `-O0` steps about three times slower: a thousand
boxes dropped onto a floor and stepped 600 times took 0.52 s against 0.17 s optimized (Windows, x86-64, every core).
Debugging info and kama's checks stay.

```json
{ "debug": { "optimize": ["jolt"] } }
```

A program that reaches Jolt through another package, and so never imports `jolt` itself, names the package in
full, `"@kama/jolt"`: kama refuses `jolt` there as no module the program imports (0.9.1085).

**An x86-64 build needs AVX2**, as Jolt's own CMake builds by default.

Licensed under either of [MIT](LICENSE-MIT) or [Apache-2.0](LICENSE-APACHE), at your option. Jolt and joltc are MIT,
and their notices travel with every program built on this package ([THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md)).
