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

// Jolt's own defaults for `CharacterVirtual::ExtendedUpdate` (`CharacterVirtual::ExtendedUpdateSettings`), which joltc
// does not offer.
void jolt_seam_extended_update_defaults(JPH_ExtendedUpdateSettings* settings);

#ifdef __cplusplus
}
#endif

#endif
