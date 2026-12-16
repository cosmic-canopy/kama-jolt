# Changelog

All notable changes to `@kama/jolt`. The format is [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and this
package follows [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Added

- A body that moves, moved (JOLT-13), each a call of Jolt's `BodyInterface` under its name: `moveKinematic`, a
  kinematic body moved to a target over a step, pushing what is in its way; `setPositionAndRotation`, a teleport;
  `setLinearVelocity` and `setAngularVelocity`; `addForce`, `addTorque`, `addImpulse` and `addAngularImpulse`, and
  `addForceAt` and `addImpulseAt` at a point. Jolt pushes only a dynamic body. `moveKinematic` panics on a static body,
  a body the system does not hold, or a time not above 0 or not finite.
- `motionType(body)`, read back.
- `Shape.setDensity` and `density()`, Jolt's 1,000 kg/m³ until set; one not above 0 or not finite refused as
  `ShapeFailed`.
- `BodyCreationSettings.mass`, a mass given in place of the one the shape's density gives, its inertia scaled to it;
  one not above 0 or not finite refused as `PhysicsError::MassRefused`, a new kind.
- `updateCharacterGroundVelocity`, Jolt's `UpdateGroundVelocity`: the velocity of the body a character stands on read
  anew, for ground the program moves.
- Object layers by group and mask, with no fixed count of groups (JOLT-13; AGENTS.jolt.md § Decided, 7 and 8):
  `PhysicsSystem.objectLayerFor(groups, mask, broadPhaseLayer)` answers the layer of bodies in a set of groups that
  meet a set of groups, sorted into a tree, added between steps if the system lacks it, and the same three always the
  same layer. Two layers meet when each one's groups share one with the other's mask. Read back by
  `objectLayerCount`, `collides` and `broadPhaseLayerOf`.
- `setObjectLayer(body, objectLayer)` and `objectLayer(body)`, Jolt's `SetObjectLayer` and `GetObjectLayer`, and
  `setCharacterObjectLayer`.
- `QueryFilter.ofGroups(groups)`: a query meeting the bodies whose layer's groups share one with the query's.

### Changed

- Every system's layers live in a table of the seam's own, which Jolt reads in place of joltc's and which grows between
  steps; `Layers`' table layer i is the system's object layer i, in group i. The determinism scene's hash is unchanged
  on it.
- `Layers.create` takes no object layer, for a system whose layers are all by sets.
- The determinism scene gains a kinematic paddle, a dense cube, a ball of a given mass, pushes, velocities set and a
  teleport, and its hash is re-recorded.
- SPEC § Determinism names a program's own arithmetic as a condition of the same bits: kama's `reproducible-float`,
  declared by the program, as the tests program now declares it.

### Fixed

- `Layers.create` refuses broad-phase layers past 254, where it took up to 256: Jolt asserts fewer than 255
  (`BroadPhaseQuadTree::Init`), and a system made with 256 ended its program with Jolt's "QuadTree: Out of nodes!"
  before its first step returned, Jolt's loops over a tree's byte never ending.

### Notes

- Needs kama 0.9.1165 or later, kyoten's pin: the layers' map is keyed by a `BitSet`, which kama first allows in
  0.9.1162 (KR-537).
- The tests: 248 cases natively and 247 on wasm, the determinism scene's hash held on every leg and at three thread
  counts, and each of the package's 22 panics run on its own on every leg. CI was green on Linux x86-64, Windows x86-64
  and macOS arm64 on the 0.9.1165 pin (`6ca3ed9`).

## [0.1.0] — 2026-12-10

The first version.

### Added

- Jolt Physics v5.6.0 and joltc `886e088`, vendored by `tools/vendor-jolt.sh` and compiled by kama from source,
  natively and for the web, cross-platform deterministic, with a seam that fails a build that loses the configuration.
- `PhysicsSystem`, `PhysicsSettings`, `Layers` and `PhysicsError`: a physics system with its layer tables and its job
  system, Jolt's thread pool natively and the calling thread on the web, and `concurrency()`; settings Jolt would not
  honour as asked refused as `SettingsRefused`, `PhysicsSettings.valid()` and Jolt's ceilings.
- `Shape`: boxes, spheres and capsules, a size Jolt cannot take (not above its convex radius, or not finite) refused as
  `ShapeFailed` before Jolt is asked.
- `BodyId`, `BodyCreationSettings` and `MotionType`: static, kinematic and dynamic bodies added, read back and removed.
- `step` and `StepReport`: a step in collision steps, and which capacity, if any, dropped contacts.
- Characters, Jolt's `CharacterVirtual`: `addCharacter` and `addCharacterWithInnerBody`, `CharacterId`,
  `CharacterVirtualSettings` and `ExtendedUpdateSettings` with Jolt's own defaults, `updateCharacter` and
  `extendedUpdateCharacter`, the ground's state, position, normal, velocity and body, `characterContacts`,
  `refreshCharacterContacts` for a character set somewhere new, and every character meeting every other.
- Queries: `castRay` and `castShape`, each answering the closest hit as a `RayHit` or a `ShapeHit`, through a
  `QueryFilter` made as a layer, by the system's `Layers`, or over a `LayerSet`, with bodies ignored.
- The tests: 166 cases natively and 165 on wasm, a fixed scene's hash, two characters in it and rays and swept shapes
  cast through it, held on every leg and at three thread counts, and each of the package's panics run on its own on
  every leg.

### Notes

- Seeded on kama 0.9.1068 (2026-12-05), kyoten's pin.
- macOS arm64 held (2026-12-06): every leg green on the Mac on kyoten's pin 0.9.1073, the scene's hash equal to the one
  recorded on Windows, and Jolt's contact-constraint ceiling the same as x86-64's.
- Needs kama 0.9.1113 or later: kama 0.9.1112 renamed std::math's types (`F32Vec3`, `F32Quat`), which the API names.
- Published with kama 0.9.1118, the first release at that floor. The tests were green on it on macOS arm64, natively
  and on wasm, debug and release. CI was green on Linux x86-64, Windows x86-64 and macOS arm64 on 0.9.1113.
- First-party, as every `@kama/*` package is (the owner, 2026-12-10).
