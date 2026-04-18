#pragma once

#include <algorithm>
#include <concepts>
#include <initializer_list>
#include <memory>
#include <span>
#include <tuple>
#include <utility>
#include <vector>

#include "log.hpp"
#include "types/ringbuffer.hpp"

namespace Silver::Audio {

    template<size_t bufferCnt>
    using RingBuffer = jnk0le::Ringbuffer<int, bufferCnt, false, 64>;

    /**
     * @brief Provides constants for different audio sample types.
     */
    template<typename T>
    struct AudioTraits {
        // Default fallback (works for most integer types)
        static constexpr T max_value  = std::numeric_limits<T>::max();
        static constexpr T min_value  = std::numeric_limits<T>::lowest();
        static constexpr T zero_value = 0;
    };

    /**
     * @brief Specialization for float (Normalized Audio)
     */
    template<>
    struct AudioTraits<float> {
        static constexpr float max_value  = 1.0f;
        static constexpr float min_value  = -1.0f;
        static constexpr float zero_value = 0.0f;
    };

    /**
     * @brief Specialization for double (Normalized Audio)
     */
    template<>
    struct AudioTraits<double> {
        static constexpr double max_value  = 1.0;
        static constexpr double min_value  = -1.0;
        static constexpr double zero_value = 0.0;
    };

    template<typename T>
    struct Frame {
        static_assert(std::is_integral<T>::value || std::is_floating_point<T>::value);

        T left, right;
    };

    /**
     * @brief Concept to ensure a Filter class implements the required interface.
     */
    template<typename F, typename T>
    concept Filter = requires(F filter, Audio::Frame<T> frame) {
        { filter.process(frame) } -> std::same_as<Audio::Frame<T>>;
    };

    namespace Filters {
        template<typename T>
        class FilterWrapper {
            struct Concept {
                virtual ~Concept()                 = default;
                virtual Frame<T> process(Frame<T>) = 0;
            };

            template<Filter<T> F>
            struct Model: Concept {
                F filter;
                explicit Model(F &&f) :
                    filter(std::move(f)) { }
                Frame<T> process(Frame<T> f) override { return filter.process(f); }
            };

            std::unique_ptr<Concept> self;

        public:
            template<Filter<T> F>
            explicit FilterWrapper(F &&filter) :
                self(std::make_unique<Model<F>>(std::forward<F>(filter))) { }

            Frame<T> process(Frame<T> frame) { return self->process(frame); }
        };

        // Simple Gain Filter
        template<typename T>
        struct GainFilter {
            float    gain;
            Frame<T> process(Frame<T> f) { return {static_cast<T>(f.left * gain), static_cast<T>(f.right * gain)}; }
        };

        // Simple Statefull Low Pass
        template<typename T>
        struct LowPass {
            float    alpha = 1.0f; // smoothing factor between 0.0 and 1.0
            Frame<T> prev {};
            Frame<T> process(Frame<T> f) {
                prev.left  = static_cast<T>(alpha * f.left + (1.0f - alpha) * prev.left);
                prev.right = static_cast<T>(alpha * f.right + (1.0f - alpha) * prev.right);
                return prev;
            }

            static float calcAlpha(float cutoffFreq, float sampleRate) {
                float omega = 2.0f * std::numbers::pi_v<float> * cutoffFreq;
                return omega / (omega + sampleRate);
            }
        };

        template<typename T>
        class HardClipper {
        public:
            Frame<T> process(Frame<T> frame) {
                return {
                    std::clamp(frame.left, AudioTraits<T>::min_value, AudioTraits<T>::max_value),
                    std::clamp(frame.right, AudioTraits<T>::min_value, AudioTraits<T>::max_value)};
            }
        };
    } //

    /**
     * @brief a Chain of filters.
     * The output of filter N becomes the input of filter N+1.
     */
    template<typename T>
    class FilterChain {
    public:
        FilterChain() = default;

        template<Filter<T>... Fs>
        explicit FilterChain(Fs &&...filters) {
            // Use a fold expression to add each filter to our vector
            (m_filters.emplace_back(std::forward<Fs>(filters)), ...);
        }

        // template<Filter<T> F>
        // void addFilter(F &&filter) {
        //     m_filters.emplace_back(std::forward<F>(filter));
        // }

        Frame<T> process(Frame<T> frame) {
            for(auto &filter : m_filters) {
                frame = filter.process(frame);
            }
            return frame;
        }

