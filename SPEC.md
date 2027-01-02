# @kama/jolt — the specification

What this package **is**, written after each piece lands. Never speculative: what is described here exists and is
tested. What comes next is [ROADMAP.md](ROADMAP.md), the decided design and its reasons are
[AGENTS.jolt.md](AGENTS.jolt.md) § Decided, and the history is the git log and [CHANGELOG.md](CHANGELOG.md).

**Where it stands** (2027-01-02, kama 0.10.0): a physics system, its layers, by a table or by sets of groups with
no fixed count, and its job system; box, sphere and capsule shapes and their density, static and mutable compounds of
them, a shape moved and turned, or scaled, and the empty shape; static, kinematic and dynamic bodies, a mass given or computed,
each moved by a kinematic move, a teleport, a velocity set or a push, moved to another layer, or given another shape, and not caught on the edges inside another;
Jolt's `CharacterVirtual`; a ray and a swept shape, by layers or by groups; a step and its report. 344 cases hold it
natively (debug and release) and 343 on wasm under node (debug and release). A fixed scene's hash is equal on every
leg, and each of its 22 panics runs on its own on every leg. Published as 0.1.0 (2026-12-10), and as 0.1.1, the moving
bodies, the object layers, the compounds, the convex hull and the triangle mesh (2026-12-22), and as 0.1.2, the scaled shape (2026-12-27), and as 0.1.3, the edges inside a body not caught on (2026-12-28), and as 0.1.4, the bits that number a shape's parts and sharp edges for a box and a hull (2026-12-30), and as 0.1.5, the part of a body a query met (2027-01-02).

## Using it

Everything is `import { jolt::… }`. Units are Jolt's: metres, seconds, kilograms and radians, +Y up.

```kama fragment
import { std::math::F32Vec3, std::math::F32Quat, jolt::PhysicsSystem, jolt::PhysicsSettings, jolt::Layers, jolt::Shape,
         jolt::BodyCreationSettings, jolt::MotionType, jolt::BodyId };

Layers layers = Layers.movingAndStatic();
PhysicsSystem system = …PhysicsSystem.create(settings: PhysicsSettings.defaults(), layers: layers)…;
Shape ball = …Shape.sphere(radius: 0.5)…;
BodyCreationSettings s = BodyCreationSettings.of(position: F32Vec3.of(x: 0.0, y: 10.0, z: 0.0),
    rotation: F32Quat.identity(), motionType: MotionType::Dynamic, objectLayer: 1);
BodyId b = …system.addBody(shape: ball, settings: s)…;
StepReport r = system.step(deltaTime: 1.0 / 60.0, collisionSteps: 1);
F32Vec3 p = system.position(body: b);
```

Each `…` is a `Result` the program unwraps; what each refuses is below.

**Build it optimized in a debug build.** A debug build compiles every package at `-O0`, Jolt included, and only the
program's own manifest can raise a package: name the package in its `debug.optimize`, as kama's `docs/targets.md`
describes. Stepping into Jolt at `-O0` is a fair choice for a session that debugs Jolt; a game wants it optimized.

## The system

`PhysicsSystem` is one Jolt physics system and owns every Jolt object in it: its bodies, its characters, its object
layers' table and its job system. A program holds `BodyId`s and `CharacterId`s, plain data. Dropping the system frees all of
it.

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
  bodies and 107,374,182 body pairs everywhere, and 8,947,848 contact constraints on x86-64 and arm64 and 9,099,506 on wasm, since
  they follow the size of Jolt's own structures. Each costs far more memory than a program wants.
- **Threads.** Natively, a step's jobs run on `threads` worker threads, Jolt's own count (one per core, less one) when
  0, and on the calling thread: `concurrency()` answers how many at once. On the web every job runs on the calling
  thread, whatever is asked, and `concurrency()` is 1. Every method is called from the thread that owns the system, and
  two systems are never stepped at once, since joltc keeps one temporary allocator for the process.
- **Jolt is started once per process and never shut down**, by whichever of a shape or a system comes first.

## Layers

An object layer is a number a body names, and every layer of a system is one mechanism (AGENTS.jolt.md § Decided, 7
and 8): it is in a set of groups, meets a set of groups, and is sorted into one of the system's broad-phase trees. Two
layers meet when each one's groups share one with the other's mask, Jolt's `ObjectLayerPairFilterMask` rule with no
fixed count of groups: a group is any index kama's `BitSet` takes. A system takes its count of trees and its first
layers from `Layers`, as Jolt asks before it makes a system, and adds layers by sets between steps.

