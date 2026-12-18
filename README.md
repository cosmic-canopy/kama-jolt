# @kama/jolt

[Jolt Physics](https://github.com/jrouwe/JoltPhysics) for every [kama](https://kama-lang.org) target, natively and on
the web: rigid bodies, shapes, Jolt's character controller and queries, deterministic across platforms.
Jolt and its C API, [joltc](https://github.com/amerkoleci/joltc), are vendored and compiled by kama from source, with
no CMake, so there is nothing to install on any target.

**Status: a physics system, box, sphere and capsule shapes and compounds of them, bodies and how they move, characters,
rays and swept shapes, and stepping are built.** A fixed scene's result is the same bit for bit natively and on wasm, debug and release. Tested on Linux
x86-64, Windows x86-64 and macOS arm64, natively and on wasm under node. Needs **kama ≥ 0.9.1165**.
[SPEC.md](SPEC.md) is what is built, [ROADMAP.md](ROADMAP.md) what comes next.

## Using it

```json
"dependencies": { "@kama/jolt": { "version": "^0.1.1" } },
"debug": { "optimize": ["jolt"] }
```

```kama
import { core::println, std::math::F32Vec3, std::math::F32Quat, jolt::PhysicsSystem, jolt::PhysicsSettings,
         jolt::PhysicsError, jolt::Layers, jolt::Shape, jolt::BodyCreationSettings, jolt::MotionType, jolt::BodyId,
         jolt::StepReport };

fn uint8 main()
{
    // Jolt's own two layers: 0 for bodies that do not move, 1 for those that do.
    Layers layers = Layers.movingAndStatic();
    Result<PhysicsSystem, PhysicsError> made = PhysicsSystem.create(settings: PhysicsSettings.defaults(), layers: layers);
    PhysicsSystem system = match (give made) { case Ok(value: s): give s; case Err(error: e): { return 1; } };

    Result<Shape, PhysicsError> slab = Shape.box(halfExtent: F32Vec3.of(x: 20.0, y: 0.5, z: 20.0));
    Shape floorShape = match (give slab) { case Ok(value: s): give s; case Err(error: e): { return 1; } };
    Result<Shape, PhysicsError> sphere = Shape.sphere(radius: 0.5);
    Shape ball = match (give sphere) { case Ok(value: s): give s; case Err(error: e): { return 1; } };

    BodyCreationSettings floorAt = BodyCreationSettings.of(position: F32Vec3.of(x: 0.0, y: -0.5, z: 0.0),
        rotation: F32Quat.identity(), motionType: MotionType::Static, objectLayer: 0);
    BodyCreationSettings dropped = BodyCreationSettings.of(position: F32Vec3.of(x: 0.0, y: 10.0, z: 0.0),
        rotation: F32Quat.identity(), motionType: MotionType::Dynamic, objectLayer: 1);
    Result<BodyId, PhysicsError> floor = system.addBody(shape: floorShape, settings: floorAt);
    Result<BodyId, PhysicsError> added = system.addBody(shape: ball, settings: dropped);
    BodyId b = match (added) { case Ok(value: id): id; case Err(error: e): { return 1; } };

    for (int32 i = 0; i < 240; i = i + 1) {
        StepReport r = system.step(deltaTime: 1.0 / 60.0, collisionSteps: 1);
    }
    F32Vec3 p = system.position(body: b);
    println(s: "after 4 s the ball rests at y = ${p.y}");
    return 0;
}
```

Units are Jolt's: metres, seconds, kilograms and radians, +Y up. A `PhysicsSystem` owns every Jolt object in it, and a
program holds plain `BodyId`s. [SPEC.md](SPEC.md) has the whole API, and what each call refuses.

**Name `jolt` in your program's `debug.optimize`,** as above. A debug build compiles every package at `-O0`, and only
your program's manifest can raise one (kama's `docs/targets.md`). Jolt at `-O0` steps about three times slower: a
thousand boxes dropped onto a floor and stepped 600 times took 0.52 s against 0.17 s optimized (Windows, x86-64, every
core). Debugging info and kama's checks stay.

A program that reaches Jolt through another package, and so never imports `jolt` itself, names the package in
full, `"@kama/jolt"`: kama refuses `jolt` there as no module the program imports (0.9.1085).

**An x86-64 build needs AVX2**, as Jolt's own CMake builds by default.

Licensed under either of [MIT](LICENSE-MIT) or [Apache-2.0](LICENSE-APACHE), at your option. Jolt and joltc are MIT,
and their notices travel with every program built on this package ([THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md)).
