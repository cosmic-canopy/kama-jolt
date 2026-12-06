// @kama/jolt's own C++ seam beside joltc. Two jobs.
//
// 1. PIN THE CONFIGURATION (AGENTS.jolt.md § Decided, 5). Jolt's behaviour, and its cross-platform determinism, rests on
//    defines and instruction sets that kama.json's `cxxflags` give every C++ file of a program. A build that loses one
//    fails here, naming it, rather than building a Jolt that steps differently. Its static_asserts pin what
//    jolt::native and `StepReport` assume of joltc's types and values.
// 2. WHAT JOLTC LACKS (§ Decided, 2), each reported upstream: the job system's concurrency, and Jolt's ceilings on a
//    system's capacities.

#include <Jolt/Jolt.h>
#include <Jolt/Core/JobSystem.h>
#include <Jolt/Physics/EPhysicsUpdateError.h>
#include <Jolt/Physics/PhysicsSystem.h>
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