**`Layers`, a table:**

| | |
|---|---|
| `ctor create(uint32 objectLayers, uint32 broadPhaseLayers)` | every layer in broad-phase layer 0, nothing colliding, and none for a system whose layers are all by sets; it panics on broad-phase layers not 1 to 254, Jolt's own bound |
| `ctor movingAndStatic()` | Jolt's own two: layer 0 for bodies that do not move, in a broad-phase tree of its own, and layer 1 for those that do, colliding with both |
| `assign(objectLayer, broadPhaseLayer)` | sorts a layer's bodies into a broad-phase layer; it panics out of range |
| `collide(a, b)` | the two layers collide, in either order; it panics out of range |
| `collides(a, b)`, `objectLayers()`, `broadPhaseLayers()` | read back |

Table layer i is the system's object layer i: in group i, meeting the groups of the layers its row names, in the tree
it was assigned.

**By sets, on the system:**

| | |
|---|---|
| `fn uint32 objectLayerFor(const ref BitSet groups, const ref BitSet mask, uint32 broadPhaseLayer)` | the object layer of the bodies in `groups` that meet the bodies in the groups of `mask`, sorted into that tree, added if the system lacks it. The same three always answer the same layer, the sets equal by their bits whatever their room, so table layer i is `objectLayerFor({i}, its row, its tree)`. It panics on a tree the system lacks |
| `objectLayerCount()` | the layers the system holds: the table's, then each added, numbered in that order |
| `collides(a, b)`, `broadPhaseLayerOf(objectLayer)` | read back, as Jolt reads them |

A layer is kept for the system's life, never freed or renumbered, as Godot's Jolt module keeps its own. The table Jolt
reads grows with the square of the layers in use, a bit a pair, about 125 KB at 1,000, and a pair test is one bit read
at any count. Adding a layer tests its sets against every layer's before it, so adding them grows with their square: natively at
`--release` on one thread, 1,000 layers are added in about 2 ms and 8,192 in about 0.8 s.

A layer out of range is a program's mistake, not its input, so it panics as an index out of range does.

## Shapes

`Shape` is a collision shape. Jolt counts its references: each body or character made from a shape holds its own, so
a shape may be dropped once they are made, and one shape may serve any number.

| | refuses, as `ShapeFailed` |
|---|---|
| `ctor Result<Shape, PhysicsError> box(F32Vec3 halfExtent)` | a half extent not above 0.05 m on every axis, Jolt's convex radius, or not finite |
| `ctor Result<Shape, PhysicsError> boxWith(F32Vec3 halfExtent, float32 convexRadius)` | a radius below 0, or a half extent not above it on every axis, or either not finite |
| `ctor Result<Shape, PhysicsError> sphere(float32 radius)` | a radius not above 0, or not finite |
| `ctor Result<Shape, PhysicsError> capsule(float32 halfHeightOfCylinder, float32 radius)` | either not above 0, or not finite: a capsule of no height is a sphere, which `sphere` makes |
| `ctor Result<Shape, PhysicsError> convexHull(View<const F32Vec3> points)` | a point not finite, before Jolt sees it; and as Jolt refuses it, fewer than three points, points on one line, or a hull it cannot build within its tolerance |
| `ctor Result<Shape, PhysicsError> convexHullWith(View<const F32Vec3> points, float32 maxConvexRadius)` | a radius below 0, or not finite; and what `convexHull` refuses |
| `ctor Result<Shape, PhysicsError> mesh(View<const F32Vec3> vertices, View<const uint32> indices)` | indices not three to a triangle, an index past the vertices, or a vertex not finite, before Jolt sees them; and as Jolt refuses it, no triangle left once it drops each degenerate or repeated one, or a mesh too big for its sub shape ids |

A capsule stands about its centre along Y, its whole height 2 × (`halfHeightOfCylinder` + `radius`).

