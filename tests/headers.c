/* SPDX-License-Identifier: Apache-2.0 */
#include <tubular/tubular_config.h>
#include <tubular/core.h>
#include <tubular/core.h>

int main(void)
{
    return tubular_core_hash64(NULL, 0, 0) == UINT64_C(0xef46db3751d8e999) ? 0 : 1;
}
