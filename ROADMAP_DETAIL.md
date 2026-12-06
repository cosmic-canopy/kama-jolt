# @kama/jolt roadmap, the detail

Each row's reasoning: what drives it, what it builds, what it needs, what is open, and what done means. A row's
questions are asked when it comes up, measured first, and their answers are recorded in
[AGENTS.jolt.md](AGENTS.jolt.md) § Decided. When a row ships, its section goes: what was built is the `SPEC.md`, and
how it was decided is the git log. `tools/check-roadmap.sh` holds every section to a row.

**Every row keeps the decided design** (AGENTS.jolt.md § Decided): Jolt's own names, one `PhysicsSystem` owning every
Jolt object and handing out ids, and the configuration the seam pins. Every row is test-first: a change starts with a
test that fails without it, a case green on its first run is proved by mutation, and what a row adds that moves is
added to the hash's scene, so every leg holds it.

<a id="character"></a>
## JOLT-1: `CharacterVirtual`

**Drives it:** kyoten's player, a `CharacterVirtual` on a level of static bodies (kyoten's `docs/design/examples.md`
§ Decided, 2026-12-05, question 4): the engine gives the body, the game writes the movement.

**Builds:** joltc's `JPH_CharacterVirtual` behind a kama type the system owns, as a body is, handed out by id:
- made from a shape (a capsule, built with this row ahead of the rest of JOLT-3), its maximum slope, mass, strength
  and padding;
- its update, Jolt's `ExtendedUpdate`, which sticks to the floor going down and walks up stairs, with the velocity
  the program sets each step;
- what it stands on: its ground state (on the ground, on a slope too steep, unsupported, in the air), the ground's
  normal, velocity and body;
- its position, rotation and velocity read back, as a body's are;
- an inner rigid body when its settings carry one, its shape and its object layer, none by default
  ([decided, 6](AGENTS.jolt.md#decided)).

**Done:** cases that walk it on a floor, stop it at a wall and slide it along one, step it up a stair, hold it on a
slope up to its maximum and slide it down a steeper one, and drop it off an edge, each ground state seen; an inner body
that moves with its character and stops a falling body, and a character without one that a falling body passes
through; and a character with an inner body in the hash's scene, as Jolt's own determinism check runs one.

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

**Drives it:** a level of records and then of glTF (kyoten's A2): the player's capsule first, then what a level's
records and meshes name.

**Builds:** capsule, cylinder, convex hull, triangle mesh, height field and compound shapes, and a shape scaled or
offset, each made with what Jolt refuses checked first and answered as a `PhysicsError`, as a box and a sphere are.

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