**A convex hull** is Jolt's `ConvexHullShape`: the hull of `points`, about the origin they are given about, rounded by up
to Jolt's default convex radius, 0.05 m, less where the hull is too small for it. It is convex, so it has a density,
and a body that moves weighs the hull's own volume, never its bounds'. **A mesh** is Jolt's `MeshShape`, for a static
body: each three of `indices` name a triangle's three `vertices`, wound counter-clockwise seen from its front, as Jolt
asks and glTF winds a front face. It has no volume, so no density and no mass, and a body that moves is refused one as
`MassRefused` (§ Bodies), as Jolt cannot weigh it. A kinematic body takes one all the same where its mass is left alone:
made of the empty shape, then `setShape(body, mesh, updateMassProperties: false)`, it moves as it is told and lifts what
rests on it.

**Shapes of parts,** each under Jolt's name. Each holds its own reference to each part, so a part may be dropped once
held.

| | |
|---|---|
| `ctor Result<Shape, PhysicsError> staticCompound(StaticCompoundShapeSettings settings)` | Jolt's `StaticCompoundShape`, made whole, the faster to query. Refuses a compound of no part as `ShapeFailed`, as Jolt does. Of one part Jolt makes no compound: the part itself, at the origin unturned, else that part moved and turned |
| `ctor Result<Shape, PhysicsError> mutableCompound(MutableCompoundShapeSettings settings)` | Jolt's `MutableCompoundShape`, slower to query. It may hold no part, and has no mass then |
| `ctor rotatedTranslated(F32Vec3 position, F32Quat rotation, const ref Shape shape)` | Jolt's `RotatedTranslatedShape`: `shape` moved by `position` and turned by `rotation`, a unit quaternion |
| `ctor Result<Shape, PhysicsError> scaled(F32Vec3 scale, const ref Shape shape)` | Jolt's `ScaledShape`: `shape` sized by `scale` on each axis about its origin, mirrored where one is below 0, a mesh's faces still facing out. One hull or mesh, slow to make, so serves bodies of any size. It weighs the scaled volume at `shape`'s own density. Refuses a scale not finite, before Jolt sees it, and one Jolt calls not valid for `shape` (`IsValidScale`), as `ShapeFailed`: 0 on an axis, or a sphere stretched on one |
| `ctor empty(F32Vec3 centerOfMass)` | Jolt's `EmptyShape`: no volume, met by no query and colliding with nothing, a placeholder for a body made before its shape is known. A body that moves of one weighs 1 kg, its inertia the identity about `centerOfMass`; its bounds have no extent, so it sleeps at 0.5 s even spinning, as Jolt gauges sleep |

`StaticCompoundShapeSettings.make()` and `MutableCompoundShapeSettings.make()` hold a compound's parts:
`addShape(position, rotation, shape)` places one at `position`, turned by `rotation`, a unit quaternion, within the
compound. The settings are given up to the shape made from them, `Shape.staticCompound(settings: give parts)`, since
Jolt answers a settings object's first result again. Compounds nest, each level taking one of Jolt's 32 bits of sub
shape id, and one nested deeper is refused as `ShapeFailed`.

**Density.** A convex shape, a box, a sphere, a capsule or a convex hull, has a density, from which a body that moves takes its mass
and inertia when it is made: Jolt's 1,000 kg/m³ until set. `fn Result<Unit, PhysicsError> setDensity(float32 density)`
sets it, in kg/m³, and refuses one not above 0, or not finite, or a shape not convex, as `ShapeFailed`, the shape's
own kept; `density()` reads it back, `None` for a shape not convex. A shape of parts weighs by each part's own. A body
keeps what it was made with, so a density set later changes only the bodies made after.

**What a shape is.** `fn ShapeSubType subType()` is Jolt's `GetSubType`, under Jolt's names: `Sphere`, `Box`,
`Capsule`, `ConvexHull`, `StaticCompound`, `MutableCompound`, `RotatedTranslated`, `Scaled`, `Mesh` or `Empty`. `ShapeSubType`
names each kind of shape the package makes, one more with each it learns to make, so it is `@nonExhaustive`. A static
compound of one part reads as what Jolt makes of it: the part, or the part moved and turned.

**How round an edge is.** Jolt rounds a box's and a hull's edges for its collision tests by a convex radius, 0.05 m unless
`boxWith` or `convexHullWith` is given another, the shape's size unchanged. Where two of one body meet, rounded edges leave
a groove that `enhancedInternalEdgeRemoval` does not take for a seam: a character asked to walk at 3 m/s is slowed to 2.95
there, and a turned crate can be lifted. With a radius of 0 neither is. On a body each, sharp edges catch more, not less.

