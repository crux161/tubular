/* SPDX-License-Identifier: Apache-2.0 */
#ifndef TUBULAR_CONFIG_H
#define TUBULAR_CONFIG_H

/* Standalone defaults. Forge may put a generated header earlier on the include
 * path. All runtime features remain off until a consumer explicitly opts in. */
#ifndef TUBULAR_ENABLE_PROFILER
#define TUBULAR_ENABLE_PROFILER 0
#endif
#ifndef TUBULAR_STRIP_TELEMETRY_NET
#define TUBULAR_STRIP_TELEMETRY_NET 1
#endif

#endif
