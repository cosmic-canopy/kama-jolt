# @kama/jolt — what is true in THIS repo

The two generated files carry the general rules: `AGENTS.md` is the language, and `AGENTS.package.md` is the half a
publishable library needs. `kama agents install` writes both, and a re-install rewrites them, so they are **not**
hand-edited. This file is the project-specific third, and it is the one to edit.

## What this is

**Jolt Physics for every kama target**, natively and on the web: rigid bodies, shapes, Jolt's character controller
and its queries, deterministic across platforms. It binds Jolt through joltc, Jolt's C API, both vendored
and built by kama from source. It names no engine: a game, a simulation or a tool uses it alike, and kyoten's physics
module is its first user.

The owner decided on 2026-12-05 that it is a package of its own (kyoten's `../kyoten/docs/design/physics.md`
§ Decided, the sixty-third session's questions 5 to 9). kyoten is not married to it: games touch kyoten's physics
module, never this package, so kyoten's own solver can replace it later behind the same interface.

## Where things stand

**Seeded on 2026-12-05 on kama 0.9.1068+g41baf742, kyoten's pin.** Built: Jolt v5.6.0 and joltc `886e088` vendored and
built by kama; a physics system with its layers and its job system; box, sphere and capsule shapes; static, kinematic
and dynamic bodies added, read and removed; Jolt's `CharacterVirtual` and queries, the same day; a step and its report;
and the determinism hash, its scene walked by two characters and cast through by rays and swept shapes, equal natively
(debug and release) and on wasm under node (debug and release) ([SPEC.md](SPEC.md)). 163 cases natively and 162 on
wasm, and each of the package's 15 panics run on its own on every leg. Mutations: the seeding's 63 of 66 caught, the
other three shown equivalent; the character controller's, 107 of 112 caught, once the tests were sharpened and the
misuse leg added for the 18 that first survived, and the 16 kama refused (a value's field left unset) rewritten as
changed values; the other five shown equivalent or out of a test's reach (below); the queries', 57 of 60
caught, the rest shown equivalent (below). Next: the level's shapes, and what kyoten's player needs
([ROADMAP.md](ROADMAP.md)).

**A teleported character's contacts are refreshed since 2026-12-07** (found by kyoten's physics adapter, which places a
character when a game moves its transform): `refreshCharacterContacts`, joltc's `JPH_CharacterVirtual_RefreshContacts`,
test-first. Its three cases: set in the air above the floor it stood on, it falls from there, and with no refresh it
sticks back down; set onto the floor, it stands at once. The first and third were red without it, and the second was
sharpened to hold where it was set; two mutations caught, the refresh's layer and the position setter. The gate green in 80 s on kyoten's pin 0.9.1073: 166 cases natively and 165 on wasm, each debug and release, the 15 misuses each ended by its panic, and the scene's hash unchanged.

**Held on macOS arm64 since 2026-12-06** (JOLT-8, on the Mac Mini, Apple M4, emsdk 7.0.0), NEON's leg of the decided
configuration: the gate green, 163 cases natively and 162 on wasm, each debug and release, and the 15 misuses each
ended by its panic, on kyoten's pin 0.9.1073; the seeding's scene was green there on 0.9.1068 too (73 and 72).
- **The scene hashes to `SCENE_HASH`,** 7629672648007984468, the one recorded on Windows, on every leg and at 1, 4 and
  the default worker threads, with its two characters and its casts: Jolt's cross-platform determinism holds between
  x86-64's AVX2 and arm64's NEON.
- **Jolt's ceiling on contact constraints is x86-64's,** 8,947,848: its largest contact constraint is 480 bytes on
  arm64 too, so the tests' `!ARCH_WASM32` branch holds it.
- **Both cases are live on this leg:** each, mutated by one, went red there, and was restored from git.

**0.1.0 is published (2026-12-10)**, with the floor at 0.9.1113 and kama 0.9.1118 as the first release at it (JOLT-10,
retired). It was published from the Mac with 0.9.1118's release binary. The gate was green on it there: 166 cases
natively and 165 on wasm, each debug and release, and the 15 misuses each ended by its panic. CI was green on Linux,
Windows and macOS on the 0.9.1113 pin. A published version is permanent: a fix is a new version, never a changed one.
The registry's description is kama.json's, and the README is the one the registry shows.

**JOLT-13's first part, a moving body's controls, is built (2026-12-14, the Windows box, on kyoten's pin 0.9.1152),**
in 0.1.1: a kinematic move, a teleport, velocities set, forces, torques and impulses at the centre
or at a point, a shape's density, a mass given, the motion type read back, and a character's ground velocity read
anew ([SPEC.md](SPEC.md) § Bodies and § Characters). 44 new cases, red first through kama check's refusal of each
missing call, in a weightless system with every value worked by hand; three new misuses; and the determinism scene's
moving bodies, a kinematic paddle, a dense cube, a ball of a given mass, pushes, velocities set and a teleport, its
`SCENE_HASH` re-recorded as 15389305762232988655 on Windows and held at 1, 4 and the default worker threads. CI then
found it held on wasm everywhere but not natively on Linux and macOS: the scene's own maths, the paddle's turn from
`F32Quat.fromAxisAngle`, took its sine and cosine from each platform's libm, and a macOS release build fused a
multiply and an add. The tests program now declares kama's `reproducible-float` (§ Settled), the hash unchanged on
Windows' four legs. The gate green on Windows: 210 cases natively and 209 on wasm, each debug and release, and the 18 misuses each ended by
its panic. Mutations: 37 of 37 caught, on a worktree of the commit, the three panics' removals each by the misuse leg;
one, the contacts refreshed in place of the ground's velocity read, first survived and sharpened its case, the platform
taken from under the walker still its ground. Left in the row: object layers by group and mask, opened
with its question to the owner.

**JOLT-13 is built (2026-12-16, the Windows box, on kyoten's pin 0.9.1165): object layers by group and mask** (§ Decided,
7 and 8; [SPEC.md](SPEC.md) § Layers), with no fixed count of groups, each layer naming its tree, a body or a character
moved to another layer, and queries by groups. Every system's layers now live in the seam's own table, which Jolt
reads in place of joltc's, `Layers`' table layer i the system's layer i in group i; the determinism scene's
`SCENE_HASH` held unchanged on it. 36 new cases, red first through kama check's refusal of each missing call, every
value worked by hand: the same sets and tree the same layer, sets of other room the same; the pair rule both ways, each
direction alone falling through; groups 100 and 200 as 0 and 1; the table one form of it; 130 layers added after steps,
past the matrix's first rows, the earlier pairs kept; a body moved to a layer that does not meet the floor falling
through it, one moved to another tree resting on it; a character moved off its floor's layer falling; and rays by
groups. Four new misuses, and `layers-none` gone with the panic it held. With them a fix, its own commit: broad-phase
trees are 1 to 254, Jolt's own bound, where 256 ended a program before its first step returned. Measured natively at
`--release` on one thread, on question 29's scene (20,000 static boxes, 3,000 crates, 180 steps, 20,000 rays), each
run twice, alternated: the seam's table steps and casts as joltc's did, within a run's noise, one tree 352 and 363 ms
against 364 and 328 ms, Jolt's two 324 and 341 ms against 325 and 328 ms, and 20,000 rays 12.4 to 12.8 ms on both. The
gate green natively in debug on Windows: 246 cases, the 22 misuses each ended by its panic; CI runs the rest. Its 45
mutations, on a worktree of `e6cccb1` after the push, the seam's C++ among them, are each caught but one shown
equivalent (below). Two first survived and sharpened the cases, 248 since: the pair matrix's rows a fixed 8 bits wide,
which no case read over more than a few layers, now caught by forty layers' every pair read back both ways; and an
earlier layer never learning a later one's tree, now caught by a ball whose layer was asked for before its floor's,
in another tree.

**JOLT-3's compound is built (2026-12-18, the Windows box, on kyoten's pin 0.9.1165), for kyoten's KYR-82 part 5,
several shapes on one body** ([SPEC.md](SPEC.md) § Shapes and § Bodies): Jolt's static and mutable compounds made from
their settings, a shape moved and turned, the empty shape, a body given another shape (`setShape`), and a body that
moves refused a shape with no mass. 31 new cases, written before the code and green on their first run, so each is
proved by mutation, every value worked by hand; one, the empty shape's centre of mass, first expected a quarter turn
and found Jolt puts a body of the empty shape to sleep at 0.5 s even spinning (§ Settled). The determinism scene gains
a static compound step, a compound L dropped onto it and a cube reshaped into a leaning tower at step 100, its
`SCENE_HASH` re-recorded as 4258141562291352035 on Windows, held at 1, 4 and the default worker threads. On Windows 279
cases natively in debug and 278 on wasm in debug, none failed; CI runs the rest. Its 23 mutations, on a worktree beside
the checkout, are each caught: a mutable compound's refusal dropped crashed the run, a part of the mutable tower left
unturned moved the hash, and every other mutation failed the case written for it. Left in the row: the cylinder, the
convex hull, the triangle mesh, the height field, a scaled shape, a box's convex radius below 0.05 m, and a mutable
compound changed in place.

**JOLT-3's convex hull and triangle mesh are built (2026-12-19, the Windows box, on kyoten's pin 0.9.1165), for kyoten's
KYR-10, a collider made from a glTF model's mesh** ([SPEC.md](SPEC.md) § Shapes): `Shape.convexHull(points)`, Jolt's
`ConvexHullShape`, and `Shape.mesh(vertices, indices)`, its `MeshShape`. A point or vertex not finite, indices not three
to a triangle and an index past the vertices are refused before Jolt sees them, since Jolt's mesh settings read each
triangle's vertices as they are made, before any check of an index. 24 new cases, every value worked by hand: those that
make a hull or a mesh were red first against constructors that refused everything, and the eleven refusals, which those
constructors passed, by mutation after the push. One, a sphere resting on a mesh, first expected its centre 0.5 m up
within 0.02 m, and found Jolt leaves a resting contact sunk by its penetration slop (§ Settled). The determinism scene
gains a static ramp of two triangles, a rock, the convex hull of nine points, dropped turned onto it, and a ray down
through the ramp, its `SCENE_HASH` re-recorded as 904791984008120992 on Windows, held at 1, 4 and the default worker
threads. On Windows 303 cases natively and 302 on wasm, each debug and release, none failed, and the 22 misuses each
ended by its panic on every leg. Its 19 mutations, run after the push on a worktree of `8722f78`, were each caught, four
after five cases sharpened them: a coordinate's z not checked finite, which no case had held, now held by a hull's point
whose z is not a number and a mesh's vertex whose z is infinite; and the index check dropped, or dropped for a
triangle's first or second index, which the one index just past the vertices, third in its triangle, did not catch.
Unchecked, that index reads whatever follows the last vertex, and Jolt then made a mesh of it in one run and refused it
in another, so an index far past the vertices, in each place of a triangle, now holds the check: read, it crashes. 308
cases natively in debug, none failed. Left in the row: the cylinder, the height field, a scaled shape, a box's convex
radius below 0.05 m, and a mutable compound changed in place; and, now that the package makes a mesh, cases for a
character's back-face mode, enhanced internal edge removal and hit reduction, whose mutations were shown equivalent
while it made none (§ Settled).