**How many parts fit.** `fn uint32 subShapeIdBits()` is Jolt's `GetSubShapeIDBitsRecursive`: how many bits number every
part of the shape, the parts inside its parts too. A convex shape takes none, a mesh those its triangles need (21 for
100,000 of them), a compound of `n` parts 32 less the leading zeros of `n - 1`, beside the most any one part takes, and
a scaled or moved shape its inner shape's. Jolt makes no compound past 32, refused as `ShapeFailed`.

## Bodies

- **`fn Result<BodyId, PhysicsError> addBody(const ref Shape shape, BodyCreationSettings settings)`** makes a body and
  adds it, active if it moves: Jolt never activates a static body. `BodyLimit` when the system holds `maxBodies` already. A layer the
  system does not hold panics.
- **`BodyCreationSettings.of(position, rotation, motionType, objectLayer)`**, its friction 0.2 and restitution 0,
  Jolt's defaults, and no `mass`; each field is public. `MotionType` is `Static`, `Kinematic` or `Dynamic`.
- **`enhancedInternalEdgeRemoval`**, a field of the settings, off as Jolt leaves it, is Jolt's
  `mEnhancedInternalEdgeRemoval`: contacts with the edges inside one body, between its triangles or its shapes, are left
  out, so what slides over them is not caught. Jolt applies it to two bodies when either has it, and never to the seam
  between two bodies. Joining a mesh's vertices does not do it alone: where two closed slabs meet, four triangles share
  an edge. A seam where shapes of different sizes meet can still catch, as Jolt's `Architecture.md` says.
- **Mass.** With no `mass`, a body that moves takes the mass and inertia its shape's volume and density give it, Jolt's
  `CalculateMassAndInertia`. A `mass` given, in kilograms, takes the place of that one, the shape's inertia scaled to
  it, Jolt's `CalculateInertia`; `addBody` refuses one not above 0, or not finite, as `MassRefused`, and makes nothing.
  It refuses a body that moves of a shape with no mass, a mutable compound of no part or a mesh, the same way, given a
  mass or not, as Jolt refuses it. A static body has no mass, and Jolt reads none.
- **`removeBody(BodyId body)`** removes and frees it. Its id names nothing after: a later body in its slot carries a
  new sequence number, so its id differs.
- **Read back, as of the last step:** `position`, `rotation`, `linearVelocity`, `angularVelocity`, `isActive` (a moving
  body comes to rest and sleeps; a static one is never active), `motionType` (`Static` for a body the system does not
  hold, as Jolt answers) and `bodyCount()`.
- **`BodyId`** is Jolt's `BodyID`, its index and sequence number: `raw()`, `fromRaw(raw:)`, `invalid()`, `isValid()`,
  `equals(other:)`.
- **`fn Result<Unit, PhysicsError> setShape(BodyId body, const ref Shape shape, bool updateMassProperties)`** gives a
  body another shape between steps, Jolt's `SetShape`: its position and rotation are kept, Jolt moving its centre of
  mass to the new shape's, and a body that moves is woken. With `updateMassProperties` a body that moves takes the new
  shape's mass and inertia, a `mass` it was given replaced, as Jolt does; without, it keeps its own. It refuses a shape
  with no mass for a body that moves whose mass is to be updated, as `MassRefused`, the body's own shape kept. A body
  the system does not hold is left alone. **`fn Optional<ShapeSubType> shapeSubType(BodyId body)`** reads what a
  body's shape is now, Jolt's `GetShape(body)->GetSubType()`: `None` for a body the system does not hold.
- **`setObjectLayer(BodyId body, uint32 objectLayer)`** moves a body to another object layer, Jolt's
  `SetObjectLayer`: from its next step it meets what that layer meets, sorted into that layer's tree. It panics on a
  layer the system does not hold, and leaves a body the system does not hold alone. **`objectLayer(body)`** reads it
  back: 4294967295, Jolt's invalid layer, for a body the system does not hold.

**Moving a body.** Each is a call of Jolt's `BodyInterface`, under its name, made between steps. A body the system
does not hold is left alone, as Jolt leaves it, but by `moveKinematic`.

