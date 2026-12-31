// @kama/jolt's own C++ seam beside joltc. Two jobs.
//
// 1. PIN THE CONFIGURATION (AGENTS.jolt.md § Decided, 5). Jolt's behaviour, and its cross-platform determinism, rests on
//    defines and instruction sets that kama.json's `cxxflags` give every C++ file of a program. A build that loses one
//    fails here, naming it, rather than building a Jolt that steps differently. Its static_asserts pin what
//    jolt::native and `StepReport` assume of joltc's types and values.
// 2. WHAT JOLTC LACKS (§ Decided, 2), each reported upstream: the job system's concurrency, and Jolt's ceilings on a
//    system's capacities; Jolt's own defaults for a character and its extended update, which joltc's
//    JPH_CharacterVirtualSettings_Init reads only by making an EmptyShape it never frees; a character made from its
//    settings in two halves, since kama cannot name their `base` member, `base` being a kama keyword; a ray and a
//    shape cast whose filters are made per call, since joltc's casts take its filters as process-wide callbacks; a
//    body's mass given alone, its inertia scaled to it; and a system's object layers in a table that grows between
//    steps, which joltc's tables, sized once, cannot.

#include <Jolt/Jolt.h>
#include <Jolt/Core/JobSystem.h>
#include <Jolt/Physics/EPhysicsUpdateError.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/Physics/Character/CharacterVirtual.h>
#include <Jolt/Physics/Collision/RayCast.h>
#include <Jolt/Physics/Collision/ShapeCast.h>
#include <Jolt/Physics/Collision/CastResult.h>
#include <Jolt/Physics/Collision/CollisionCollectorImpl.h>
#include <Jolt/Physics/Collision/NarrowPhaseQuery.h>
#include <Jolt/Physics/Collision/Shape/CompoundShape.h>
#include <Jolt/Physics/Collision/Shape/DecoratedShape.h>
#include <Jolt/Physics/Collision/BroadPhase/BroadPhaseLayer.h>
#include <Jolt/Physics/Collision/ObjectLayer.h>
#include <Jolt/Physics/Body/BodyFilter.h>
#include <Jolt/Physics/Body/BodyLock.h>
#include <Jolt/Physics/Body/BodyLockInterface.h>
#include <algorithm>
#include <memory>
#include <utility>
#include <vector>
#include "jolt_seam.h"

#ifndef JPH_CROSS_PLATFORM_DETERMINISTIC
#error "@kama/jolt builds Jolt cross-platform deterministic: kama.json's cxxflags lost -DJPH_CROSS_PLATFORM_DETERMINISTIC"
#endif
#if !defined(JPH_OBJECT_LAYER_BITS) || JPH_OBJECT_LAYER_BITS != 32
#error "joltc binds 32-bit object layers: kama.json's cxxflags lost -DJPH_OBJECT_LAYER_BITS=32"
#endif
#ifdef JPH_DEBUG
#error "Jolt's debug mode is on, so a debug build would compile a Jolt unlike a release build's: kama.json's cxxflags lost -DJPH_NO_DEBUG"
#endif
#ifdef JPH_ENABLE_ASSERTS
#error "Jolt's asserts are on, which @kama/jolt builds without"
#endif
#ifdef JPH_USE_FMADD
#error "Jolt uses fused multiply-add, which cross-platform determinism forbids"
#endif
#ifdef JPH_DOUBLE_PRECISION
#error "@kama/jolt builds Jolt in single precision, as its kama binding spells every position"
#endif
#if defined(JPH_DEBUG_RENDERER) || defined(JPH_PROFILE_ENABLED) || defined(JPH_FLOATING_POINT_EXCEPTIONS_ENABLED)
#error "Jolt's debug renderer, profiler or floating-point exceptions are on, which @kama/jolt builds without"
#endif
#if defined(JPH_CPU_X86) && JPH_CPU_ARCH_BITS == 64 && !defined(JPH_USE_AVX2)
#error "@kama/jolt builds Jolt with AVX2 on x86-64: kama.json's cxxflags lost -mavx2"
#endif
#if defined(JPH_CPU_WASM) && !defined(JPH_USE_SSE4_2)
#error "@kama/jolt builds Jolt with SIMD128 on wasm, through Jolt's SSE 4.2 path: kama.json's cxxflags lost -msimd128 -msse4.2"
#endif

