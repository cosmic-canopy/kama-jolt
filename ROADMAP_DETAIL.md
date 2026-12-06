# @kama/jolt roadmap, the detail

Each row's reasoning: what drives it, what it builds, what it needs, what is open, and what done means. A row's
questions are asked when it comes up, measured first, and their answers are recorded in
[AGENTS.jolt.md](AGENTS.jolt.md) § Decided. When a row ships, its section goes: what was built is the `SPEC.md`, and
how it was decided is the git log. `tools/check-roadmap.sh` holds every section to a row.

**Every row keeps the decided design** (AGENTS.jolt.md § Decided): Jolt's own names, one `PhysicsSystem` owning every
Jolt object and handing out ids, and the configuration the seam pins. Every row is test-first: a change starts with a
test that fails without it, a case green on its first run is proved by mutation, and what a row adds that moves is
added to the hash's scene, so every leg holds it.

<a id="queries"></a>
## JOLT-2: queries

**Drives it:** a player's aim and its checks of the world, a ray, and a shape swept along a path.

**Builds:** a ray cast and a shape cast through the system's narrow phase, filtered by object layer and with a body to
ignore (the caster's own), answering the closest hit: its body, its point, its normal and its fraction of the path.

**Determinism:** Jolt answers a query's hits in no fixed order, so a query that answers more than the closest sorts
them (by fraction, then by body id) before a program sees them.

**Done:** cases that hit the nearest of several bodies, miss a layer filtered out and the ignored body, and agree on
every leg.

<a id="shapes"></a>
## JOLT-3: the level's shapes

**Drives it:** a level of records and then of glTF (kyoten's A2): what a level's records and meshes name.

**Builds:** cylinder, convex hull, triangle mesh, height field and compound shapes, and a shape scaled or offset, each
made with what Jolt refuses checked first and answered as a `PhysicsError`, as a box, a sphere and a capsule are.

**Open, asked when it comes up:** a triangle mesh in Jolt is for static bodies, colliding with neither another mesh
nor a height field; whether a level's moving props are convex hulls made from their meshes or compounds of boxes is the
level's question, measured on A2's level.

<a id="publish"></a>
## JOLT-10: the first publish

**Needs:**
- kama's ruling on whether `@kama/jolt` is first-party, relayed by the owner;
- `tests/` green on every target the package claims: Windows natively and on wasm, and macOS on arm64 (JOLT-8), with
  Linux when a machine runs it;
- the README and the description written for the registry, its `debug.optimize` advice included.