| | |
|---|---|
| `moveKinematic(body, targetPosition, targetRotation, deltaTime)` | gives a body that moves the velocities that take it to the target in `deltaTime` seconds, Jolt's `MoveKinematic`: the next step of that length moves it there, pushing what is in its way, and it goes on at them until moved again, so a program moves a kinematic body each step, to where it stands if it is to stand still. It panics on a static body, a body the system does not hold, or a time not above 0 or not finite: Jolt would read a static body's missing motion, and divide by the time |
| `setPositionAndRotation(body, position, rotation)` | puts it there at once, meeting nothing between, and wakes a body that moves |
| `setLinearVelocity(body, velocity)`, `setAngularVelocity(body, velocity)` | sets one, the other left; Jolt leaves a static body still and moves a kinematic one by its velocity. A velocity not zero wakes the body |
| `addForce(body, force)`, `addTorque(body, torque)` | in N and N·m, spread over the next step and spent by it, each added to what was added before |
| `addImpulse(body, impulse)`, `addAngularImpulse(body, angularImpulse)` | in N·s and N·m·s, changing the velocities at once |
| `addForceAt(body, force, point)`, `addImpulseAt(body, impulse, point)` | at a point in world space: the push, and the turn it makes about the centre of mass |

**Jolt pushes only a dynamic body:** a force, a torque or an impulse on a kinematic or static body is ignored, as Jolt
ignores it, since a kinematic body moves only as it is told. Each push wakes the body it moves. A velocity set or
pushed is held to Jolt's caps, 500 m/s and 0.25π·60 rad/s, and a dynamic body's are damped each step by Jolt's 0.05 a
second (v × (1 − 0.05·Δt)) and held to them again; `moveKinematic`'s are neither, as Jolt computes them.

## Characters

A character is Jolt's `CharacterVirtual`: a shape the program moves by setting its velocity, which slides along what
it meets, walks up steps and stands on ground, and is not a body, so the simulation never moves it. The system owns its
characters as it owns its bodies, and hands out a `CharacterId` for each.

- **`fn CharacterId addCharacter(const ref Shape shape, CharacterVirtualSettings settings, F32Vec3 position, F32Quat
  rotation, uint32 objectLayer)`** makes one. It collides as `objectLayer` meets; a layer the system does not hold
  panics. Nothing else is refused. **`setCharacterObjectLayer(character, objectLayer)`** moves it to another, which its
  next update moves it as; its inner body, if it has one, is a body, moved by `setObjectLayer`.
- **`fn Result<CharacterId, PhysicsError> addCharacterWithInnerBody(…, const ref Shape innerBodyShape, uint32
  innerBodyLayer)`** makes one with an inner body (AGENTS.jolt.md § Decided, 6): a kinematic body in `innerBodyLayer`
  that the character carries with it, so rays, bodies and contacts see the character, while the character's own moves
  pass through it. It counts against the system's bodies, `BodyLimit` when there is no room, and nothing is kept.
  `characterInnerBody` answers its `BodyId`, invalid for a character without one.
- **`removeCharacter(CharacterId character)`** removes it and its inner body. `characterCount()` counts them.
- **Ids.** A system numbers its characters 1, 2… in the order made, and never gives a removed one's number again, so
  the same program gets the same ids on every run. `CharacterId` is `raw()`, `fromRaw(raw:)`, `invalid()`,
  `isValid()` and `equals(other:)`. An id the system does not hold panics.
- **`CharacterVirtualSettings.defaults()`** are Jolt's own, read from Jolt: up +Y, a supporting volume that takes every
  contact, a maximum slope of 50°, a mass of 70 kg pressed on what it stands on, a strength of 100 N to push bodies,
  a padding of 0.02 m, and Jolt's iteration counts and tolerances. Each field is public, under Jolt's name. A walker
  usually sets `shapeOffset`, its shape's centre above its feet, and a supporting volume that takes only the contacts
  of its lower half sphere, as Jolt's samples do.

**Moving one, each step, before the system's `step`**, as Jolt's samples do:
- **`setCharacterLinearVelocity`**, then **`updateCharacter(character, deltaTime)`**, Jolt's `Update`, which moves it
  by that velocity, colliding and sliding; or **`extendedUpdateCharacter(character, deltaTime, settings)`**, Jolt's
  `ExtendedUpdate`, which also walks it up a step in its way and sticks it to the floor when the ground falls away under
  it. `ExtendedUpdateSettings.defaults()` are Jolt's: 0.5 m down to the floor and 0.4 m up a step.