static_assert(sizeof(JPH_Vec3) == 3 * sizeof(float), "jolt::native binds JPH_Vec3 as three float32");
static_assert(sizeof(JPH_Quat) == 4 * sizeof(float), "jolt::native binds JPH_Quat as four float32");
static_assert(sizeof(JPH_BodyID) == 4 && sizeof(JPH_ObjectLayer) == 4 && sizeof(JPH_BroadPhaseLayer) == 1,
              "jolt::native binds a body id and an object layer as uint32, a broad-phase layer as uint8");
// joltc's step error is Jolt's own, cast; `StepReport.of` (src/jolt.kama) reads its bits as 1, 2 and 4.
static_assert(JPH_PhysicsUpdateError_ManifoldCacheFull == int(JPH::EPhysicsUpdateError::ManifoldCacheFull)
              && JPH_PhysicsUpdateError_ManifoldCacheFull == 1, "StepReport.of reads the manifold cache's bit as 1");
static_assert(JPH_PhysicsUpdateError_BodyPairCacheFull == int(JPH::EPhysicsUpdateError::BodyPairCacheFull)
              && JPH_PhysicsUpdateError_BodyPairCacheFull == 2, "StepReport.of reads the body pair cache's bit as 2");
static_assert(JPH_PhysicsUpdateError_ContactConstraintsFull == int(JPH::EPhysicsUpdateError::ContactConstraintsFull)
              && JPH_PhysicsUpdateError_ContactConstraintsFull == 4, "StepReport.of reads the contact constraints' bit as 4");

extern "C" int jolt_seam_concurrency(const JPH_JobSystem* jobSystem)
{
	return reinterpret_cast<const JPH::JobSystem*>(jobSystem)->GetMaxConcurrency();
}

extern "C" uint32_t jolt_seam_max_bodies(void) { return JPH::PhysicsSystem::cMaxBodiesLimit; }
extern "C" uint32_t jolt_seam_max_body_pairs(void) { return JPH::PhysicsSystem::cMaxBodyPairsLimit; }
extern "C" uint32_t jolt_seam_max_contact_constraints(void) { return JPH::PhysicsSystem::cMaxContactConstraintsLimit; }

static JPH_Vec3 jolt_seam_vec3(JPH::Vec3Arg v) { return JPH_Vec3 { v.GetX(), v.GetY(), v.GetZ() }; }

extern "C" void jolt_seam_character_virtual_defaults(JPH_CharacterBaseSettings* base, JPH_CharacterVirtualSettings* settings)
{
	// Made only to be read. Its constructor draws a number from Jolt's process-wide character counter, which nothing in
	// the package reads: a system numbers its own characters.
	const JPH::CharacterVirtualSettings jolt;
	*base = JPH_CharacterBaseSettings {};
	base->up = jolt_seam_vec3(jolt.mUp);
	base->supportingVolume.normal = jolt_seam_vec3(jolt.mSupportingVolume.GetNormal());
	base->supportingVolume.distance = jolt.mSupportingVolume.GetConstant();
	base->maxSlopeAngle = jolt.mMaxSlopeAngle;
	base->enhancedInternalEdgeRemoval = jolt.mEnhancedInternalEdgeRemoval;
	base->shape = nullptr;
	*settings = JPH_CharacterVirtualSettings {};
	settings->ID = 0;
	settings->mass = jolt.mMass;
	settings->maxStrength = jolt.mMaxStrength;
	settings->shapeOffset = jolt_seam_vec3(jolt.mShapeOffset);
	settings->backFaceMode = static_cast<JPH_BackFaceMode>(jolt.mBackFaceMode);
	settings->predictiveContactDistance = jolt.mPredictiveContactDistance;
	settings->maxCollisionIterations = jolt.mMaxCollisionIterations;
	settings->maxConstraintIterations = jolt.mMaxConstraintIterations;
	settings->minTimeRemaining = jolt.mMinTimeRemaining;
	settings->collisionTolerance = jolt.mCollisionTolerance;
	settings->characterPadding = jolt.mCharacterPadding;
	settings->maxNumHits = jolt.mMaxNumHits;
	settings->hitReductionCosMaxAngle = jolt.mHitReductionCosMaxAngle;
	settings->penetrationRecoverySpeed = jolt.mPenetrationRecoverySpeed;
	settings->innerBodyShape = nullptr;
	settings->innerBodyIDOverride = 0;
	settings->innerBodyLayer = jolt.mInnerBodyLayer;
}

