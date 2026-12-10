/* SPDX-License-Identifier: Apache-2.0 */
#include <tubular/core.h>

/* With streams and XXH3 disabled, upstream omits the headers that declare
 * MSVC's 64-bit rotate intrinsics. Keep those declarations explicit so C mode
 * cannot silently assume an int return type and truncate a hash. */
#if defined(_MSC_VER)
#include <intrin.h>
#endif

/* Compile the single-shot implementation privately; no vendor API, stateful
 * allocator, XXH3 SIMD dispatch, or vendor symbol escapes the core archive. */
#define XXH_INLINE_ALL
#define XXH_NO_STREAM
#define XXH_NO_XXH3
#include "xxhash.h"

uint64_t tubular_core_hash64(const void* data, size_t size, uint64_t seed)
{
    if (!data && size) return 0;
    return (uint64_t)XXH64(data ? data : "", size, (XXH64_hash_t)seed);
}
