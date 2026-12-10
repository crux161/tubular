/* SPDX-License-Identifier: Apache-2.0 */
#include <tubular/core.h>
#include <tubular/tubular_config.h>
#include <tubular/core.h>
#include <type_traits>

static_assert(std::is_standard_layout<TubularAllocator>::value, "C ABI allocator");
static_assert(std::is_standard_layout<TubularIo>::value, "C ABI IO");
static_assert(std::is_standard_layout<TubularJobs>::value, "C ABI jobs");
int main()
{
    return tubular_core_hash64(nullptr, 0, 0) == UINT64_C(0xef46db3751d8e999) ? 0 : 1;
}