// The values kama reads back as its own enum's, by name.
static_assert(JPH_BackFaceMode_IgnoreBackFaces == int(JPH::EBackFaceMode::IgnoreBackFaces)
              && JPH_BackFaceMode_CollideWithBackFaces == int(JPH::EBackFaceMode::CollideWithBackFaces),
              "joltc's back-face modes are Jolt's");

extern "C" JPH_CharacterVirtual* jolt_seam_character_virtual_create(const JPH_CharacterBaseSettings* base,
	const JPH_CharacterVirtualSettings* settings, const JPH_RVec3* position, const JPH_Quat* rotation, uint64_t userData,
	JPH_PhysicsSystem* system)
{
	JPH_CharacterVirtualSettings whole = *settings;
	whole.base = *base;
	return JPH_CharacterVirtual_Create(&whole, position, rotation, userData, system);
}

// ---- object layers -------------------------------------------------------------------------------------------------

namespace {

// Every object layer of one system (AGENTS.jolt.md § Decided, 7 and 8): the tree each is sorted into, which two meet,
// and which trees each meets. Layers are only added, between steps, so a step's threads only read it.
class LayerTable
{
public:
	explicit LayerTable(uint32_t trees) : mTrees(trees) {}

	uint32_t Trees() const { return mTrees; }
	uint32_t Count() const { return static_cast<uint32_t>(mTree.size()); }
	uint8_t TreeOf(uint32_t layer) const { return mTree[layer]; }

	bool Collides(uint32_t a, uint32_t b) const
	{
		const uint64_t bit = Bit(a, b);
		return ((mPairs[bit >> 3] >> (bit & 7)) & 1) != 0;
	}

	bool MeetsTree(uint32_t layer, uint8_t tree) const
	{
		return ((mTreesMet[layer].bits[tree >> 6] >> (tree & 63)) & 1) != 0;
	}

	// A new layer, in `tree`, meeting the `count` layers in `meets` and itself if `meetsItself`: its id, the next.
	uint32_t Add(uint8_t tree, const uint32_t* meets, uint32_t count, bool meetsItself)
	{
		const uint32_t id = Count();
		mTree.push_back(tree);
		mTreesMet.push_back(TreeBits {});
		mPairs.resize(static_cast<size_t>((Bit(id, id) + 8) / 8), 0);
		for (uint32_t i = 0; i < count; ++i) Meet(id, meets[i]);
		if (meetsItself) Meet(id, id);
		return id;
	}

private:
	struct TreeBits { uint64_t bits[4] = {}; };

	// The lower half of the pair matrix, as Jolt's `ObjectLayerPairFilterTable` keeps it: row `b` starts at bit
	// b * (b + 1) / 2, so a new layer's row goes after every earlier one and no bit moves as the table grows.
	static uint64_t Bit(uint32_t a, uint32_t b)
	{
		if (a > b) std::swap(a, b);
		return uint64_t(b) * (uint64_t(b) + 1) / 2 + a;
	}