**What a shape is, read (2026-12-19, kyoten's eighty-ninth session):** `Shape.subType()` and
`PhysicsSystem.shapeSubType(body)`, Jolt's `GetSubType` of a shape and of a body's shape now, as a `ShapeSubType`
naming each kind of shape the package makes (§ Settled). kyoten's owner chose them so that its adapter's cases can
hold what no case could see: a body of several shapes made Jolt's static compound at its next step, which only
queries' speed showed. A case reads each kind the package makes, a static compound of one part as the part or the part
moved, and a body's shape as made, set and removed. 313 cases natively in debug, none failed. Its 12 mutations, run
on a worktree of `ee67bdb` before its push, were each caught: each kind's number changed, by the panic it then reaches;
the two compounds' numbers swapped; the null check of a body the system does not hold dropped, a crash; and a body's
shape never read.

**0.1.1 is published (2026-12-22)** (JOLT-16, retired), at the owner's word of 2026-12-16 (kyoten's eighty-fifth
session): the moving bodies and the object layers, JOLT-3's compound, its convex hull and triangle mesh, and what a
shape is, read, from `main` at tag `v0.1.1` (`4fb9e8f`). It waited for a kama release at its floor, 0.9.1165, since the
registry's index does not carry a package's floor yet, so a `^0.1.0` resolved on an older released compiler would have
picked 0.1.1 and been refused at install (kama's `docs/packages.md`, *What compiler a package needs*); 0.9.1230, out on
2026-12-20, is the first. It was published from the Mac by the registry's `ops` (kama-registry `8665871`). The gate was
green there on 0.9.1165 and on 0.9.1232: 313 cases natively and 312 on wasm, debug and release, the 22 panics on every
leg. The dry run gave 608 files, 1,022,045 bytes, and the registry's tarball is the same: its sha256 is the index's
integrity, and each of its 608 files is tag `v0.1.1`'s byte for byte, the 13 the tag holds beside them the
repository's own (CI, the gate's tools, the agent's files, `.kama-version` and `kama.lock`).

**JOLT-3's scaled shape is built (2026-12-26, the Windows box, on kyoten's pin 0.9.1232), for kyoten's KYR-10 part 3,**
in 0.1.2, published 2026-12-27 (JOLT-17, retired): `Shape.scaled(scale, shape)`, Jolt's `ScaledShape`, so a hull or a mesh is made
once for every body of it, each at its own size, and mirrored where a scale is below 0. A scale is refused by Jolt's
own `IsValidScale`, which joltc offers, after a check that it is finite, since a NaN passes Jolt's. 14 cases, 11 red on
a stub that dropped the scale, then green; the other three hold what stood already, one of them never run before: a
kinematic body refused a mesh to weigh, taking it with its mass left alone, and lifting a ball by it. 327 cases
natively in debug, none failed. Left in the row: the cylinder, the height field, a box's convex radius below 0.05 m, a
mutable compound changed in place, and the cases for a character's settings against a mesh.

