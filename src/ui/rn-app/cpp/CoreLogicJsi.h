#pragma once

#include <cstddef>
#include <cstdint>

#include <jsi/jsi.h>

namespace silvergb::jsi_bridge {

// Installs the global `__SilverGBCore` HostObject on `runtime`.
// Idempotent: subsequent calls replace the binding with a fresh one.
void install(facebook::jsi::Runtime& runtime);

// Bridge entry points called from Kotlin TurboModules via JNI.
void setInputMask(uint16_t mask);
bool loadRomBytes(const uint8_t* data, size_t size, int mode);

} // namespace silvergb::jsi_bridge