	void Meet(uint32_t a, uint32_t b)
	{
		const uint64_t bit = Bit(a, b);
		mPairs[bit >> 3] = static_cast<uint8_t>(mPairs[bit >> 3] | (1u << (bit & 7)));
		MeetTree(a, mTree[b]);
		MeetTree(b, mTree[a]);
	}

	void MeetTree(uint32_t layer, uint8_t tree) { mTreesMet[layer].bits[tree >> 6] |= uint64_t(1) << (tree & 63); }

	uint32_t mTrees;
	std::vector<uint8_t> mTree;
	std::vector<uint8_t> mPairs;
	std::vector<TreeBits> mTreesMet;
};

// Jolt's three questions of a system's layers, each answered from the one table. Jolt keeps each for the system's life
// and joltc deletes each with the system, so each holds the table it reads.
class TableTrees final : public JPH::BroadPhaseLayerInterface
{
public:
	explicit TableTrees(std::shared_ptr<const LayerTable> table) : mTable(std::move(table)) {}
	JPH::uint GetNumBroadPhaseLayers() const override { return mTable->Trees(); }
	JPH::BroadPhaseLayer GetBroadPhaseLayer(JPH::ObjectLayer inLayer) const override
	{
		return JPH::BroadPhaseLayer(mTable->TreeOf(inLayer));
	}
#if defined(JPH_EXTERNAL_PROFILE) || defined(JPH_PROFILE_ENABLED)
	const char* GetBroadPhaseLayerName(JPH::BroadPhaseLayer) const override { return "tree"; }
#endif

private:
	std::shared_ptr<const LayerTable> mTable;
};

class TablePairs final : public JPH::ObjectLayerPairFilter
{
public:
	explicit TablePairs(std::shared_ptr<const LayerTable> table) : mTable(std::move(table)) {}
	bool ShouldCollide(JPH::ObjectLayer inLayer1, JPH::ObjectLayer inLayer2) const override
	{
		return mTable->Collides(inLayer1, inLayer2);
	}

private:
	std::shared_ptr<const LayerTable> mTable;
};

class TableLayerVsTree final : public JPH::ObjectVsBroadPhaseLayerFilter
{
public:
	explicit TableLayerVsTree(std::shared_ptr<const LayerTable> table) : mTable(std::move(table)) {}
	bool ShouldCollide(JPH::ObjectLayer inLayer1, JPH::BroadPhaseLayer inLayer2) const override
	{
		return mTable->MeetsTree(inLayer1, static_cast<JPH::BroadPhaseLayer::Type>(inLayer2));
	}

private:
	std::shared_ptr<const LayerTable> mTable;
};

} // namespace

struct jolt_seam_layers
{
	std::shared_ptr<LayerTable> table;
	JPH::BroadPhaseLayerInterface* trees;
	JPH::ObjectLayerPairFilter* pairs;
	JPH::ObjectVsBroadPhaseLayerFilter* layerVsTree;
	bool handedOver;
};

extern "C" jolt_seam_layers* jolt_seam_layers_create(uint32_t trees)
{
	auto table = std::make_shared<LayerTable>(trees);
	return new jolt_seam_layers { table, new TableTrees(table), new TablePairs(table), new TableLayerVsTree(table), false };
}

extern "C" void jolt_seam_layers_destroy(jolt_seam_layers* layers)
{
	if (!layers->handedOver) {
		delete layers->trees;
		delete layers->pairs;
		delete layers->layerVsTree;
	}
	delete layers;
}

extern "C" JPH_BroadPhaseLayerInterface* jolt_seam_layers_trees(const jolt_seam_layers* layers)
{
	return reinterpret_cast<JPH_BroadPhaseLayerInterface*>(layers->trees);
}

extern "C" JPH_ObjectLayerPairFilter* jolt_seam_layers_pairs(const jolt_seam_layers* layers)
{
	return reinterpret_cast<JPH_ObjectLayerPairFilter*>(layers->pairs);
}

