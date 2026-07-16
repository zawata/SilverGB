# React Native (Android) UI — Integration Plan

This document tracks changes that the RN-app initialization could **not** make
itself, because the agent's writes are scoped to `src/ui/rn-app/` (mirroring the
wx-scoping rule). Items here are owner territory: root build files and
`src/{common,gb_core,gba_core,util}`.

The RN app currently builds against a **stub** core (`src/ui/rn-app/cpp/core_stub.{cpp,hpp}`),
so none of the items below are required for the scaffold to compile and run.
They are the path from "stub works" to "real emulator on Android".

---

## Part 1 — Root CMake gating (required to add `BUILD_RN_APP` as a sibling option)

`CMakeLists.txt` at repo root currently hardwires the vcpkg toolchain. The NDK
toolchain is incompatible with that. When/if root-level integration is desired:

1. Wrap the vcpkg toolchain block in `if(NOT ANDROID) ... endif()`.
2. Add `option(BUILD_RN_APP "Build the React Native UI" OFF)` next to the
   existing `BUILD_WX_UI` etc.
3. In `src/ui/CMakeLists.txt`, add `if (BUILD_RN_APP) add_subdirectory(rn-app) endif()`.

Note: Gradle's NDK CMake invocation is the **primary** build path for the RN
app — it does not need the root CMake to pick it up. The above is only needed
if you want a single `cmake --build` to also build an Android variant (rare).

## Part 2 — Core portability for NDK

The cores currently assume a desktop host. To compile `src/gb_core` and
`src/gba_core` for `arm64-v8a` / `x86_64` Android targets:

- Audit `find_package` calls in `src/CMakeLists.txt` and subdirs. `nowide` and
  any other vcpkg deps must be either replaced, vendored, or guarded behind
  `if(NOT ANDROID)`.
- File I/O: anything reading from `argv` paths needs to accept either an
  Android `content://` Uri (resolved on the Kotlin side) or a `std::span<const
  uint8_t>` of pre-loaded ROM bytes. The JSI surface in this scaffold passes
  ROM bytes as an `ArrayBuffer`, so the core entry point should accept bytes,
  not a path.
- Audio: no `SDL_AudioDevice` / `wxSound` / `cubeb` on Android. Plan an
  `IAudioSink` interface where wx/SDL provide their existing impls and the
  Android side wires up `AAudio` via JNI.
- Threading: confirm the core's worker threads do not hold global locks across
  JNI boundaries (would deadlock under JSI HostObject access).

## Part 3 — JSI surface (when wiring real core)

Replace `src/ui/rn-app/cpp/core_stub.{cpp,hpp}` with a thin façade over
`gb_core` / `gba_core`. Suggested surface (already prototyped in the stub):

- `loadRom(ArrayBuffer bytes, CartridgeMode mode) -> bool`
- `runFrame() -> ArrayBuffer` (returns a 160×144×4 BGRA framebuffer for GB,
  240×160×4 for GBA — caller checks `getFramebufferDims()`)
- `setInput(uint16 buttonMask) -> void`
- `getFramebufferDims() -> { width, height }`
- (later) `saveState() / loadState() / installAudioCallback()`

Audio + savestates intentionally deferred to v2.

## Part 4 — Build wiring

When ready, change `src/ui/rn-app/android/app/src/main/cpp/CMakeLists.txt`:

- Replace the stub `add_library(silvergb_core STATIC ../../../../cpp/core_stub.cpp)`
  with `add_subdirectory(${CMAKE_SOURCE_DIR}/../../../../../../../src silvergb_core_build)`.
- Pass `-DSILVERGB_TARGET_ANDROID=ON` so the core's CMake can branch on it.
- Add `target_compile_definitions(silvergb_jsi PRIVATE SILVERGB_REAL_CORE)`.
