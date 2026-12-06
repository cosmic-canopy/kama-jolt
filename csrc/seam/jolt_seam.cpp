// @kama/jolt's own C++ seam beside joltc. Two jobs.
//
// 1. PIN THE CONFIGURATION (AGENTS.jolt.md § Decided, 5). Jolt's behaviour, and its cross-platform determinism, rests on
//    defines and instruction sets that kama.json's `cxxflags` give every C++ file of a program. A build that loses one
//    fails here, naming it, rather than building a Jolt that steps differently. Its static_asserts pin what
//    jolt::native and `StepReport` assume of joltc's types and values.
// 2. WHAT JOLTC LACKS (§ Decided, 2), each reported upstream: the job system's concurrency, and Jolt's ceilings on a
//    system's capacities; Jolt's own defaults for a character and its extended update, which joltc's
//    JPH_CharacterVirtualSettings_Init reads only by making an EmptyShape it never frees; and a character made from its
//    settings in two halves, since kama cannot name their `base` member, `base` being a kama keyword.

#include <Jolt/Jolt.h>
#include <Jolt/Core/JobSystem.h>
#include <Jolt/Physics/EPhysicsUpdateError.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/Physics/Character/CharacterVirtual.h>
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