    private:
        std::vector<Filters::FilterWrapper<T>> m_filters;
    };

    /**
     * @brief Generic Audio Processor that applies a Filter (or Chain) to a stream.
     */
    template<typename T>
    class AudioStreamProcessor {
        // Internal abstract base to hide the specific filter type
        struct FilterConcept {
            virtual ~FilterConcept()                               = default;
            virtual Audio::Frame<T> process(Audio::Frame<T> frame) = 0;
        };

        // Internal template wrapper to "wrap" any specific filter class
        template<Filter<T> F>
        struct FilterModel: FilterConcept {
            F filter;
            explicit FilterModel(F &&f) :
                filter(std::move(f)) { }
            Audio::Frame<T> process(Audio::Frame<T> frame) override { return filter.process(frame); }
        };

    public:
        AudioStreamProcessor() = default;

        explicit AudioStreamProcessor(Filter<T> auto &&filter) { setFilter(std::forward<decltype(filter)>(filter)); }

        /**
         * @brief Set the filter at runtime.
         * Accepts any class that satisfies the Filter concept.
         */
        template<Filter<T> F>
        void setFilter(F &&filter) {
            m_filter = std::make_unique<FilterModel<F>>(std::forward<F>(filter));
        }

        void process(std::span<Audio::Frame<T>> stream) {
            if(!m_filter) {
                return;
            }
            for(auto &frame : stream) {
                frame = m_filter->process(frame);
            }
        }

    private:
        std::unique_ptr<FilterConcept> m_filter;
    };

    template<typename T, size_t bufferCnt = 4>
    class AudioBufferManager {
    public:
        explicit AudioBufferManager(size_t bufferSize) :
            audio_sz(bufferSize),
            pool(bufferCnt, std::vector<Frame<T>>(bufferSize)),
            producer_buffer(bufferSize),
            readyToProcess() {
            processor = AudioStreamProcessor<T>(FilterChain<float>(
                    // Filters::GainFilter<float> {0.5f},
                    Filters::LowPass<float> {0.4f},
                    Filters::HardClipper<float> {}));

            for(int i = 0; i < bufferCnt; ++i) {
                freeSlots.insert(i);
            }
        }

        // PRODUCER THREAD
        void writeOne(Frame<T> const &incoming) {
            producer_buffer.push_back(incoming);

            maybeCommit();
        }

        void write(Frame<T> const *incoming, size_t frameCnt) {
            producer_buffer.insert(producer_buffer.end(), incoming, incoming + frameCnt);

            maybeCommit();
        }

        // CONSUMER THREAD
        void read(std::vector<Frame<T>> &outBuffer) {
            int slotIdx;
            if(readyToProcess.remove(slotIdx)) {
                std::copy(pool[slotIdx].begin(), pool[slotIdx].end(), std::back_inserter(outBuffer));
                freeSlots.insert(slotIdx);

                // Process the audio data in-place
                processor.process(std::span<Frame<T>>(outBuffer).subspan(outBuffer.size() - audio_sz, audio_sz));
            } else {
                LogWarn("AudioBufferManager") << "No audio buffer slots ready to process!";
            }
        }

        [[nodiscard]] size_t getBufferSize() const { return audio_sz; }

        void                 setBufferSize(size_t newSize) {
            LogInfo("AudioBufferManager") << "Resizing audio buffers to " << newSize << " samples.";

            audio_sz = newSize;
            producer_buffer.clear();
            producer_buffer.resize(newSize);
            for(size_t i = 0; i < bufferCnt; ++i) {
                pool[i].clear();
                pool[i].resize(newSize);
            }
        }

    private:
        void maybeCommit() {
            if(producer_buffer.size() < audio_sz) {
                return;
            }

            int slotIdx;
            if(freeSlots.remove(slotIdx)) {
                std::copy(producer_buffer.begin(), producer_buffer.end(), pool[slotIdx].data());
                readyToProcess.insert(slotIdx);
            } else {
                LogWarn("AudioBufferManager") << "No free audio buffer slots available, dropping audio data!";
            }

            producer_buffer.clear();
        }

    private:
        size_t                             audio_sz;
        std::vector<std::vector<Frame<T>>> pool;
        std::vector<Frame<T>>              producer_buffer;
        RingBuffer<bufferCnt>              readyToProcess; // Slots full of new data
        RingBuffer<bufferCnt>              freeSlots;      // Slots empty and ready for writing
        AudioStreamProcessor<T>            processor;
    };

} // namespace Silver::Audio