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

<a id="moving-bodies"></a>
## JOLT-13: a moving body's controls

**Drives it:** kyoten's moving bodies, its KYR-82 (kyoten's `docs/design/physics.md` § Decided, 2026-12-13, questions 17 to 20): a door or a hand a game moves, a crate a shot knocks over, an enemy's hit boxes.

**Builds:** what Jolt's `BodyInterface` and `BodyCreationSettings` offer for a body that moves, each refusal checked first and answered as a `PhysicsError`:
- a kinematic body moved to a target position and rotation over a step, `MoveKinematic`, so it pushes what is in its way rather than passing through;
- a body's linear and angular velocity set, and forces, torques and impulses added, at its centre or at a point;
- a shape's density, Jolt's default 1,000 kg/m³, from which a body's mass and inertia are computed, and a mass given with its inertia computed (`CalculateInertia`);
- a character's ground velocity read anew (`UpdateGroundVelocity`), for ground the program moves;
- object layers by group and mask (`ObjectLayerPairFilterMask`) beside the table `Layers` holds today, so a body may be in several layers and name those it meets.

**Decided** (AGENTS.jolt.md § Decided, 7; kyoten's question 27, 2026-12-14): no fixed count. Jolt's `ObjectLayerPairFilterMask` holds 16 groups in a 32-bit layer, so each distinct pair of sets a program uses is one of Jolt's object layers, tested by one bit of a table of the seam's own, as Jolt's `ObjectLayerPairFilterTable` tests one.

**Decided** (AGENTS.jolt.md § Decided, 8; kyoten's question 29, 2026-12-15): the tree count set when a system is made, and a tree named with each pair of sets, so two that collide alike may sort into different trees.

<a id="motion-changed"></a>
## JOLT-14: a motion changed while the program runs

**Drives it:** kyoten's KYR-86 (its `docs/design/physics.md` § Decided, 2026-12-13, question 17): a body's motion changed while the game runs, a door torn off its hinges made dynamic, a ragdoll's limb made kinematic.

**Builds:** Jolt's `SetMotionType`, which needs the body made able to (`BodyCreationSettings::mAllowDynamicOrKinematic`), each refusal checked first: a body made static and not able to, and a body that moves made static, which Jolt allows, its velocities dropped.

**Open, asked when it comes up:** whether a body is made able to change by the program's choice or always, measured: Jolt gives a static body made able to its motion properties, which costs memory per body.

<a id="batches"></a>
## JOLT-15: bodies added and removed in batches

**Drives it:** kyoten's zones streaming in and out (its KYR-61; `docs/design/physics.md` § Decided, 2026-12-15, question 29): an area's bodies enter and leave the simulation together.

**Builds:** Jolt's `BodyInterface::AddBodiesPrepare`, which "can be done on a background thread without influencing the PhysicsSystem", `AddBodiesFinalize`, which "atomically adds all bodies", `AddBodiesAbort`, "useful when streaming in level sections and the player decides to go the other way", and `RemoveBodies`, each refusal checked first. joltc offers none of them, so they go in the seam, offered upstream (JOLT-9). Jolt's own advice: "Always use the batch adding functions when possible!", since "Adding many bodies, one at a time, results in a really inefficient broadphase" (`Docs/Architecture.md`). Measured against bodies added one at a time when built.
