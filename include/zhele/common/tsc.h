#ifndef ZHELE_COMMON_TSC_H
#define ZHELE_COMMON_TSC_H

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace Zhele
{
    enum class TscScanStatus : uint8_t
    {
        Success,
        MeasurementError,
        Timeout,
        Busy
    };

    using TscCallback = void (*)(TscScanStatus status);

    /**
     * Interface of an initialized capacitive touch controller.
     * Scan waits for completion. waitOneMs supplies a one-millisecond delay.
     * timeoutMs covers the whole scan. A busy controller returns Busy and a zero
     * timeout returns Timeout on an idle controller. Both preserve prior results.
     * ScanAsync returns Success on acceptance. Each accepted scan clears previous
     * results. Call Tick() from the main loop once per elapsed millisecond to
     * poll an async scan. A non-null callback runs once from Tick() at completion.
     * Use the controller from a single execution context.
     * ReadRaw uses zero-based channel indices in configuration order. An invalid
     * or unmeasured channel returns nullopt. Valid samples survive a scan error.
     * Raw units and touch polarity depend on the controller.
     */
    template <typename T>
    concept touch_controller = requires(uint32_t timeoutMs, void (&waitOneMs)(),
        TscCallback callback, std::size_t channel)
    {
        { T::Scan(timeoutMs, waitOneMs) } -> std::same_as<TscScanStatus>;
        { T::ScanAsync(timeoutMs, callback) } -> std::same_as<TscScanStatus>;
        { T::ReadRaw(channel) } -> std::same_as<std::optional<uint32_t>>;
    };
}

#endif // ZHELE_COMMON_TSC_H