**A body slides over the edges inside another (2026-12-28, the Windows box, on kyoten's pin 0.9.1232), for kyoten's
KYR-10 part 4,** in 0.1.3, published 2026-12-28 (JOLT-19, retired): `BodyCreationSettings.enhancedInternalEdgeRemoval`, Jolt's
`mEnhancedInternalEdgeRemoval`, off as Jolt leaves it. A crate sent at 6 m/s over 160 slabs side by side in one mesh, its
vertices joined, goes 4.72 m where it goes 8.29 m on one box, and 8.29 m with the setting on the floor or on the crate.
5 cases, 3 red on a setting not handed to Jolt; the other two hold what stood, that it is off by default and that a
character's own setting, which no case held until now (JOLT-3's note), walks it at 3 m/s where the seams slow it to 2.96.
The gate green: 332 cases natively and 331 on wasm, debug and release, the 22 panics on every leg, `SCENE_HASH`
unmoved. Left in JOLT-3's row, beside the shapes: cases for a character's back-face mode and hit reduction.

**How many bits number a shape's parts, read (JOLT-20, 2026-12-29, the Windows box, on kyoten's pin 0.9.1232), for
kyoten's KYR-10 part 4,** in 0.1.4, published 2026-12-30 (JOLT-21, retired): `Shape.subShapeIdBits()`, Jolt's
`GetSubShapeIDBitsRecursive`. kyoten gathers a static body's shapes and makes them one compound once, and refuses one
that would pass Jolt's 32 bits as it is given, where its entity can be named. 2 cases.