extern "C" JPH_ObjectVsBroadPhaseLayerFilter* jolt_seam_layers_layer_vs_tree(const jolt_seam_layers* layers)
{
	return reinterpret_cast<JPH_ObjectVsBroadPhaseLayerFilter*>(layers->layerVsTree);
}

extern "C" void jolt_seam_layers_hand_over(jolt_seam_layers* layers) { layers->handedOver = true; }

extern "C" uint32_t jolt_seam_layers_add(jolt_seam_layers* layers, uint8_t tree, const uint32_t* meets, uint32_t count,
	bool meetsItself)
{
	return layers->table->Add(tree, meets, count, meetsItself);
}

extern "C" bool jolt_seam_layers_collides(const jolt_seam_layers* layers, uint32_t a, uint32_t b)
{
	return layers->table->Collides(a, b);
}

extern "C" uint32_t jolt_seam_layers_tree(const jolt_seam_layers* layers, uint32_t layer)
{
	return layers->table->TreeOf(layer);
}

// ---- queries -------------------------------------------------------------------------------------------------------

namespace {

// The object layers of a set, sorted as kama's `LayerSet` keeps them.
class LayerSetFilter final : public JPH::ObjectLayerFilter
{
public:
	LayerSetFilter(const uint32_t* layers, uint32_t count) : mLayers(layers), mCount(count) {}
	bool ShouldCollide(JPH::ObjectLayer inLayer) const override
	{
		return std::binary_search(mLayers, mLayers + mCount, inLayer);
	}

private:
	const uint32_t* mLayers;
	uint32_t mCount;
};

// The broad-phase layers the set's object layers are sorted into, by the system's own table, so a query walks only
// their trees.
class BroadPhaseSetFilter final : public JPH::BroadPhaseLayerFilter
{
public:
	BroadPhaseSetFilter(const JPH::BroadPhaseLayerInterface& table, const uint32_t* layers, uint32_t count)
	{
		for (uint32_t i = 0; i < count; ++i) {
			mTrees[static_cast<JPH::BroadPhaseLayer::Type>(table.GetBroadPhaseLayer(layers[i]))] = true;
		}
	}
	bool ShouldCollide(JPH::BroadPhaseLayer inLayer) const override
	{
		return mTrees[static_cast<JPH::BroadPhaseLayer::Type>(inLayer)];
	}

private:
	bool mTrees[256] = {};
};

static_assert(sizeof(JPH::BroadPhaseLayer::Type) == 1, "BroadPhaseSetFilter keeps one flag for each of 256 trees");

class IgnoredBodies final : public JPH::BodyFilter
{
public:
	IgnoredBodies(const uint32_t* bodies, uint32_t count) : mBodies(bodies), mCount(count) {}
	bool ShouldCollide(const JPH::BodyID& inBodyID) const override
	{
		return std::find(mBodies, mBodies + mCount, inBodyID.GetIndexAndSequenceNumber()) == mBodies + mCount;
	}

private:
	const uint32_t* mBodies;
	uint32_t mCount;
};

// Runs `query` with the filters `filter` asks for: as a layer, Jolt's own defaults over the system's tables (what
// `PhysicsSystem::GetDefaultLayerFilter` and `GetDefaultBroadPhaseLayerFilter` make, which joltc's wrapper hides).
template <class Query>
bool with_filters(const JPH_BroadPhaseLayerInterface* broadPhaseLayers, const JPH_ObjectLayerPairFilter* objectLayerPairs,
	const JPH_ObjectVsBroadPhaseLayerFilter* objectVsBroadPhase, const jolt_seam_filter* filter, Query query)
{
	const IgnoredBodies bodies(filter->ignored, filter->ignoredCount);
	if (filter->asLayer) {
		const JPH::DefaultBroadPhaseLayerFilter trees(
			*reinterpret_cast<const JPH::ObjectVsBroadPhaseLayerFilter*>(objectVsBroadPhase), filter->layer);
		const JPH::DefaultObjectLayerFilter layers(*reinterpret_cast<const JPH::ObjectLayerPairFilter*>(objectLayerPairs),
			filter->layer);
		return query(trees, layers, bodies);
	}
	const BroadPhaseSetFilter trees(*reinterpret_cast<const JPH::BroadPhaseLayerInterface*>(broadPhaseLayers),
		filter->layers, filter->layerCount);
	const LayerSetFilter layers(filter->layers, filter->layerCount);
	return query(trees, layers, bodies);
}

const JPH::NarrowPhaseQuery& narrow_phase(const JPH_PhysicsSystem* system)
{
	return *reinterpret_cast<const JPH::NarrowPhaseQuery*>(JPH_PhysicsSystem_GetNarrowPhaseQuery(system));
}

JPH::Vec3 jolt_vec3(const JPH_Vec3* v) { return JPH::Vec3(v->x, v->y, v->z); }

// The part of `shape`'s compound that `sub`, a hit's, is in: a shape that moves, turns or scales another adds nothing to
// a sub shape's id, so it is looked through.
uint32_t part_of(const JPH::Shape* shape, JPH::SubShapeID sub)
{
	while (shape->GetType() == JPH::EShapeType::Decorated) shape = static_cast<const JPH::DecoratedShape*>(shape)->GetInnerShape();
	if (shape->GetType() != JPH::EShapeType::Compound) return JOLT_SEAM_NO_PART;
	JPH::SubShapeID rest;
	return static_cast<const JPH::CompoundShape*>(shape)->GetSubShapeIndexFromID(sub, rest);
}

} // namespace

