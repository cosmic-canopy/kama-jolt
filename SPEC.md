# @kama/jolt — the specification

What this package **is**, written after each piece lands. Never speculative: what is described here exists and is
tested. What comes next is [ROADMAP.md](ROADMAP.md), the decided design and its reasons are
[AGENTS.jolt.md](AGENTS.jolt.md) § Decided, and the history is the git log and [CHANGELOG.md](CHANGELOG.md).

**Where it stands** (2026-12-05, kama 0.9.1068): a physics system, its layers and its job system; box and sphere
shapes; static, kinematic and dynamic bodies; a step and its report; held by 73 cases natively on Windows (debug and
release) and 72 on wasm under node (debug and release), a fixed scene's hash equal on all four. Not published.

## Using it

Everything is `import { jolt::… }`. Units are Jolt's: metres, seconds, kilograms and radians, +Y up.

```kama fragment
import { std::math::Vec3, std::math::Quat, jolt::PhysicsSystem, jolt::PhysicsSettings, jolt::Layers, jolt::Shape,
         jolt::BodyCreationSettings, jolt::MotionType, jolt::BodyId };

Layers layers = Layers.movingAndStatic();
PhysicsSystem system = …PhysicsSystem.create(settings: PhysicsSettings.defaults(), layers: layers)…;
Shape ball = …Shape.sphere(radius: 0.5)…;
BodyCreationSettings s = BodyCreationSettings.of(position: Vec3.of(x: 0.0, y: 10.0, z: 0.0),
    rotation: Quat.identity(), motionType: MotionType::Dynamic, objectLayer: 1);
BodyId b = …system.addBody(shape: ball, settings: s)…;
StepReport r = system.step(deltaTime: 1.0 / 60.0, collisionSteps: 1);
Vec3 p = system.position(body: b);
```

Each `…` is a `Result` the program unwraps; what each refuses is below.

**Build it optimized in a debug build.** A debug build compiles every package at `-O0`, Jolt included, and only the
program's own manifest can raise a package: name the package in its `debug.optimize`, as kama's `docs/targets.md`
describes. Stepping into Jolt at `-O0` is a fair choice for a session that debugs Jolt; a game wants it optimized.

## The system

`PhysicsSystem` is one Jolt physics system and owns every Jolt object in it: its bodies, its layer tables and its job
system. A program holds `BodyId`s, plain data. Dropping the system frees all of it.

- **`ctor Result<PhysicsSystem, PhysicsError> create(PhysicsSettings settings, const ref Layers layers)`** starts Jolt
  if nothing has, and makes the system. It refuses settings Jolt would not honour as asked, as `SettingsRefused`;
  nothing else is refused, since an allocation that fails aborts, as Jolt's own does.
- **`PhysicsSettings.defaults()`**: room for 10,240 bodies, 65,536 body pairs and 10,240 contact constraints (joltc's
  defaults), gravity (0, −9.81, 0), and `threads` 0. Each field is public.
- **`PhysicsSettings.valid()`** answers whether `create` takes the settings: bodies from 1, body pairs and contact
  constraints from 4, each to Jolt's ceiling, and `threads` not negative. Outside them Jolt would make another system
  than the one asked for: joltc reads a capacity of 0 as its default, Jolt raises body pairs and contact constraints
  below 4 to 4, and lowers a capacity above its ceiling to the ceiling.
- **Jolt's ceilings**, `PhysicsSettings::bodyLimit()`, `bodyPairLimit()` and `contactConstraintLimit()`: 8,388,608
  bodies and 107,374,182 body pairs everywhere, and 8,947,848 contact constraints on x86-64 and 9,099,506 on wasm, since
  they follow the size of Jolt's own structures. Each costs far more memory than a program wants.
- **Threads.** Natively, a step's jobs run on `threads` worker threads, Jolt's own count (one per core, less one) when
  0, and on the calling thread: `concurrency()` answers how many at once. On the web every job runs on the calling
  thread, whatever is asked, and `concurrency()` is 1. Every method is called from the thread that owns the system, and
  two systems are never stepped at once, since joltc keeps one temporary allocator for the process.
- **Jolt is started once per process and never shut down**, by whichever of a shape or a system comes first.

## Layers

`Layers` says which object layers collide and which broad-phase layer each one's bodies are sorted into, as Jolt asks
before it makes a system.

