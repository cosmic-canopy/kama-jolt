# Changelog

All notable changes to `@kama/jolt`. The format is [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and this
package follows [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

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
