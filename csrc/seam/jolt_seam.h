// @kama/jolt's own C++ seam beside joltc: what joltc lacks (AGENTS.jolt.md § Decided, 2), each reported upstream.
#ifndef JOLT_SEAM_H
#define JOLT_SEAM_H

#include "joltc.h"

#ifdef __cplusplus
extern "C" {
#endif

// How many of a step's jobs run at once: the job system's worker threads and the calling thread (Jolt's
// JobSystem::GetMaxConcurrency). 1 where a program has no threads, as on the web.
int jolt_seam_concurrency(const JPH_JobSystem* jobSystem);

// Jolt's own ceilings on a physics system's capacities (PhysicsSystem::cMaxBodiesLimit, cMaxBodyPairsLimit and
// cMaxContactConstraintsLimit). The last two follow the size of Jolt's own structures, so they differ by platform.
uint32_t jolt_seam_max_bodies(void);
uint32_t jolt_seam_max_body_pairs(void);
uint32_t jolt_seam_max_contact_constraints(void);

// Jolt's own defaults for a `CharacterVirtual`, from a `JPH::CharacterVirtualSettings` made for the purpose, in joltc's
// two halves: the base settings and the rest. `shape` and `innerBodyShape` are left null and `ID` 0. joltc's own
// `JPH_CharacterVirtualSettings_Init` makes an `EmptyShape` for the base's shape on each call, which nothing frees.
void jolt_seam_character_virtual_defaults(JPH_CharacterBaseSettings* base, JPH_CharacterVirtualSettings* settings);

// joltc's `JPH_CharacterVirtual_Create`, its settings handed over in two halves and joined here: kama cannot name the
// `base` member, `base` being a kama keyword.
JPH_CharacterVirtual* jolt_seam_character_virtual_create(const JPH_CharacterBaseSettings* base,
	const JPH_CharacterVirtualSettings* settings, const JPH_RVec3* position, const JPH_Quat* rotation, uint64_t userData,
	JPH_PhysicsSystem* system);

// A body that moves given `mass` in kilograms, its shape's inertia scaled to it: Jolt's
// `EOverrideMassProperties::CalculateInertia`, which reads only the mass of the `MassProperties` it is handed, so the
// binding never spells joltc's `JPH_MassProperties` and its inertia matrix.
void jolt_seam_body_settings_mass(JPH_BodyCreationSettings* settings, float mass);

// A shape's mass in kilograms, Jolt's `Shape::GetMassProperties`, for the same reason: 0 for a compound of no part, which
// a body that moves cannot take (Jolt asserts "Invalid mass" in `MotionProperties::SetMassProperties`).
float jolt_seam_shape_mass(const JPH_Shape* shape);

// Jolt's own defaults for `CharacterVirtual::ExtendedUpdate` (`CharacterVirtual::ExtendedUpdateSettings`), which joltc
// does not offer.
void jolt_seam_extended_update_defaults(JPH_ExtendedUpdateSettings* settings);

// A system's object layers (AGENTS.jolt.md § Decided, 7 and 8): the seam's own table, which Jolt reads through three
// objects the system is made with in place of joltc's tables, and which grows between steps. Each layer has a tree, a
// broad-phase layer below `trees`, and the layers it meets, itself perhaps; a layer is never removed.
typedef struct jolt_seam_layers jolt_seam_layers;

// An empty table for a system of `trees` broad-phase layers, 1 to 254.
jolt_seam_layers* jolt_seam_layers_create(uint32_t trees);

// Frees the table's handle, and Jolt's three objects unless they were handed over to a system, which deletes them.
void jolt_seam_layers_destroy(jolt_seam_layers* layers);

// Jolt's three objects, for `JPH_PhysicsSystemSettings` and for a query's filters.
JPH_BroadPhaseLayerInterface* jolt_seam_layers_trees(const jolt_seam_layers* layers);
JPH_ObjectLayerPairFilter* jolt_seam_layers_pairs(const jolt_seam_layers* layers);
JPH_ObjectVsBroadPhaseLayerFilter* jolt_seam_layers_layer_vs_tree(const jolt_seam_layers* layers);

// Says the three were handed to `JPH_PhysicsSystem_Create`, which deletes them with the system.
void jolt_seam_layers_hand_over(jolt_seam_layers* layers);

// A new layer in `tree`, meeting the `count` layers in `meets`, each one the table holds, and itself if `meetsItself`:
// its id, the count of layers before it. Called between steps only.
uint32_t jolt_seam_layers_add(jolt_seam_layers* layers, uint8_t tree, const uint32_t* meets, uint32_t count,
	bool meetsItself);

// Whether layers `a` and `b` meet, and the tree a layer is sorted into, as Jolt reads them. Each a layer the table holds.
bool jolt_seam_layers_collides(const jolt_seam_layers* layers, uint32_t a, uint32_t b);
uint32_t jolt_seam_layers_tree(const jolt_seam_layers* layers, uint32_t layer);

// What a query meets. AS A LAYER (`asLayer`), what object layer `layer` collides with by the system's own tables, as
// Jolt's default filters for that layer answer; otherwise the object layers in `layers`, `layerCount` of them, sorted
// and each once. Either way, never a body in `ignored`. Only what is read during one call is borrowed.
typedef struct jolt_seam_filter {
	bool            asLayer;
	uint32_t        layer;
	const uint32_t* layers;
	uint32_t        layerCount;
	const uint32_t* ignored;
	uint32_t        ignoredCount;
} jolt_seam_filter;

// The closest hit of a query: the body, the fraction of the way it was met at, the point in world space, the surface's
// normal there (a shape cast's points out of the body met), and for a shape cast how deep it was in at the start.
// `part` is the place, in the order they were added, of the part of the body's compound it met, looked for through any
// shape that moves, turns or scales another, the outer compound's when one holds another: JOLT_SEAM_NO_PART for a body
// whose shape is no compound, one of a single part among them, which Jolt makes as that part's own shape.
#define JOLT_SEAM_NO_PART 0xffffffffu
typedef struct jolt_seam_hit {
	uint32_t body;
	uint32_t part;
	float    fraction;
	JPH_Vec3 point;
	JPH_Vec3 normal;
	float    penetrationDepth;
} jolt_seam_hit;

// A ray from `origin` along `direction`, as long as `direction`, through the system's narrow phase with Jolt's default
// `RayCastSettings` (back faces ignored, a convex body solid, so a ray starting inside one meets it at once): true and
// `*hit` filled when it meets a body. joltc's own cast takes process-wide callbacks for its filters, so the seam makes
// them. `broadPhaseLayers`, `objectLayerPairs` and `objectVsBroadPhase` are the tables the system was made with.
bool jolt_seam_cast_ray(const JPH_PhysicsSystem* system, const JPH_BroadPhaseLayerInterface* broadPhaseLayers,
	const JPH_ObjectLayerPairFilter* objectLayerPairs, const JPH_ObjectVsBroadPhaseLayerFilter* objectVsBroadPhase,
	const jolt_seam_filter* filter, const JPH_Vec3* origin, const JPH_Vec3* direction, jolt_seam_hit* hit);

// `shape` at `position`, turned by `rotation`, swept along `direction`, with Jolt's default `ShapeCastSettings` but for
// one: a shape that starts inside a body answers the deepest point and its depth (`mReturnDeepestPoint`).
bool jolt_seam_cast_shape(const JPH_PhysicsSystem* system, const JPH_BroadPhaseLayerInterface* broadPhaseLayers,
	const JPH_ObjectLayerPairFilter* objectLayerPairs, const JPH_ObjectVsBroadPhaseLayerFilter* objectVsBroadPhase,
	const jolt_seam_filter* filter, const JPH_Shape* shape, const JPH_Vec3* position, const JPH_Quat* rotation,
	const JPH_Vec3* direction, jolt_seam_hit* hit);

#ifdef __cplusplus
}
#endif

#endif
