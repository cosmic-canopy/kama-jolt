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
box under 10 cm on any side, such as a level's thin wall (found by kyoten's physics module, 2026-12-06). And a mutable
compound changed in place, Jolt's `AddShape`, `RemoveShape` and `ModifyShapes`, a body told by `NotifyShapeChanged`.

**Built 2026-12-18:** the static and mutable compounds made from their settings, a shape moved and turned
(`RotatedTranslatedShape`), the empty shape and a body's shape set anew, for kyoten's KYR-82 part 5 (AGENTS.jolt.md
§ Where things stand).

**Built 2026-12-19:** the convex hull and the triangle mesh, for kyoten's KYR-10, a collider made from a glTF model's
mesh (AGENTS.jolt.md § Where things stand).

**Built 2026-12-26:** the scaled shape, for kyoten's KYR-10 part 3, where one hull or mesh is made for every entity
drawn from it, each at its own scale (AGENTS.jolt.md § Where things stand).

**Decided by kyoten** (its physics.md § Decided, 2026-12-19, amended 2026-12-26, question 41): a level's records say a
model's collision: every triangle on a static or a kinematic body, a lift or a ship's deck, which this package allows
with its mass left alone; and a convex hull made from a mesh for a body the simulation moves. A triangle mesh in Jolt
collides with neither another mesh nor a height field.

<a id="internal-edges"></a>
## JOLT-18: edges inside one body not caught on

**Drives it:** kyoten's KYR-10 part 4 (its `docs/design/physics.md` § Decided, 2026-12-28, question 55): a model's static
collision is one body of a shape a part, over whose seams a crate slid as over one box only with this on, 18 runs of 18
against none.

**Builds:** `BodyCreationSettings.enhancedInternalEdgeRemoval`, Jolt's own field and its default, off. Jolt applies it to
two bodies when either has it, and only to edges within one body. A character's settings have theirs already.

<a id="motion-changed"></a>
## JOLT-14: a motion changed while the program runs

**Drives it:** kyoten's KYR-86 (its `docs/design/physics.md` § Decided, 2026-12-13, question 17): a body's motion changed while the game runs, a door torn off its hinges made dynamic, a ragdoll's limb made kinematic.

**Builds:** Jolt's `SetMotionType`, which needs the body made able to (`BodyCreationSettings::mAllowDynamicOrKinematic`), each refusal checked first: a body made static and not able to, and a body that moves made static, which Jolt allows, its velocities dropped.

**Open, asked when it comes up:** whether a body is made able to change by the program's choice or always, measured: Jolt gives a static body made able to its motion properties, which costs memory per body.

<a id="batches"></a>
## JOLT-15: bodies added and removed in batches

**Drives it:** kyoten's zones streaming in and out (its KYR-61; `docs/design/physics.md` § Decided, 2026-12-15, question 29): an area's bodies enter and leave the simulation together.

**Builds:** Jolt's `BodyInterface::AddBodiesPrepare`, which "can be done on a background thread without influencing the PhysicsSystem", `AddBodiesFinalize`, which "atomically adds all bodies", `AddBodiesAbort`, "useful when streaming in level sections and the player decides to go the other way", and `RemoveBodies`, each refusal checked first. joltc offers none of them, so they go in the seam, offered upstream (JOLT-9). Jolt's own advice: "Always use the batch adding functions when possible!", since "Adding many bodies, one at a time, results in a really inefficient broadphase" (`Docs/Architecture.md`). Measured against bodies added one at a time when built.