extern "C" bool jolt_seam_cast_ray(const JPH_PhysicsSystem* system, const JPH_BroadPhaseLayerInterface* broadPhaseLayers,
	const JPH_ObjectLayerPairFilter* objectLayerPairs, const JPH_ObjectVsBroadPhaseLayerFilter* objectVsBroadPhase,
	const jolt_seam_filter* filter, const JPH_Vec3* origin, const JPH_Vec3* direction, jolt_seam_hit* hit)
{
	const JPH::RRayCast ray { JPH::RVec3(jolt_vec3(origin)), jolt_vec3(direction) };
	JPH::ClosestHitCollisionCollector<JPH::CastRayCollector> closest;
	const bool met = with_filters(broadPhaseLayers, objectLayerPairs, objectVsBroadPhase, filter,
		[&](const JPH::BroadPhaseLayerFilter& trees, const JPH::ObjectLayerFilter& layers, const JPH::BodyFilter& bodies) {
			narrow_phase(system).CastRay(ray, JPH::RayCastSettings(), closest, trees, layers, bodies);
			return closest.HadHit();
		});
	if (!met) return false;
	const JPH::RayCastResult& r = closest.mHit;
	const JPH::RVec3 point = ray.GetPointOnRay(r.mFraction);
	JPH::Vec3 normal = JPH::Vec3::sZero();
	// The lock is the system's locking one, as the narrow phase is: queries run on the thread that owns the system,
	// never during a step.
	const JPH::BodyLockInterfaceLocking& locks =
		*reinterpret_cast<const JPH::BodyLockInterfaceLocking*>(JPH_PhysicsSystem_GetBodyLockInterface(system));
	JPH::BodyLockRead lock(locks, r.mBodyID);
	hit->part = JOLT_SEAM_NO_PART;
	if (lock.Succeeded()) {
		normal = lock.GetBody().GetWorldSpaceSurfaceNormal(r.mSubShapeID2, point);
		hit->part = part_of(lock.GetBody().GetShape(), r.mSubShapeID2);
	}
	hit->body = r.mBodyID.GetIndexAndSequenceNumber();
	hit->fraction = r.mFraction;
	hit->point = jolt_seam_vec3(JPH::Vec3(point));
	hit->normal = jolt_seam_vec3(normal);
	hit->penetrationDepth = 0.0f;
	return true;
}

