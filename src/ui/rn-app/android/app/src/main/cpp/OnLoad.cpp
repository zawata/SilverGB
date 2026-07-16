// Hybrid OnLoad: RN's standard bridgeless bootstrap (cribbed from
// react-native/ReactAndroid/cmake-utils/default-app-setup/OnLoad.cpp) plus the
// JNI shims for our CoreLogicModule TurboModule.

#include <DefaultComponentsRegistry.h>
#include <DefaultTurboModuleManagerDelegate.h>
#include <autolinking.h>
#include <fbjni/fbjni.h>
#include <jni.h>
#include <jsi/jsi.h>
#include <react/renderer/componentregistry/ComponentDescriptorProviderRegistry.h>
#include <rncore.h>

#include <cstdint>

#include "CoreLogicJsi.h"

#ifdef REACT_NATIVE_APP_CODEGEN_HEADER
#include REACT_NATIVE_APP_CODEGEN_HEADER
#endif
#ifdef REACT_NATIVE_APP_COMPONENT_DESCRIPTORS_HEADER
#include REACT_NATIVE_APP_COMPONENT_DESCRIPTORS_HEADER
#endif

namespace jsi = facebook::jsi;

namespace facebook::react {

void registerComponents(
    std::shared_ptr<const ComponentDescriptorProviderRegistry> registry) {
#ifdef REACT_NATIVE_APP_COMPONENT_REGISTRATION
  REACT_NATIVE_APP_COMPONENT_REGISTRATION(registry);
#endif
  autolinking_registerProviders(registry);
}

std::shared_ptr<TurboModule> cxxModuleProvider(
    const std::string& /*name*/,
    const std::shared_ptr<CallInvoker>& /*jsInvoker*/) {
  return nullptr;
}

std::shared_ptr<TurboModule> javaModuleProvider(
    const std::string& name,
    const JavaTurboModule::InitParams& params) {
#ifdef REACT_NATIVE_APP_MODULE_PROVIDER
  if (auto module = REACT_NATIVE_APP_MODULE_PROVIDER(name, params)) {
    return module;
  }
#endif
  if (auto module = rncore_ModuleProvider(name, params)) {
    return module;
  }
  if (auto module = autolinking_ModuleProvider(name, params)) {
    return module;
  }
  return nullptr;
}

} // namespace facebook::react

extern "C" {

JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM* vm, void* /*reserved*/) {
  return facebook::jni::initialize(vm, [] {
    facebook::react::DefaultTurboModuleManagerDelegate::cxxModuleProvider =
        &facebook::react::cxxModuleProvider;
    facebook::react::DefaultTurboModuleManagerDelegate::javaModuleProvider =
        &facebook::react::javaModuleProvider;
    facebook::react::DefaultComponentsRegistry::
        registerComponentDescriptorsFromEntryPoint =
            &facebook::react::registerComponents;
  });
}

JNIEXPORT jboolean JNICALL
Java_com_zawata_silvergb_CoreLogicModule_nativeInstallJsi(
    JNIEnv* /*env*/, jclass /*clazz*/, jlong runtimePtr) {
  if (runtimePtr == 0) return JNI_FALSE;
  auto* runtime = reinterpret_cast<jsi::Runtime*>(runtimePtr);
  silvergb::jsi_bridge::install(*runtime);
  return JNI_TRUE;
}

JNIEXPORT void JNICALL
Java_com_zawata_silvergb_CoreLogicModule_nativeSetInput(
    JNIEnv* /*env*/, jclass /*clazz*/, jint mask) {
  silvergb::jsi_bridge::setInputMask(static_cast<uint16_t>(mask));
}

JNIEXPORT jboolean JNICALL
Java_com_zawata_silvergb_RomLibraryModule_nativeLoadRom(
    JNIEnv* env, jclass /*clazz*/, jbyteArray bytes, jint mode) {
  if (bytes == nullptr) return JNI_FALSE;
  const jsize len = env->GetArrayLength(bytes);
  auto* data =
      reinterpret_cast<uint8_t*>(env->GetByteArrayElements(bytes, nullptr));
  const bool ok = silvergb::jsi_bridge::loadRomBytes(
      data, static_cast<size_t>(len), static_cast<int>(mode));
  env->ReleaseByteArrayElements(bytes, reinterpret_cast<jbyte*>(data), JNI_ABORT);
  return ok ? JNI_TRUE : JNI_FALSE;
}

} // extern "C"
