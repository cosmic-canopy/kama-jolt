# @kama/jolt roadmap

**The order of work, and nothing else.** One row per item: what it is, and a link to its reasoning in
[ROADMAP_DETAIL.md](ROADMAP_DETAIL.md) or to the decision behind it in [AGENTS.jolt.md](AGENTS.jolt.md#decided).
What the package is, as each piece lands, is its `SPEC.md`, and the history is the git log.

> **Keep this file short.** `tools/check-roadmap.sh` holds the split, as `@kama/imagediff`'s and kama's guards do: a
> line ceiling, a ceiling per row, every detail section scheduled by a row, and every id valid.
>
> **`JOLT-<n>` is a permanent id, not a position.** It is assigned once, from the counter below, which the same edit
> bumps; it is never reused or renumbered, and a shipped row's id retires with it.

**Next id: JOLT-26**

**Several machines work this list,** as kama's and kyoten's (the owner, 2026-12-08: "claiming tasks before
pushing. We have been doing that on kama"). A row one of them is building starts with *Claimed: <machine>,
<date>*, pushed before the work starts; the others leave it alone, and the claim goes when the row ships or is
released.

**The order follows kyoten's first slice** (its `docs/FIRST-SLICE.md`, step 11): what its player needs first, then
what a level of records and glTF needs, then the rest as programs need it.

## NOW: kyoten's player

Built: Jolt and joltc vendored and built by kama on every target, a system, box, sphere and capsule shapes, static and
mutable compounds of them, a shape moved and turned, or scaled, the empty shape, bodies and a body's shape set anew,
a moving body's controls, the edges inside a body not caught on, object layers by group and mask, Jolt's `CharacterVirtual`, a ray and a swept shape, a step,
and the determinism hash held on every leg ([SPEC.md](SPEC.md)); 0.1.1 published with them (2026-12-22), 0.1.2 with the scaled shape (2026-12-27), 0.1.3 with the edges inside a body not caught on (2026-12-28), and 0.1.4 with the bits that number a shape's parts and sharp edges for a box and a hull (2026-12-30).

| id | item | why |
|---|---|---|
| JOLT-25 | *Claimed: Windows box, 2027-01-01, every `@kama` package at once.* **kama's `const` rules**: the pin past kama's KR-532, its retired names respelled, kyoten's KYR-107 | [kyoten's row](https://github.com/cosmic-canopy/kyoten/blob/main/docs/ROADMAP.md) |
| JOLT-3 | **The level's shapes**: cylinder, height field, and a mutable compound changed in place; the compound built (2026-12-18), and the convex hull and the triangle mesh (2026-12-19), and the scaled shape (2026-12-26), and the thin box (2026-12-29) | [detail](ROADMAP_DETAIL.md#shapes) |
| JOLT-24 | **0.1.5 published**, with the part of a body a query met (built 2026-12-31) | [CHANGELOG.md](CHANGELOG.md) |
| JOLT-14 | **A motion changed while the program runs**: Jolt's `SetMotionType`, on a body made able to | [detail](ROADMAP_DETAIL.md#motion-changed) |

## LATER: as programs need them

| id | item | why |
|---|---|---|
| JOLT-4 | **Contacts as events**, collected in a step and handed over sorted, since Jolt's listeners run on its jobs in no fixed order | [decided, 5](AGENTS.jolt.md#decided) |
| JOLT-5 | **Constraints**: fixed, hinge, slider, distance, point, cone and six degrees of freedom | [decided, 1](AGENTS.jolt.md#decided) |
| JOLT-6 | **A program's own job system** through joltc's callbacks, in place of Jolt's thread pool | [decided, 4](AGENTS.jolt.md#decided) |
| JOLT-7 | **Threads on the web**, with a threaded web build | [decided, 4](AGENTS.jolt.md#decided) |
| JOLT-12 | **Every hit, and overlaps**: all a ray or a swept shape meets, sorted by fraction then body, and the bodies a point or a shape is in | [settled](AGENTS.jolt.md#settled-while-building-under-the-decisions-above) |
| JOLT-15 | **Bodies added and removed in batches**: Jolt's batch add, prepared off the step's thread and cancellable, and its batch remove, for an area streamed in and out | [detail](ROADMAP_DETAIL.md#batches) |
| JOLT-11 | **Characters meeting in a crowd** through a hierarchical checker, in place of Jolt's brute-force simple one, whose cost grows with the square of their number | [settled](AGENTS.jolt.md#settled-while-building-under-the-decisions-above) |

## ALONGSIDE

| id | item | why |
|---|---|---|
| JOLT-9 | **The seam's pieces offered upstream** to joltc, each as it is added (the job system's concurrency so far) | [decided, 2](AGENTS.jolt.md#decided) |
