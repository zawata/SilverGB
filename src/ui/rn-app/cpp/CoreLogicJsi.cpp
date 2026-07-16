#include "CoreLogicJsi.h"

#include <memory>
#include <mutex>
#include <utility>

#include "core_stub.hpp"

namespace silvergb::jsi_bridge {

namespace jsi = facebook::jsi;
using silvergb::stub::CartridgeMode;
using silvergb::stub::CoreStub;

namespace {

CoreStub& core() {
    static CoreStub instance;
    return instance;
}

std::mutex& core_mutex() {
    static std::mutex m;
    return m;
}

class CoreHostObject : public jsi::HostObject {
public:
    jsi::Value get(jsi::Runtime& rt, const jsi::PropNameID& name) override {
        const auto prop = name.utf8(rt);

        if (prop == "runFrame") {
            return jsi::Function::createFromHostFunction(
                rt, jsi::PropNameID::forAscii(rt, "runFrame"), 0,
                [](jsi::Runtime& rt2, const jsi::Value&, const jsi::Value*, size_t) {
                    std::lock_guard<std::mutex> lock(core_mutex());
                    const auto& fb = core().runFrame();

                    auto arrayBufferCtor =
                        rt2.global().getPropertyAsFunction(rt2, "ArrayBuffer");
                    auto arrayBufferObj =
                        arrayBufferCtor.callAsConstructor(rt2, static_cast<double>(fb.size()))
                            .getObject(rt2);
                    auto buffer = arrayBufferObj.getArrayBuffer(rt2);
                    std::memcpy(buffer.data(rt2), fb.data(), fb.size());
                    return jsi::Value(rt2, arrayBufferObj);
                });
        }

        if (prop == "framebufferWidth") {
            return jsi::Function::createFromHostFunction(
                rt, jsi::PropNameID::forAscii(rt, "framebufferWidth"), 0,
                [](jsi::Runtime&, const jsi::Value&, const jsi::Value*, size_t) {
                    std::lock_guard<std::mutex> lock(core_mutex());
                    return jsi::Value(core().width());
                });
        }

        if (prop == "framebufferHeight") {
            return jsi::Function::createFromHostFunction(
                rt, jsi::PropNameID::forAscii(rt, "framebufferHeight"), 0,
                [](jsi::Runtime&, const jsi::Value&, const jsi::Value*, size_t) {
                    std::lock_guard<std::mutex> lock(core_mutex());
                    return jsi::Value(core().height());
                });
        }

        if (prop == "version") {
            return jsi::Function::createFromHostFunction(
                rt, jsi::PropNameID::forAscii(rt, "version"), 0,
                [](jsi::Runtime& rt2, const jsi::Value&, const jsi::Value*, size_t) {
                    return jsi::String::createFromUtf8(rt2, CoreStub::version());
                });
        }

        if (prop == "loadRom") {
            return jsi::Function::createFromHostFunction(
                rt, jsi::PropNameID::forAscii(rt, "loadRom"), 2,
                [](jsi::Runtime& rt2, const jsi::Value&,
                   const jsi::Value* args, size_t count) {
                    if (count < 1 || !args[0].isObject()) {
                        return jsi::Value(false);
                    }
                    auto obj = args[0].asObject(rt2);
                    if (!obj.isArrayBuffer(rt2)) {
                        return jsi::Value(false);
                    }
                    auto buffer = obj.getArrayBuffer(rt2);
                    const int mode =
                        (count >= 2 && args[1].isNumber())
                            ? static_cast<int>(args[1].asNumber())
                            : 0;
                    std::lock_guard<std::mutex> lock(core_mutex());
                    const bool ok = core().loadRom(
                        buffer.data(rt2), buffer.size(rt2),
                        static_cast<CartridgeMode>(mode));
                    return jsi::Value(ok);
                });
        }

        return jsi::Value::undefined();
    }

    std::vector<jsi::PropNameID> getPropertyNames(jsi::Runtime& rt) override {
        std::vector<jsi::PropNameID> names;
        names.reserve(5);
        names.emplace_back(jsi::PropNameID::forAscii(rt, "runFrame"));
        names.emplace_back(jsi::PropNameID::forAscii(rt, "framebufferWidth"));
        names.emplace_back(jsi::PropNameID::forAscii(rt, "framebufferHeight"));
        names.emplace_back(jsi::PropNameID::forAscii(rt, "version"));
        names.emplace_back(jsi::PropNameID::forAscii(rt, "loadRom"));
        return names;
    }
};

} // namespace

void install(jsi::Runtime& runtime) {
    auto host = std::make_shared<CoreHostObject>();
    runtime.global().setProperty(
        runtime, "__SilverGBCore",
        jsi::Object::createFromHostObject(runtime, std::move(host)));
}

void setInputMask(uint16_t mask) {
    std::lock_guard<std::mutex> lock(core_mutex());
    core().setInput(mask);
}

bool loadRomBytes(const uint8_t* data, size_t size, int mode) {
    std::lock_guard<std::mutex> lock(core_mutex());
    return core().loadRom(data, size, static_cast<CartridgeMode>(mode));
}

} // namespace silvergb::jsi_bridge
