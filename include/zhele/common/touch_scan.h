#ifndef ZHELE_COMMON_TOUCH_SCAN_H
#define ZHELE_COMMON_TOUCH_SCAN_H

#include "tsc.h"
#include <span>

namespace Zhele::Private
{
    // One state machine per physical touch peripheral, shared by its pin configurations.
    template <typename Hardware>
    class TouchScan
    {
    protected:
        using Samples = std::span<std::optional<uint32_t>>;
        struct Sequence
        {
            std::span<const typename Hardware::Channel> Channels;
            Samples Results;
            uint32_t DischargeMs;
        };

    private:
        enum class Mode { Idle, Blocking, Async };
        static inline Mode _mode = Mode::Idle;
        static inline Sequence _scan{};
        static inline std::size_t _index;
        static inline uint32_t _remainingMs, _dischargeMs;
        static inline bool _acquiring;
        static inline TscCallback _callback;
        static inline TscScanStatus _status;

        static void StartChannel()
        {
            Hardware::Start(_scan.Channels[_index]);
            _acquiring = true;
        }

        static TscScanStatus Begin(Mode mode, const Sequence& scan, uint32_t timeoutMs,
            TscCallback callback, auto configure)
        {
            if (_mode != Mode::Idle)
                return TscScanStatus::Busy;
            if (!timeoutMs)
                return TscScanStatus::Timeout;

            _scan = scan;
            for (auto& sample : scan.Results)
                sample.reset();
            _mode = mode;
            _index = 0;
            _remainingMs = timeoutMs;
            _dischargeMs = scan.DischargeMs;
            _acquiring = false;
            _callback = callback;
            _status = TscScanStatus::Success;
            configure();
            if (!_dischargeMs)
                StartChannel();
            return TscScanStatus::Success;
        }

        // Observe completion before expiring the deadline.
        static std::optional<TscScanStatus> Advance()
        {
            --_remainingMs;
            if (!_acquiring && --_dischargeMs == 0 && _remainingMs)
                StartChannel();

            if (_acquiring && Hardware::Ready()) {
                auto sample = Hardware::Read(_scan.Channels[_index]);
                _scan.Results[_index++] = sample;
                if (!sample)
                    _status = TscScanStatus::MeasurementError;
                _acquiring = false;
                if (_index < _scan.Channels.size() && _remainingMs) {
                    _dischargeMs = _scan.DischargeMs;
                    if (!_dischargeMs)
                        StartChannel();
                }
            }

            if (_index < _scan.Channels.size() && _remainingMs)
                return std::nullopt;
            Hardware::End(_acquiring);
            _mode = Mode::Idle;
            return _index == _scan.Channels.size() ? _status : TscScanStatus::Timeout;
        }

    protected:
        static TscScanStatus ScanBlocking(const Sequence& scan, uint32_t timeoutMs,
            void (&waitOneMs)(), auto configure)
        {
            auto status = Begin(Mode::Blocking, scan, timeoutMs, nullptr, configure);
            if (status != TscScanStatus::Success)
                return status;
            for (;;) {
                waitOneMs();
                if (auto result = Advance())
                    return *result;
            }
        }

        static TscScanStatus StartAsync(const Sequence& scan, uint32_t timeoutMs,
            TscCallback callback, auto configure)
        {
            return Begin(Mode::Async, scan, timeoutMs, callback, configure);
        }

        static std::optional<uint32_t> Sample(Samples samples, std::size_t index)
        {
            return index < samples.size() ? samples[index] : std::nullopt;
        }

    public:
        /// Poll from the main loop, once per elapsed millisecond from ScanAsync.
        static void Tick()
        {
            if (_mode != Mode::Async)
                return;
            if (const auto result = Advance()) {
                const auto callback = _callback;
                _callback = nullptr;
                if (callback)
                    callback(*result);
            }
        }
    };
}

#endif // ZHELE_COMMON_TOUCH_SCAN_H