**How round a box's and a hull's edges are (JOLT-22, the same day), for the same,** in 0.1.4 too: `Shape.boxWith` and
`Shape.convexHullWith`, a convex radius each. **Measured in C++ on Jolt 5.6.0 first** (kyoten's `.scratch/edge-probe`): over 1 m
slabs of one body with edge removal on, 18 slides each, rounded boxes and hulls are clean in 18 on a grid and 15 with every
other row half a slab along, and slow a character to 2.97 m/s of 3; sharp ones are clean in 18 and 18, at 3.00. Jolt's
collector voids the edges of a face only where a contact's normal is within a degree of it, and over the groove neither
is. On a body a slab sharp edges are worse, 37% as far at worst against 57%, so `box` keeps Jolt's radius. 4 cases, 338 in
all natively in debug, none failed. JOLT-3 keeps the cylinder, the height field, and a mutable compound changed in place.

**Which part of a body a query met (JOLT-23, 2026-12-31, the Windows box, on kyoten's pin 0.9.1232), for kyoten's ray
query** (its physics.md § Decided, 2026-12-31, questions 65 and 66), in 0.1.5, published 2027-01-02 (JOLT-24, retired): `RayHit.part`
and `ShapeHit.part`, from the sub shape id Jolt's hit carries, which the seam read for the normal and dropped. A place in
the compound and not Jolt's id, since a program knows its shapes by the order it added them; Jolt keeps that order in a
static compound too, sorting only its tree. 6 cases, five red on a seam that named none, 344 in all natively in debug, none
failed.

**The gate is `tools/test.sh`.** On Windows, run it from msys2 UCRT64 (`bash -lic`, so the wasm legs find emcc and
node) with `KAMA` naming kyoten's pin, set inside that shell: one set in Git Bash never reaches it, and the script then
falls back to `../kama`'s own build. On macOS, any shell with emsdk's environment (kyoten's AGENTS.kyoten.md § Build,
On macOS). Its first step names the compiler it runs. The vendored tree is committed, so the gate needs
no network; `tools/vendor-jolt.sh` is run only to move a pin.

**CI runs the gate** (`.github/workflows/ci.yml`) on GitHub's hosted runners, Linux, Windows and macOS, on `main`'s
newest commit, a newer push cancelling the run before it, and a change to docs alone, but the roadmap, running nothing.
It builds the kama `.kama-version` pins, and no other, cached by its commit. Every failure the gate meets is a FAIL
line, kama's errors and a failed build's included (`must`, kyoten's), and each is an annotation carrying the output
after it (`.github/annotate.awk`, kyoten's). A bump is a commit of its own, made with the gate green
on the new compiler, that moves the pin and raises every manifest's `"kama"` minimum to it (kyoten's web-and-native.md
§ Decided, 2026-12-08).
- **Each leg also runs the package's panics,** one to a run, since a panic ends a program: the tests program, given
  `misuses`, lists each misuse and the message its panic prints, and given `misuse <name>`, makes that one call
  (`tests/src/misuse.kama`). The gate holds every run listed to a failing exit and its message. One panic no run
  reaches: a system's character ids spent, after 4,294,967,294 characters.

## Decided

1. **Decided on 2026-12-05: `@kama/jolt`, a general binding in a repository of its own** (the owner: "I think kama
   jolt is probably fine for the package that is a jolt wrapper for kama assuming jolt is open source and commercil
   friendly"; both are MIT, `third_party/*/LICENSE`).
   - **Home:** `kama-jolt`, seeded locally; the owner created `cosmic-canopy/kama-jolt` and added the remote the same
     day, and `main` was pushed.
   - **First-party,** the owner ruled on 2026-12-10, as every `@kama/*` package is ("all of these are first party
     btw the kama packages"). kama's docs do not record it yet (`KAMA_GAPS.md`, KJOLT-2).
   - **What it binds:** bodies, shapes, the character controller and queries, under Jolt's own names
     (`PhysicsSystem`, `BodyCreationSettings`, `MotionType`, object and broad-phase layers), so Jolt's documentation
     reads across, with ownership in kama's types: one `PhysicsSystem` owns every Jolt object and hands out `BodyId`s.
   - **Provenance:** the binding starts from the-mallow-man's `physics/` package (`70fe7ef`), the owner's own code, so
     it carries no credit line.
2. **Decided on 2026-12-05: joltc, vendored** at `886e088` with Jolt `v5.6.0`, the two pins moving together, since
   joltc's `src/joltc.cpp` is written against one Jolt release.
   - **What joltc lacks** goes in the C++ seam beside it (`csrc/seam/`), each piece reported upstream. So far, one: the
     job system's concurrency (`jolt_seam_concurrency`).
3. **Decided on 2026-12-05: kama builds Jolt from its vendored source,** natively and for the web, with no CMake in the
   build.
   - **`tools/vendor-jolt.sh`** fetches both projects by commit, configures Jolt through joltc's own CMake in the
     package's configuration (5), builds it once with ninja, and copies what that build compiles and includes, byte
     for byte: Jolt's 130 sources and the 305 files they include, joltc's 3 sources and its header. It writes
     `third_party/VENDORED.md`, the wrappers in `csrc/units/`, and kama.json's `csources`.
   - **Debug speed is the program's:** a debug build compiles Jolt at `-O0`, and only the root manifest's
     `debug.optimize` raises it (kama's `docs/targets.md`; kama ruled a package's own level a non-goal on 2026-11-15,
     as Cargo did). So a program names `jolt` in its own `debug.optimize`, and the README says so. kyoten's
     `kyoten new` template and its examples write it. Measured when built: a thousand boxes dropped onto a floor and
     stepped 600 times take 0.52 s at `-O0` against 0.17 s optimized, about three times (Windows, x86-64, every core).
4. **Decided on 2026-12-05: threads.** Natively, Jolt's `JobSystemThreadPool`, `PhysicsSettings.threads` worker
   threads (0 for Jolt's own count, one per core less one), each step's jobs also run on the calling thread. On the
   web, no thread: built without pthreads, the pool runs every job on the calling thread whatever is asked, until a
   threaded web build. A program's own job system, through joltc's job-system callbacks, replaces the pool later; the
   pool is the stopgap, named as one.
5. **Decided on 2026-12-05: determinism held by a committed hash** (the owner: "sounds reasonable so far").
   - **The test:** a fixed scene, a floor, a pyramid of ten boxes, three spheres and a turned box, stepped 240 times at
     60 Hz. The hash (FNV-1a, 64-bit) covers each body's position, rotation and linear and angular velocity, field by
     field, by each float's bits, in the order the bodies were made. It is held equal on every leg, and at 1, 4 and the
     default worker threads.
   - **A change re-records it** with a written reason, as a size ratchet is.
   - **Jolt holds itself the same way:** its `.github/workflows/determinism_check.yml` commits one hash per scene and
     checks it on every platform it builds, emscripten in node included.
   - **The configuration**, which `csrc/seam/jolt_seam.cpp` holds at compile time, failing a build that lost a piece:
     - `JPH_CROSS_PLATFORM_DETERMINISTIC`, and `-ffp-contract=off`, as Jolt's CMake sets it then;
     - single precision;
     - 32-bit object layers, which joltc binds;
     - no asserts, profiler, debug renderer or floating-point exceptions;
     - each platform's own vector unit, as Jolt's CMake builds it: AVX2, BMI, POPCNT, LZCNT and F16C on x86-64; NEON
       on arm64; SIMD128 on wasm, through Jolt's SSE 4.2 path.
   - **"So far":** the configuration reopens if a build measures otherwise.
6. **Decided on 2026-12-05: a character may carry an inner rigid body, as Jolt offers it** (the owner, (A), kyoten's
   sixty-fourth session's question 1, asked in full in the chat).
   - **What it is:** Jolt's `CharacterVirtualSettings::mInnerBodyShape`, a kinematic body the character moves with
     itself on each update. A `CharacterVirtual` is not in the broad phase, so without one nothing sees it: a ray
     passes through it, a falling body passes through it, and no contact callback names it. The character's own
     sweeps skip its inner body (`IgnoreSingleBodyFilterChained` in `CharacterVirtual.cpp`).
   - **The binding:** a character's settings may carry one, its shape and its object layer, and carry none unless the
     program asks, Jolt's own default and the only one that works, since the binding cannot guess a layer. It counts
     against the system's bodies.
   - **The hash's scene gives its character one,** as Jolt's `PerformanceTest/CharacterVirtualScene.h` does, so every
     leg holds that path.
   - **Rejected:** (B) one always, which still needs a layer and leaves no character a ray can pass through; (C) none
     ever, the-mallow-man's choice, which no ray, prop or trigger could see.
   - **Whether a program's player carries one is the program's:** kyoten's physics module decides for its player at
     its step 12.

7. **Decided on 2026-12-14: object layers by group and mask, with no fixed count** (kyoten's owner, its
   `docs/design/physics.md` § Decided, 2026-12-14, question 27, (B): "I will take your rec", after asking for "as
   many as reasonably possible").
   - **What it is:** a body is in a set of groups and meets a set of groups, and two bodies meet when each one's groups
     share one with the other's mask, Jolt's `ObjectLayerPairFilterMask` rule, Avian's, Rapier's default and Box2D
     v3's.
   - **How:** the system gives each distinct pair of sets a program uses one of Jolt's object layers, and keeps one
     bit for each pair of them, read by a pair filter of the seam's own. So a pair test is one bit read at any count,
     as Jolt's `ObjectLayerPairFilterTable` reads one.
   - **Sets change at run time:** a pair of sets is added between steps, under the system's one-thread rule.
   - **The table `Layers` holds today is the same mechanism,** a layer whose row names the layers it meets.
   - **Why not Jolt's mask filter:** it splits a 32-bit object layer in half (`cNumBits = JPH_OBJECT_LAYER_BITS / 2`),
     so it holds 16 groups, half of Godot's, Avian's, Rapier's or Bullet's 32, where Box2D v3 holds 64.
   - **Cost:** the table grows with the square of the pairs of sets in use, about 1.25 KB at 100 and 125 KB at 1,000.
     A set is one word per 64 groups.
   - **A set is kama's `std::collections::BitSet`,** which answers neither whether two sets share a bit nor equality
     and hashing (kyoten's KAMA_GAPS.md, KY-86). The binding works around both when a pair of sets is first used, a
     copy per shared-bit test and `isSubsetOf` both ways for equality: a stopgap, named, until kama gives both.

8. **Decided on 2026-12-15: each object layer names its broad-phase tree** (kyoten's owner, its
   `docs/design/physics.md` § Decided, 2026-12-15, question 29, (A): "kama jolt should basically be a wrapper around
   jolt and give the more customized control for those things that want to use it ( like an engine such as kyoten )
   and kyoten would choose the optimal choice from the data given").
   - **What it is:** a system is made with how many broad-phase trees it has, since Jolt makes them once, and each
     distinct pair of sets and tree a program asks for is one of Jolt's object layers, so two that collide alike may
     sort into different trees. The binding gives a tree no meaning; the program does.
   - **Why:** Jolt sorts a body into a tree by its object layer alone (`GetBroadPhaseLayer`), so a wall that never
     moves and a door that does, with the same sets, would otherwise share one. Jolt asks the program, advising "at
     least 2" and "only a few" (`Docs/Architecture.md`); Godot's Jolt module answers from a body's mode, with five.
   - **The table form is the same mechanism:** `Layers.assign` names a table layer's tree, as it does today.
   - **What a tree costs,** measured on this package at `5047227` (kyoten's physics.md has the table): each tree a ray
     must walk, about 80 ns; one a query or a body's layer never meets, only Jolt's check before it skips it.
   - **Rejected:** trees by group, Jolt's `BroadPhaseLayerInterfaceMask`, which ties a tree to collision groups; and
     the binding choosing by motion, which holds every program to two trees.

## Settled while building, under the decisions above

Each is the conventional path or the only one that builds, reported to the owner with the session's record.

- **The sources are what Jolt's CMake compiles in the configuration,** read from its compile commands, never a list
  kept by hand. The defines it gave every Jolt source are checked against the script's list, which kama.json's
  `cxxflags` repeat, so a pin whose CMake defines something new fails the script rather than building differently.
- **`-DJPH_NO_DEBUG`, in place of the `NDEBUG` Jolt's Release build defines.** Without either, Jolt defines `JPH_DEBUG`
  in a debug build, which changes what it compiles. With it, a debug and a release build compile the same Jolt, and
  differ only in optimisation, which the hash then holds.
- **C++ exceptions and RTTI stay on.** Jolt's CMake turns both off by default, for their overhead alone: Jolt uses
  neither. A package's `cxxflags` reach every C++ file of a program, another package's included, so turning them off
  here would turn them off there.
- **Each Jolt source is compiled through a one-line wrapper in `csrc/units/`,** never named as a `csources` entry,
  since kama puts every entry's folder on the include path of every file in the program, and Jolt's folders hold
  headers that shadow the C library's (`KAMA_GAPS.md`, KJOLT-1).
- **Jolt is started by whatever needs it first,** a shape or a system, and never shut down: joltc's `JPH_Init` does
  nothing the second time, and Jolt's factory and type registry are the process's.
- **A system is made as asked or refused,** never quietly changed: joltc reads a capacity of 0 as its default, and Jolt
  raises body pairs and contact constraints below 4 and lowers any capacity above its ceiling, so `create` refuses
  those settings as `SettingsRefused`. Nothing else can fail: joltc's `JPH_Init` answers true and its constructors
  answer `new`'s object, an allocation that fails aborting, as Jolt's own does. So the package has no error kind for
  them, and `PhysicsError` is `@nonExhaustive` for the refusals still to be bound.
- **Characters are the system's, numbered by it from 1** in the order made, a removed one's number never given again.
  Jolt's own `CharacterID` comes from a process-wide counter, so two runs of one program number their characters alike
  only if something resets it, as Jolt's determinism scene does (`CharacterID::sSetNextCharacterID()` in
  `PerformanceTest/CharacterVirtualScene.h`). The system hands Jolt its own number as each character's ID.
- **Every character meets every other through Jolt's `CharacterVsCharacterCollisionSimple`,** as Jolt's samples, its
  determinism scene and the-mallow-man do. It checks each character against every other, which Jolt's header calls
  brute force, advising a hierarchical structure for many: the stopgap at a crowd's scale, which JOLT-11 replaces. It is
  not thread safe, which the system's one-thread rule already covers.
- **A character's defaults are read from Jolt through the seam,** not through joltc's
  `JPH_CharacterVirtualSettings_Init`, which makes an `EmptyShape` for the settings' shape on every call and never frees
  it at this pin, so a program making settings in a loop would leak. Reported upstream with the seam's other pieces.
- **The seam joins a character's settings from their two halves,** since kama cannot name the struct's `base` member,
  `base` being a kama keyword.
- **A character whose inner body Jolt could not make is refused as `BodyLimit`, and destroyed:** with the system's
  bodies at `maxBodies`, Jolt makes the character anyway, its inner body's id invalid.
- **No user data on a character:** Jolt hands it to the inner body and to contacts, which nothing reads yet.
- **A query meets a body by layer in either of two ways, the program's choice,** as the engines differ: as a layer,
  by the system's `Layers` (Jolt's default filters, Unreal's trace channels), or over a set of layers whatever the
  table says (Unity's and Godot's layer masks). A set is a type of its own, `LayerSet`, which a filter is made from,
  so no layer can be added to a filter made as a layer. Bodies are ignored by id on either.
- **Queries go through the seam,** since joltc's casts take their filters as callbacks set once for the whole process
  (`JPH_ObjectLayerFilter_SetProcs` and the rest), so two filters cannot be in use at once. The seam makes Jolt's own
  default filters from the tables the system was made with, or its own for a set, for each call, and reaches Jolt's
  narrow phase and body locks through joltc's getters. Offered upstream with the seam's other pieces.
- **Jolt's default query settings,** back faces ignored and a convex body solid, so a ray starting inside one meets it
  at once, but for one: a shape cast that starts inside a body answers its deepest point and depth
  (`mReturnDeepestPoint`), as Unreal's sweep answers a start in penetration, so a program can push it out.
- **The closest hit only, for now:** what the player needs. Every hit of a query and overlap tests are JOLT-12, and
  Jolt answers those hits in no fixed order, so they are sorted, by fraction and then body id, before a program sees
  them.
- **A hit names its body, never a character:** a program that wants the character compares the body with
  `characterInnerBody`, or keeps its own map, as kyoten's physics module will.
- **`updateCharacterGroundVelocity` is the program's to call, after the step,** as Jolt leaves `UpdateGroundVelocity`
  to its caller: it matters only on ground that moves between one update and the next, a body the program moves, and
  costs a body lock per character. Bound with the moving bodies (JOLT-13), which made such ground.
- **A body is moved by Jolt's `BodyInterface` calls, each under its name** (JOLT-13): `moveKinematic`,
  `setPositionAndRotation`, `setLinearVelocity`, `setAngularVelocity`, `addForce`, `addTorque`, `addImpulse`,
  `addAngularImpulse`, and Jolt's two overloads at a point as `addForceAt` and `addImpulseAt`, since kama has no
  overloading. Jolt's combined calls (`SetLinearAndAngularVelocity`, `AddForceAndTorque`,
  `AddLinearAndAngularVelocity`, `SetPositionRotationAndVelocity`) are not bound: each does what two of these do, and
  kama keeps one way to do a thing.
- **Jolt pushes only a dynamic body, and the binding follows it:** a force, torque or impulse on a kinematic or static
  body is ignored, as `BodyInterface` ignores it, rather than refused, since a program pushing whatever a shot meets
  should not first ask what it met.
- **`moveKinematic` panics on a static body, a body the system does not hold, or a time not above 0 or not finite:**
  Jolt only asserts that the body moves, and with its asserts off reads a static body's missing motion properties; it
  divides by the time. Each is a program's mistake, as a layer out of range is, and each runs on the misuse leg. Every
  other call leaves a body the system does not hold alone, as Jolt does.
- **A teleport always wakes a body that moves** (`EActivation::Activate`): one left asleep where it was put would hang
  in the air until something touched it.
- **Density is the shape's, as Jolt has it** (`ConvexShape::SetDensity`), not the body's: bodies of one shape share
  it, so a program wanting two densities makes two shapes. A body takes its mass when made, and keeps it.
- **A mass given goes through the seam** (`jolt_seam_body_settings_mass`): Jolt's `CalculateInertia` reads only the
  mass of the `MassProperties` it is handed, so the binding never spells joltc's `JPH_MassProperties` and its inertia
  matrix. Offered upstream with the seam's other pieces. A mass not above 0 or not finite is refused as `MassRefused`
  before anything is made, as a shape's size is: Jolt asserts on it, and with asserts off would divide by it.
- **The package does not declare kama's `reproducible-float`; a program that wants the same bits does,** as the tests
  program does and kyoten's physics adapter does (SPEC.md § Determinism). The package's own code does no arithmetic
  that reaches Jolt: it passes values through, tests finiteness by `x - x`, and reads Jolt's defaults from Jolt, whose
  C++ the package's `cxxflags` compile with `-ffp-contract=off`. The key applies to the whole program, its fused
  multiply-adds off and musl's maths in place of the platform's (kama's `docs/targets.md`), so declared here it would
  cost every program on the package, one that never needs the same bits included. Found by CI on 2026-12-14
  (JOLT-13), when the scene's own sines and a fused multiply-add moved its hash natively on Linux and macOS.
- **The seam keeps every system's object layers in one table of its own** (§ Decided, 7 and 8), which Jolt reads
  through three objects of the seam's, its `BroadPhaseLayerInterface`, `ObjectLayerPairFilter` and
  `ObjectVsBroadPhaseLayerFilter`, handed to joltc's `JPH_PhysicsSystem_Create` in place of joltc's tables. joltc
  deletes them with the system (`JPH_PhysicsSystem_Destroy`), through Jolt's virtual destructors, and each holds the
  table, so it outlives whichever of them and the system's own handle goes last. A pair is one bit of the matrix's lower
  half, row b at b(b + 1)/2, as Jolt's `ObjectLayerPairFilterTable` keeps it, so a new layer's row goes after the rest
  and no bit moves as it grows; each layer keeps the trees it meets, 256 bits, as Jolt's
  `ObjectVsBroadPhaseLayerFilterTable` computes them. Layers are only added, between steps, so a step's threads only
  read it. joltc's tables, sized once, could not grow.
- **`Layers` is the same mechanism:** table layer i is registered as `objectLayerFor({i}, its row, its tree)`, in
  order, so every id a program used before is unchanged, and the scene's hash held.
- **The same groups, mask and tree always answer the same layer,** through a `Map` keyed by the three, kama's `BitSet`
  equal and hashed by its bits whatever its room (KR-537, kama 0.9.1162; kyoten's KY-86, closed), so § Decided, 7's
  stopgap was never needed. A new layer meets each layer whose groups share one with its mask and whose mask shares one
  with its groups, Jolt's mask rule both ways.
- **A layer is kept for the system's life, never freed or renumbered,** as Godot's Jolt module keeps its own
  (`modules/jolt_physics/spaces/jolt_layers.cpp`): it gives each distinct collision layer and mask a Jolt object layer
  of its own, by a hash map, and never frees one. Godot caps them at 8,192 by its 13 bits; this package caps none, the
  table growing with the square of the layers in use. Godot's pair rule meets in either direction, where Jolt's mask
  filter and this package meet in both.
- **`Layers.create` takes no object layer,** for a system whose layers are all by sets.
- **A body moves to another layer by Jolt's `SetObjectLayer`,** which sorts it into the new layer's tree
  (`NotifyBodiesLayerChanged`). A character's layer is the binding's own, handed to Jolt at each update, so
  `setCharacterObjectLayer` changes it there; its inner body is a body, and `setObjectLayer` moves it.
- **A query by groups is found at the call:** the system lists the layers whose groups share one with the query's, then
  uses the seam's filters over a set, since Jolt has no query filter for a group mask. It lists them from a list it
keeps for each group, marked in a set of layers and read back ascending, as the seam's filter searches them: a first
build that tested every layer at each query took 20,000 rays over one group 25.8 ms at 1,000 layers and 214 ms at
8,192, against 8.6 ms over a set, where the lists take 9.9 and 10.7 ms.
- **A compound's settings are given up to the shape made from them** (`Shape.staticCompound(settings: give parts)`):
  Jolt's `ShapeSettings::Create` keeps its first result and answers it again (`mCachedResult`), so settings reused
  after a part was added would make the old shape without a word, and joltc binds no `ClearCachedResult`. Moved in,
  reusing them is a compile error. Two settings types, as Jolt has two, so its documentation reads across.
- **A mutable compound changed in place is not bound yet:** kyoten rebuilds a body's shape whole at each change, as
  Godot's Jolt module does (kyoten's physics.md § Decided, 2026-12-18, question 38), so nothing yet needs Jolt's
  `AddShape`, `RemoveShape` and `ModifyShapes` on a shape a body holds, and the `NotifyShapeChanged` each then asks. It
  stays in JOLT-3's row.
- **A shape with no mass is refused at the body that moves, never at the shape:** Jolt makes a mutable compound of no
  part, and a static body of one, and asserts only when a body that moves takes its mass ("Invalid mass",
  `MotionProperties::SetMassProperties`), an assert the configuration compiles out, which leaves an infinite inverse
  mass. Refused given a mass too, since Jolt then scales no inertia (`MassProperties::ScaleToMass`). The seam reads a
  shape's mass (`jolt_seam_shape_mass`) as `jolt_seam_body_settings_mass` writes one, so joltc's `JPH_MassProperties`
  and its matrix stay unspelt.
- **`setShape` wakes a body that moves,** as every call the package makes on a body does (`JPH_Activation_Activate`),
  where Godot's Jolt module passes `DontActivate`: a sleeping body whose shape grows into a wall must resolve it. Jolt
  never wakes a static body. With its mass updated, a mass given at `addBody` is replaced, as Jolt does; a program that
  keeps one passes `false` and sets its own, as Godot does, once the package binds a mass set (kyoten's KYR-86).
- **`density()` answers `Optional`,** `None` for a shape not convex, since what Jolt makes decides it: a static compound
  of one part at its origin, unturned, is that part, convex.
- **`ShapeSubType` names only the kinds of shape the package makes,** `@nonExhaustive`, one more with each it learns
  to make, rather than Jolt's whole list, whose eight user shapes and eight user convex shapes no program can make
  here. joltc's `JPH_ShapeSubType` lists Jolt's sub types only up to `SoftBody`, and Jolt numbers the empty shape 33,
  so the binding takes joltc's answer as the `int32` it is and names each number by Jolt's `EShapeSubType`. A number
  the package names no shape of panics: every shape is made by the package's own constructors, so only a Jolt pin
  that renumbered its list reaches it, which is why no misuse runs it. A case reads each kind the package makes.
- **A part's rotation is a unit quaternion, unchecked,** as a body's is: Jolt keeps a part's rotation as three floats,
  its w taken as positive (`CompoundShape::SubShape::SetRotation`), and asserts nothing.
- **The empty shape sleeps even spinning:** Jolt gauges sleep by how far points on a body's bounds move
  (`Body::UpdateSleepStateInternal`), and the empty shape's bounds have no extent, so a body of one sleeps after Jolt's
  0.5 s. A body is on the empty shape only until its shapes join it, at load in kyoten's case.
- **A body resting on another sinks into it by Jolt's penetration slop,** 0.02 m (`PhysicsSettings::mPenetrationSlop`),
  which Jolt leaves a resting contact rather than push it out each step: a sphere of 0.5 m on a mesh rests with its
  centre at 0.48 m. A case reading where a body rests allows for it.
- **Mutations a test cannot notice, shown equivalent:** which broad-phase layer an object layer is sorted into, and
  `optimizeBroadPhase`. Both shape only the broad phase's trees: Jolt starts every object layer in broad-phase layer 0,
  and the object-layer pair filter decides every pair, so the steps and the hash are the same. For queries, likewise:
  a set's broad-phase filter taking every tree, since its object-layer filter decides each body; and a `LayerSet`
  keeping a layer twice, which changes no answer, only the set's size; and the depth the seam writes for a ray, which
  `castRay` never reads. For characters: a
  character's back-face mode, and its hit reduction's angle, matter only against a
  triangle mesh or a height field, which the package could not make until 2026-12-19, when the triangle mesh came, so
  cases against a mesh can hold them now (§ Where things stand): Jolt reduces a character's hits only past
  `maxNumHits` on one body. And the order in which a dropped system frees its crowd and itself: the crowd holds its
  characters' pointers alone and frees only its list. For object layers: every layer meeting every tree, which walks
  trees a layer's bodies cannot meet, the pair filter refusing each pair found there, so only the cost changes.
- **A mutation no case can see, and not equivalent:** a refused character left unfreed, a leak. The tests hold no
  count of Jolt's allocations.

## Departures

None from kama's package guidance.