- **The velocity stays the program's.** An update moves the character and leaves its velocity as set, a wall or a
  landing included; gravity and stopping are the program's to apply. Only the extended update changes it, on ground too
  steep to stand on, where it first takes away what pushes into the slope. A character standing on a walkable slope
  creeps down it by whatever gravity the program gives it while it stands: Jolt's own samples give one step's worth,
  and a program that gives none holds still.
- **A character set somewhere else, a teleport, is then given `refreshCharacterContacts(character)`**, Jolt's
  `RefreshContacts`, as Jolt advises: it finds what the character touches and stands on where it now is, without moving
  it. An update starts from what the character stood on before it moved, so without one a character set in the air
  above a floor it stood on sticks back down to it at its next extended update, and one set onto a floor is in the air
  until then.
- **A character on ground the program moves is given `updateCharacterGroundVelocity(character)` after the step**,
  Jolt's `UpdateGroundVelocity`: it reads anew the velocity of the body it stands on, without looking for contacts, so
  `characterGroundVelocity` answers the ground as it moves now, and the program's next velocity for the character can
  start from it. Without it, the ground's velocity is as of the character's last update.

**Read back:** `characterPosition`, `characterRotation` and `characterLinearVelocity`, each with its setter;
`characterGroundState` (`OnGround`, `OnSteepGround`, `NotSupported`, `InAir`), `characterGroundPosition`,
`characterGroundNormal`, `characterGroundVelocity` and `characterGroundBody`, as of its last update; and
`characterContacts`, what it touched in its last update, in Jolt's order, which Jolt sorts: each a `CharacterContact`
naming the body or the character met, where, both normals, the distance and fraction, the body's motion type, and
whether the character collided with it.

**Characters meet each other** through Jolt's `CharacterVsCharacterCollisionSimple`, which checks each against every
other: its cost grows with the square of their number.

## Queries

A query asks what is in the way: a ray, or a shape swept along a path. It answers the closest body it meets, if any,
of those its `QueryFilter` takes, where the bodies are now. A character is met only through its inner body.

- **`fn Optional<RayHit> castRay(F32Vec3 origin, F32Vec3 direction, const ref QueryFilter filter)`**: a ray as long as
  `direction`, Jolt's `CastRay` with its default settings: a face is met only from its front, and a ray that starts
  inside a convex body meets it at once, at fraction 0.
- **`fn Optional<ShapeHit> castShape(const ref Shape shape, F32Vec3 position, F32Quat rotation, F32Vec3 direction, const ref
  QueryFilter filter)`**: `shape` placed at `position`, turned by `rotation`, swept along `direction`, Jolt's
  `CastShape` with its default settings, back faces ignored, but for one: a shape that starts inside a body answers
  fraction 0, the deepest point and its depth, so a program can push it out.
- **`RayHit`**: the `body` met and which `part` of it, the `fraction` of the way, the `point`, and the surface's `normal`
  there. `part` is an `Optional<uint32>`, the place, in the order they were added, of a part of the body's compound, looked
  for through any shape that moves, turns or scales another, the outer compound's when one holds another; none for a body
  whose shape is no compound, a compound of one part among them, which Jolt makes as that part's own shape.
  **`ShapeHit`**: the same, the point on the body where they touched and the normal there out of it, and
  `penetrationDepth`, 0 unless the shape started inside the body.

**`QueryFilter` says what a query meets, by object layer, in one of three ways** (AGENTS.jolt.md § Settled):

| | meets |
|---|---|
| `ctor asLayer(uint32 objectLayer)` | what a body of that layer collides with, by the system's layers: Jolt's default filters, as Unreal's trace channels. On a layer by sets, it meets a body only when the two meet both ways |
| `ctor ofLayers(LayerSet layers)` | the bodies of the layers in the set, whatever the system's layers say of them, as Unity's and Godot's layer masks: a ray may meet glass that nothing collides with |
| `ctor ofGroups(BitSet groups)` | the bodies whose layer's groups share one with `groups`, whatever its mask: the set form for layers by sets. The system finds those layers at each query from a list it keeps for each group, so a query costs the layers it answers, not every layer the system holds: 20,000 rays over one group took 9.7 to 10.7 ms from 2 to 8,192 layers, natively at `--release`, against 8.6 ms over a set of the same layer |
| `ignore(BodyId body)`, on any | never that body: a character's own inner body, a shooter's own weapon |

