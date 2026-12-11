# @kama/jolt roadmap, the detail

Each row's reasoning: what drives it, what it builds, what it needs, what is open, and what done means. A row's
questions are asked when it comes up, measured first, and their answers are recorded in
[AGENTS.jolt.md](AGENTS.jolt.md) § Decided. When a row ships, its section goes: what was built is the `SPEC.md`, and
how it was decided is the git log. `tools/check-roadmap.sh` holds every section to a row.

**Every row keeps the decided design** (AGENTS.jolt.md § Decided): Jolt's own names, one `PhysicsSystem` owning every
Jolt object and handing out ids, and the configuration the seam pins. Every row is test-first: a change starts with a
test that fails without it, a case green on its first run is proved by mutation, and what a row adds that moves is
added to the hash's scene, so every leg holds it.

<a id="shapes"></a>
## JOLT-3: the level's shapes

**Drives it:** a level of records and then of glTF (kyoten's A2): what a level's records and meshes name.

**Builds:** cylinder, convex hull, triangle mesh, height field and compound shapes, and a shape scaled or offset, each
made with what Jolt refuses checked first and answered as a `PhysicsError`, as a box, a sphere and a capsule are. And
a box's convex radius below Jolt's 0.05 m, as `BoxShapeSettings` takes one: `box` holds it at 0.05 m, so it refuses a
box under 10 cm on any side, such as a level's thin wall (found by kyoten's physics module, 2026-12-06).

**Open, asked when it comes up:** a triangle mesh in Jolt is for static bodies, colliding with neither another mesh
nor a height field; whether a level's moving props are convex hulls made from their meshes or compounds of boxes is the
level's question, measured on A2's level.

<a id="publish"></a>
## JOLT-10: the first publish

**Needs:**
- kama's ruling on whether `@kama/jolt` is first-party, relayed by the owner. *Ruled first-party on 2026-12-10*
  ([AGENTS.jolt.md](AGENTS.jolt.md#decided), 1); kama's docs do not record it yet, a gap filed in `KAMA_GAPS.md`;
- `tests/` green on every target the package claims: Linux x86-64, Windows x86-64 and macOS arm64, natively and on
  wasm. *CI green on all three on 0.9.1113 (374baf0)*; to be run again on the kama release it publishes with;
- the README and the description written for the registry, its `debug.optimize` advice included. *The README's
  "Using it", 2026-12-10: the dependency, `debug.optimize`, and an example that builds and runs.*
- a kama release at the floor, 0.9.1113, or later: the registry's index carries no floor, so a version published
  above the newest release fails every consumer's install.
