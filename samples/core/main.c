/* SPDX-License-Identifier: Apache-2.0 */
#include <tubular/core.h>
#include <stdio.h>

/* Embedded asset inspection: deterministic IO + jobs + hash, no ambient files. */
static const unsigned char asset[] = "Tubular";
static TubularResult asset_size(void* user, uint64_t* out_size)
{
    (void)user;
    *out_size = sizeof(asset) - 1;
    return TUBULAR_OK;
}
static TubularResult asset_read(void* user, uint64_t offset, void* dst,
                                size_t size, size_t* out_read)
{
    size_t i = 0;
    unsigned char* bytes = (unsigned char*)dst;
    (void)user;
    while (i < size && offset < sizeof(asset) - 1) bytes[i++] = asset[offset++];
    *out_read = i;
    return TUBULAR_OK;
}
static void uppercase(uint32_t begin, uint32_t end, uint32_t thread, void* user)
{
    unsigned char* bytes = (unsigned char*)user;
    uint32_t i;
    (void)thread;
    for (i = begin; i < end; ++i)
        if (bytes[i] >= 'a' && bytes[i] <= 'z') bytes[i] -= 'a' - 'A';
}
int main(void)
{
    unsigned char buffer[sizeof(asset)] = {0};
    TubularIo io = {asset_size, asset_read, NULL};
    uint64_t size = 0;
    if (tubular_core_io_size(&io, &size) != TUBULAR_OK || size >= sizeof(buffer)) return 1;
    if (tubular_core_io_read_exact(&io, 0, buffer, (size_t)size) != TUBULAR_OK) return 1;
    if (tubular_core_parallel_for(NULL, (uint32_t)size, 2, uppercase, buffer) != TUBULAR_OK)
        return 1;
    printf("Tubular %s: %s (%lu bytes, XXH64 %016llx)\n", TUBULAR_VERSION,
           (const char*)buffer, (unsigned long)size,
           (unsigned long long)tubular_core_hash64(buffer, (size_t)size, 0));
    return 0;
}
