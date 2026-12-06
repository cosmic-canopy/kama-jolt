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

#ifdef __cplusplus
}
#endif

#endif