extern "C" bool jolt_seam_cast_shape(const JPH_PhysicsSystem* system, const JPH_BroadPhaseLayerInterface* broadPhaseLayers,
	const JPH_ObjectLayerPairFilter* objectLayerPairs, const JPH_ObjectVsBroadPhaseLayerFilter* objectVsBroadPhase,
	const jolt_seam_filter* filter, const JPH_Shape* shape, const JPH_Vec3* position, const JPH_Quat* rotation,
	const JPH_Vec3* direction, jolt_seam_hit* hit)
{
	const JPH::RVec3 at(jolt_vec3(position));
	const JPH::Quat turn(rotation->x, rotation->y, rotation->z, rotation->w);
	const JPH::RShapeCast sweep = JPH::RShapeCast::sFromWorldTransform(reinterpret_cast<const JPH::Shape*>(shape),
		JPH::Vec3::sOne(), JPH::RMat44::sRotationTranslation(turn, at), jolt_vec3(direction));
	JPH::ShapeCastSettings settings;
	settings.mReturnDeepestPoint = true;
	JPH::ClosestHitCollisionCollector<JPH::CastShapeCollector> closest;
	const bool met = with_filters(broadPhaseLayers, objectLayerPairs, objectVsBroadPhase, filter,
		[&](const JPH::BroadPhaseLayerFilter& trees, const JPH::ObjectLayerFilter& layers, const JPH::BodyFilter& bodies) {
			// The cast's points come back relative to `at`, its base offset, as Jolt advises for precision far from the origin.
			narrow_phase(system).CastShape(sweep, settings, at, closest, trees, layers, bodies);
			return closest.HadHit();
		});
	if (!met) return false;
	const JPH::ShapeCastResult& r = closest.mHit;
	const JPH::BodyLockInterfaceLocking& locks =
		*reinterpret_cast<const JPH::BodyLockInterfaceLocking*>(JPH_PhysicsSystem_GetBodyLockInterface(system));
	JPH::BodyLockRead lock(locks, r.mBodyID2);
	hit->body = r.mBodyID2.GetIndexAndSequenceNumber();
	hit->part = lock.Succeeded() ? part_of(lock.GetBody().GetShape(), r.mSubShapeID2) : JOLT_SEAM_NO_PART;
	hit->fraction = r.mFraction;
	hit->point = jolt_seam_vec3(JPH::Vec3(at + r.mContactPointOn2));
	hit->normal = jolt_seam_vec3(-r.mPenetrationAxis.NormalizedOr(JPH::Vec3::sZero()));
	hit->penetrationDepth = r.mPenetrationDepth;
	return true;
}

extern "C" void jolt_seam_extended_update_defaults(JPH_ExtendedUpdateSettings* settings)
{
	const JPH::CharacterVirtual::ExtendedUpdateSettings jolt;
	settings->stickToFloorStepDown = jolt_seam_vec3(jolt.mStickToFloorStepDown);
	settings->walkStairsStepUp = jolt_seam_vec3(jolt.mWalkStairsStepUp);
	settings->walkStairsMinStepForward = jolt.mWalkStairsMinStepForward;
	settings->walkStairsStepForwardTest = jolt.mWalkStairsStepForwardTest;
	settings->walkStairsCosAngleForwardContact = jolt.mWalkStairsCosAngleForwardContact;
	settings->walkStairsStepDownExtra = jolt_seam_vec3(jolt.mWalkStairsStepDownExtra);
}

extern "C" void jolt_seam_body_settings_mass(JPH_BodyCreationSettings* settings, float mass)
{
	JPH_MassProperties given = {};
	given.mass = mass;
	JPH_BodyCreationSettings_SetMassPropertiesOverride(settings, &given);
	JPH_BodyCreationSettings_SetOverrideMassProperties(settings, JPH_OverrideMassProperties_CalculateInertia);
}

extern "C" float jolt_seam_shape_mass(const JPH_Shape* shape)
{
	JPH_MassProperties properties = {};
	JPH_Shape_GetMassProperties(shape, &properties);
	return properties.mass;
}