A `LayerSet` starts `empty()`, meeting nothing, and takes each layer by `include(objectLayer)`, in any order, once
however often. A layer the system does not have panics, at the query.

```kama fragment
QueryFilter aim = QueryFilter.asLayer(objectLayer: 1);
aim.ignore(body: system.characterInnerBody(character: player));
Optional<RayHit> hit = system.castRay(origin: eye, direction: F32Vec3.of(x: 0.0, y: 0.0, z: -100.0), filter: aim);
```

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
with a fixed scene, a floor, a pyramid of ten boxes, three spheres, a turned box and two characters walking into it,
one with an inner body, a kinematic paddle moved through the pyramid each step, a cube of density 3,000 whose
velocities are set, and a ball of a given mass pushed by an impulse at a point, forces, torques and angular impulses,
one sphere teleported, a static compound step with a compound L dropped onto it, and a cube given a compound's shape
mid-run, stepped 240 times at 60 Hz, whose hash of every body's position, rotation and velocities, every character's
state, and what 31 rays and two swept shapes then meet is recorded once and held on every leg and at
1, 4 and the default worker threads. A change to Jolt, joltc, the configuration or the scene re-records it, with its reason.

Jolt's own conditions hold for a program: the same calls in the same order; and what Jolt answers in no fixed order
(broad-phase query results, contact callbacks, its list of active bodies) sorted before it decides anything.

**A program's own arithmetic must give the same bits too:** kama's `reproducible-float`, declared in the program's
manifest, as the tests program declares it. Without it, `sin`, `cos` and the rest of `std::math`'s functions that
are not correctly rounded are each platform's own, and an arm64 release build may fuse a multiply and an add, so a
value the program computes and hands Jolt, such as a rotation from an angle or a target along a path, can differ in
its last bit between targets, and the simulation with it. The package does not declare it: its own code does no
arithmetic that reaches Jolt, and the key applies to the whole program.

## What is built in

Jolt Physics v5.6.0 and joltc `886e088`, vendored by `tools/vendor-jolt.sh` and compiled by kama from source on every
target (`third_party/VENDORED.md`):
- Jolt's 130 sources that its CMake compiles with cross-platform determinism on, single precision, 32-bit object
  layers, and no asserts, profiler, debug renderer, `ObjectStream`, GPU compute or floating-point exceptions;
- each platform's vector unit, as Jolt's CMake builds it: AVX2, BMI, POPCNT, LZCNT and F16C on x86-64, so a program
  needs an x86-64 processor with AVX2; SIMD128 on wasm; NEON on arm64;
- `-ffp-contract=off` and the defines in kama.json's `cxxflags`, which reach every C++ file of a program;
- a seam (`csrc/seam/`) that fails the build if any of this is lost, and answers what joltc lacks: the job system's
  concurrency, Jolt's ceilings, Jolt's own defaults for a character and its extended update, a character made from
  settings kama cannot name whole, their `base` member being a kama keyword, and a ray and a swept shape whose filters
  it makes for each call, since joltc's casts take filters as callbacks set for the whole process.

**Its frames.** Jolt's step and its deepest queries keep fixed arrays on the stack, so they never allocate, and some
frames pass 32 KiB: 27 on wasm in debug and 4 in release, and 14 and 7 natively on Windows x86-64 (measured 2026-12-07
with `-Wframe-larger-than=32768` as a warning, kama 0.9.1073; emcc 7.0.3 on wasm, clang 23.1.3 natively). The largest is
`PhysicsSystem::ProcessBodyPair`'s, run for each pair of bodies that may touch: 72,448 B on wasm in debug and 68,912 B
in release. The suites run the step and every query on kama's 256 KiB web stack, debug and release. A program that
holds its frames to a guard leaves C++ out of it with `-Wno-frame-larger-than` in its `cxxflags`, which reach C++ files
alone.

## Errors

`PhysicsError` is `@nonExhaustive`, so a program's `match` keeps a `case _:` and a kind added later breaks nothing:
`SettingsRefused`, `ShapeFailed`, `BodyLimit` and `MassRefused`, each with its `message()`.

## Notices

A program built on it carries Jolt's and joltc's MIT notices ([THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md)).
