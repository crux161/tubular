# Project Tubular: Open-Source Middleware Suite Architecture

> *"RAD is great, but **Tubular** is open."*

**Prepared for:** SAGE & SAGE·Lab Engineering Teams  
**Status:** Architectural Proposal / RFC  
**Build Ecosystem:** CMake / Ninja + Declarative Module Manifests  

---

## 1. Executive Summary

**Tubular** is a modular, open-source middleware suite designed as a clean-room, patent-unencumbered alternative to commercial B2B game middleware (specifically RAD Game Tools' Bink, Oodle, and Telemetry). 

Rather than shipping as a monolithic SDK, Tubular wraps independent, best-in-class open-source components behind consistent C/C++ interfaces, coordinated by a lightweight **TOML-to-CMake/Ninja** manifest generator. Each subsystem can be adopted independently by SAGE or SAGE·Lab projects, or assembled into target-specific bundles (e.g., `client_full`, `headless_server`, `lab_sandbox`) with strict compile-time feature stripping.

### Suite Overview

| Tubular Module | Commercial Counterpart | Core Open-Source Stack | Primary Responsibility |
| :--- | :--- | :--- | :--- |
| **Tubular Video** | Bink Video / Bandivid | `dav1d`, `libwebm`, `pl_mpeg` | Low-latency, predictable CPU video decoding & GPU YUV upload |
| **Tubular Crunch** | Oodle Data / Network | `OpenZL`, `Zstd` / `LZ4` (fast-path) | Format-aware structured asset & QUIC/network compression |
| **Tubular Tex** | Oodle Texture | `bc7enc_rdo`, `KTX2` / `OpenZL` | RDO-optimized BC1–BC7 GPU block textures |
| **Tubular Pulse** | RAD Telemetry | `Tracy` + Custom Opt-In Sink | Local real-time profiling & transparent, inspectable diagnostics |
| **Tubular Forge** | Unreal Build Tool (UBT) | `module.toml` + CMake/Ninja Gen | Dependency resolution, feature gating, and target assembly |

---

## 2. Subsystem Architectures

### 2.1 Tubular Video (`tubular::video`)
Designed for predictable frame budgets, zero-stall streaming, and UI/VFX playback without heavy framework overhead.

* **High-Efficiency Path (`dav1d` + `libwebm`):**
  * Handles modern AV1 streams inside WebM containers using `dav1d`'s SIMD-accelerated, multi-threaded CPU decoding.
  * Ideal for full-screen cinematics, high-resolution lab visualizations, and bandwidth-constrained streaming.
* **Ultra-Lightweight Path (`pl_mpeg`):**
  * Single-header MPEG-1 decoder for zero-dependency fallback, loading screens, and low-overhead UI loops where decode latency and binary size outweigh compression ratio.
* **Alpha Channel Strategy:**
  * Supports transparency for UI/VFX overlays via either WebM `BlockAdditional` luma-only alpha tracks (decoded via a secondary `dav1d` context) or packed side-by-side RGB+Alpha frames split in-shader.
* **GPU Presentation:**
  * Decoders output planar YUV (`Y`, `U`, `V` textures) directly to staging buffers. Color-space conversion (YUV $\rightarrow$ RGB) executes in a lightweight fragment or compute shader to minimize CPU load and PCIe/unified memory bandwidth.

---

### 2.2 Tubular Crunch & Tex (`tubular::crunch`, `tubular::tex`)
A unified compression pipeline covering structured engine data, GPU textures, and network transport.

* **Structured Data (`OpenZL`):**
  * Leverages OpenZL's format-aware compression graphs trained on representative SAGE/SAGE·Lab asset corpora (e.g., vertex buffers, BVH trees, ECS snapshots, animation tracks).
  * A single runtime decoder handles all trained graphs, allowing asset pipelines to evolve without breaking engine compatibility.
* **BC1–BC7 GPU Textures (RDO + Lossless Layer):**
  * **Cook-Time (Lossy RDO):** Uses `bc7enc_rdo` to generate Rate-Distortion Optimized BC1–BC7 blocks, intentionally tuning block endpoints and indices to maximize downstream compressibility with minimal perceptual loss.
  * **Storage-Time (Lossless):** Packs the resulting `.ktx2`/`.dds` payloads into OpenZL streams—separating headers, mip chains, and block modes for maximum compression ratios.
* **Network Transport (QUIC & Real-Time Streams):**
  * **Chunk/Asset Streams:** Uses OpenZL trained graphs for high-ratio state transfers over QUIC streams.
  * **High-Frequency Datagrams:** Provides a selectable low-latency fast-path (`LZ4` or dictionary-trained `Zstd`) for tiny, latency-sensitive UDP/QUIC packets where per-packet framing overhead and encode CPU time are critical.

---

### 2.3 Tubular Pulse (`tubular::pulse`)
Separates **local engineering profiling** from **user-facing diagnostics** to guarantee transparency and privacy.

* **Local Performance Profiling (`Tracy`):**
  * Integrated as a compile-time toggle (`TUBULAR_ENABLE_PROFILER`).
  * Zero overhead when disabled; streams strictly over local loopback/LAN to the developer's Tracy viewer.
* **Transparent, Opt-In Diagnostics:**
  * Crash reports and performance snapshots are written to a local, human-readable ring buffer (JSON or inspectable CBOR schema).
  * Users can review the exact payload before explicitly consenting to transmit it.
  * No silent background beacons, no hardware fingerprinting, and a hard compile-time switch (`TUBULAR_STRIP_TELEMETRY_NET`) that removes all network sink code for air-gapped or privacy-strict SAGE·Lab builds.

---

## 3. Tubular Forge: Declarative Build & Feature Assembly

Rather than replacing CMake and Ninja, **Tubular Forge** sits as a thin, declarative layer on top of them—providing Unreal Build Tool-style module isolation and feature gating without C# bloat.

### How It Works
1. **Module Manifests (`module.toml`):** Every Tubular subsystem (and SAGE/SAGE·Lab game/app module) declares its public/private dependencies, feature flags, and platform constraints.
2. **Target Profiles (`targets/*.toml`):** Define what gets assembled into a specific build (e.g., forbidding `tubular::video` on `headless_server`).
3. **Generator Step:** A lightweight CLI tool (Python, Rust, or Go) validates the dependency graph, generates `tubular_config.h` feature macros, and emits clean `CMakeLists.txt` / `CMakePresets.json` files for Ninja to execute.

### Example Module Manifest (`modules/tubular_video/module.toml`)

```toml
[module]
name = "tubular_video"
type = "static_lib"
platforms = ["windows", "linux", "macos"]

[dependencies]
public = ["tubular_core"]
private = []

[features]
av1_webm = { default = true, deps = ["dav1d", "libwebm"], define = "TUBULAR_VIDEO_AV1=1" }
mpeg1_lite = { default = true, deps = ["pl_mpeg"], define = "TUBULAR_VIDEO_MPEG1=1" }
alpha_channel = { default = true, requires = ["av1_webm"], define = "TUBULAR_VIDEO_ALPHA=1" }
```

### Example Target Profile (`targets/sage_headless_server.toml`)

```toml
[target]
name = "sage_headless_server"
generator = "Ninja"

[modules]
include = ["tubular_core", "tubular_crunch", "tubular_pulse"]
forbid = ["tubular_video", "tubular_tex"]

[feature_overrides]
"tubular_pulse.network_sink" = false
"tubular_crunch.quic_fastpath" = true
```

---

## 4. Recommended Repository Layout

```text
tubular/
├── forge/                      # TOML manifest validator & CMake/Ninja generator
├── targets/                    # Build profiles (sage_client, sage_server, lab_tool)
├── modules/
│   ├── tubular_core/           # Allocators, logging, math, threading primitives
│   ├── tubular_video/          # dav1d + libwebm + pl_mpeg wrapper
│   ├── tubular_crunch/         # OpenZL + LZ4/Zstd QUIC fast-path
│   ├── tubular_tex/            # bc7enc_rdo cook tools + KTX2/OpenZL loader
│   └── tubular_pulse/          # Tracy integration + opt-in diagnostic ring buffer
├── third_party/                # Pinned submodules / FetchContent manifests
└── CMakeLists.txt              # Root entry point (invokes Forge or consumes generated graph)
```

---

## 5. Next Steps for SAGE & SAGE·Lab

1. **Prototype Tubular Forge:** Write a minimal Python/Rust script that parses two `module.toml` files and outputs a working `CMakeLists.txt` + `tubular_config.h` for Ninja.
2. **Benchmark OpenZL + `bc7enc_rdo`:** Run a sample of real SAGE textures and structured binary assets through `bc7enc_rdo` $\rightarrow$ `OpenZL` to establish baseline compression ratios and decode speeds.
3. **Define the Pulse Schema:** Draft the opt-in diagnostic JSON/CBOR schema with SAGE·Lab so privacy guarantees are locked in before any networking code is written.
4. **Stand Up Video Test Harness:** Build a minimal YUV-to-RGB shader testbed validating `dav1d` + `libwebm` alpha playback alongside `pl_mpeg` fallback.