| | |
|---|---|
| `ctor create(uint32 objectLayers, uint32 broadPhaseLayers)` | every layer in broad-phase layer 0, nothing colliding; it panics on no object layer, or broad-phase layers not 1 to 256 |
| `ctor movingAndStatic()` | Jolt's own two: layer 0 for bodies that do not move, in a broad-phase tree of its own, and layer 1 for those that do, colliding with both |
| `assign(objectLayer, broadPhaseLayer)` | sorts a layer's bodies into a broad-phase layer; it panics out of range |
| `collide(a, b)` | the two layers collide, in either order; it panics out of range |
| `collides(a, b)`, `objectLayers()`, `broadPhaseLayers()` | read back |

A layer out of range is a program's mistake, not its input, so it panics as an index out of range does.

## Shapes

`Shape` is a collision shape. Jolt counts its references: each body made from a shape holds its own, so a shape may be
dropped once its bodies are made, and one shape may serve any number of bodies.

| | refuses, as `ShapeFailed` |
|---|---|
| `ctor Result<Shape, PhysicsError> box(Vec3 halfExtent)` | a half extent not above 0.05 m on every axis, Jolt's convex radius, or not finite |
| `ctor Result<Shape, PhysicsError> sphere(float32 radius)` | a radius not above 0, or not finite |

## Bodies

- **`fn Result<BodyId, PhysicsError> addBody(const ref Shape shape, BodyCreationSettings settings)`** makes a body and
  adds it, active if it moves: Jolt never activates a static body. `BodyLimit` when the system holds `maxBodies` already. A layer the
  system's `Layers` does not have panics.
- **`BodyCreationSettings.of(position, rotation, motionType, objectLayer)`**, its friction 0.2 and restitution 0,
  Jolt's defaults; each field is public. `MotionType` is `Static`, `Kinematic` or `Dynamic`.
- **`removeBody(BodyId body)`** removes and frees it. Its id names nothing after: a later body in its slot carries a
  new sequence number, so its id differs.
- **Read back, as of the last step:** `position`, `rotation`, `linearVelocity`, `angularVelocity`, `isActive` (a moving
  body comes to rest and sleeps; a static one is never active) and `bodyCount()`.
- **`BodyId`** is Jolt's `BodyID`, its index and sequence number: `raw()`, `fromRaw(raw:)`, `invalid()`, `isValid()`,
  `equals(other:)`.

## Stepping

- **`fn StepReport step(float32 deltaTime, int32 collisionSteps)`** advances the simulation `deltaTime` seconds in
  `collisionSteps` collision steps: 1 at 60 Hz, more at a coarser step, as Jolt advises.
- **`StepReport`**: whether the step dropped contacts because a capacity was too small: `manifoldCacheFull`,
  `bodyPairCacheFull`, `contactConstraintsFull`, and `complete()` when none. Jolt raises each capacity to 4 at least,
  and body pairs and cached manifolds share one allocator sized by both.
- **`optimizeBroadPhase()`** rebuilds the broad phase's trees, as Jolt advises after adding many bodies at once.

## Determinism

**A program that makes the same bodies in the same order and steps them the same way gets the same bits on every
target and at every thread count**, Jolt's cross-platform determinism (AGENTS.jolt.md § Decided, 5). The tests hold it
with a fixed scene, a floor, a pyramid of ten boxes, three spheres and a turned box, stepped 240 times at 60 Hz, whose
hash of every body's position, rotation and velocities is recorded once and held on every leg and at 1, 4 and the
default worker threads. A change to Jolt, joltc, the configuration or the scene re-records it, with its reason.

Jolt's own conditions hold for a program: the same calls in the same order; and what Jolt answers in no fixed order
(broad-phase query results, contact callbacks, its list of active bodies) sorted before it decides anything.

## What is built in

Jolt Physics v5.6.0 and joltc `886e088`, vendored by `tools/vendor-jolt.sh` and compiled by kama from source on every
target (`third_party/VENDORED.md`):
- Jolt's 130 sources that its CMake compiles with cross-platform determinism on, single precision, 32-bit object
  layers, and no asserts, profiler, debug renderer, `ObjectStream`, GPU compute or floating-point exceptions;
- each platform's vector unit, as Jolt's CMake builds it: AVX2, BMI, POPCNT, LZCNT and F16C on x86-64, so a program
  needs an x86-64 processor with AVX2; SIMD128 on wasm; NEON on arm64;
- `-ffp-contract=off` and the defines in kama.json's `cxxflags`, which reach every C++ file of a program;
- a seam (`csrc/seam/`) that fails the build if any of this is lost, and answers the job system's concurrency.

## Errors

`PhysicsError` is `@nonExhaustive`, so a program's `match` keeps a `case _:` and a kind added later breaks nothing:
`SettingsRefused`, `ShapeFailed` and `BodyLimit`, each with its `message()`.

## Notices

A program built on it carries Jolt's and joltc's MIT notices ([THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md)).
