#pragma once

#include <algorithm>
#include <cassert>
#include <functional>

#include "util/log.hpp"
#include "util/util.hpp"

namespace Silver::Util {
    template<typename EventType>
    struct EventEmitter {
        using CallbackId   = u64;
        using CallbackType = std::function<void(const EventType &)>;

        struct ScopedCallbackId {
            ScopedCallbackId() = default;
            ScopedCallbackId(EventEmitter *manager, CallbackId id) :
                mManager(manager), mId(id) { }

            ~ScopedCallbackId() { reset(); }

            void reset() {
                if(mId == 0) {
                    return;
                }
                if(mManager) {
                    mManager->unbind(mId);
                }
                mId = 0;
            }

            ScopedCallbackId(ScopedCallbackId &&other) noexcept :
                mManager(std::move(other.mManager)), mId(other.mId) {
                other.mId = 0;
            }

            ScopedCallbackId &operator= (ScopedCallbackId &&other) noexcept {
                if(this != &other) {
                    reset();
                    mManager  = std::move(other.mManager);
                    mId       = other.mId;
                    other.mId = 0;
                }
                return *this;
            }

            ScopedCallbackId(const ScopedCallbackId &)             = delete;
            ScopedCallbackId &operator= (const ScopedCallbackId &) = delete;

        private:
            EventEmitter *mManager;
            CallbackId    mId = 0;
        };

        ~EventEmitter() { }

        ScopedCallbackId bindScoped(CallbackType callback) { return ScopedCallbackId(this, this->bind(callback)); }

        CallbackId       bind(CallbackType callback) {
            LogDebug("EventEmitter") << "Binding event callback";

            CallbackId id = mNextCallBackId++;
            mCallbacks.push_back({id, callback});
            return id;
        }

        void unbind(CallbackId id) {
            LogDebug("EventEmitter") << "Unbinding event callback";

            auto it = std::remove_if(
                    mCallbacks.begin(), mCallbacks.end(), [id](const auto &pair) { return pair.first == id; });
            mCallbacks.erase(it, mCallbacks.end());
        }

    protected:
        void emit(const EventType &event) {
            for(const auto &pair : mCallbacks) {
                pair.second(event);
            }
        }

    private:
        CallbackId                                       mNextCallBackId = 1;
        std::vector<std::pair<CallbackId, CallbackType>> mCallbacks {};
    };
} // namespace Silver::Util
