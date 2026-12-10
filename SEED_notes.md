1. Video (pl_mpeg + dav1d + libwebm vs. Bink 2)
No turnkey A/V stack: Bink isn't just a codec—it's a complete playback runtime with tightly coupled audio/video sync, async ring-buffered I/O, and predictable frame budgets. With dav1d and libwebm, you own the demuxer, thread pool, and clock synchronization.
CPU decode spikes (AV1): Standard AV1 encodes can cause frame-time spikes on heavy scenes or film-grain synthesis, whereas Bink 2 is specifically designed for flat, predictable CPU budgets.
Alpha channel friction: WebM/AV1 alpha requires a separate BlockAdditional track and a second decoder instance, complicating sync and memory layout.
pl_mpeg size/quality: MPEG-1 is tiny in code size, but produces large files with dated visual quality.
Mitigations:
Constrain your AV1 encode profile: Encode game assets with SVT-AV1 using --fast-decode (e.g., fast-decode=2 cuts decoding cycles by ~24%), disable film grain synthesis, and set tile columns to match your worker thread count.
Single-pass alpha: Pack RGB and Alpha side-by-side (or top-bottom) into a single standard YUV frame and split them in your YUV-to-RGB shader.
Audio-mastered frame queue: Drive video presentation from your audio engine's master clock using a lock-free ring buffer; drop or repeat video frames rather than stalling the render thread.
Scope pl_mpeg: Restrict it strictly to short UI loops, stylized/retro effects, or low-overhead fallback paths.
2. Compression (OpenZL vs. Oodle Data & Network)
High compression RAM & payload caps: OpenZL is not yet memory-optimized—compression can consume roughly 10x the payload size in RAM, payloads over 500 MB trigger undefined behavior, and native streaming is still in active development.   
OpenZL
Zero gain on unstructured data: OpenZL's advantage comes from knowing data structure; on unstructured byte blobs, it simply falls back to Zstd.   
Engineering at Meta - Facebook
No console hardware offload: Unlike Oodle Kraken (which has dedicated hardware decompression on PS5), OpenZL is strictly CPU-bound.   
Reddit
Per-packet framing overhead: On tiny, high-frequency QUIC/UDP datagrams, OpenZL's graph/frame headers can eat up the compression savings.
Mitigations:
Mandatory fixed chunking: Slice all archive payloads (such as SAGEPAK2 blocks) into fixed chunks (e.g., 256 KB – 4 MB) before passing them to OpenZL. This avoids the 500 MB limit, caps the 10x RAM spike during asset cooking, and gives you random-access streaming at runtime.
Feed Structure-of-Arrays (SoA): Split interleaved structs (vertices, BVH nodes, keyframes) into separate typed streams before compression so OpenZL's delta, transpose, and tokenization graphs actually have structure to exploit.
Hybrid network path: Use OpenZL for bulk structured state snapshots or asset chunks over QUIC streams, and fall back to LZ4 or Zstd with a pre-trained static dictionary for tiny, latency-sensitive datagrams.
3. Textures (bc7enc_rdo / Basis Universal vs. Oodle Texture)
Tuning consistency & cook speed: Oodle Texture's lambda parameter produces predictable quality/size trade-offs across wildly different textures without manual inspection. bc7enc_rdo can be slower at high quality and is more sensitive to content type (especially normal maps and metallic/roughness masks).
No built-in BC7Prep: Oodle Texture ships BC7Prep, a lossless bit-rearrangement pass that shaves an extra 5–15% off BC7 files and reverses on the GPU. You don't get that out of the box with bc7enc_rdo.

RAD Game Tools
+ 1
Mitigations:
Per-class cook presets: Never use one global lambda. Define cook profiles by texture usage: aggressive RDO for diffuse/albedo, conservative/near-lossless for normal and mask maps, and non-RDO for UI/SDF fonts.
Use OpenZL as your BC7Prep: Because BC7 blocks have structured mode bits, endpoints, and indices, you can split BC7 blocks by mode in an OpenZL cook graph to recover much of that 5–15% lossless savings on the CPU without maintaining a custom GPU compute unpacker.
Content-addressed cook cache: Hash the source image plus cook flags so expensive RDO encodes only run when an artist actually changes an asset.
4. Telemetry & Profiling (Tracy + Custom Opt-In Sink vs. RAD Telemetry)
RAM growth on long captures: Tracy excels at live, local frame profiling, but unattended long-running captures can quickly consume gigabytes of memory.
Opt-in sampling bias: Strictly opt-in shipping diagnostics naturally yield smaller sample sizes skewed toward users who hit crashes or actively care to report issues.
Mitigations:
Enable TRACY_ON_DEMAND: Prevents Tracy from buffering profiling events in RAM until a viewer actually connects, keeping dev builds lean.
Fixed-size shipping ring buffer: For opt-in user diagnostics, keep a tiny, statically allocated ring buffer (e.g., 64 KB) of rolling frame-time histograms and crash breadcrumbs. Only serialize and present it to the user for inspection/submission on an explicit trigger or crash.
5. Build Orchestration (TOML/JSON Manifests + CMake/Ninja vs. UBT)
Two-layer build debugging: When a link error happens, developers have to check whether the fault is in module.toml, the generator script, the emitted CMake, or the C++ source.
Stale IDE indexing: If the manifest generator runs out-of-band, compile_commands.json falls out of sync and clangd / IDE autocomplete breaks.
Mitigations:
Let CMake own the trigger: Register every module.toml with CMAKE_CONFIGURE_DEPENDS so Ninja automatically re-runs your generator and refreshes compile_commands.json whenever a manifest changes.
Emit dumb CMake: Keep the generated CMakeLists.txt flat and readable (plain add_library, target_link_libraries, target_compile_definitions—no clever CMake macros) so debugging the generated layer takes seconds.
